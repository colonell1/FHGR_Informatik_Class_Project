// Name: formelsammlung.c
// Beschreibung: Durchsuchbare Formelsammlung fuer das Engineering Toolkit.
//               Alle Teile in einer Datei, gegliedert in Abschnitte:
//                 1. Interne Hilfsfunktionen (Deklarationen)
//                 2. Uebersetzung der Kategorienamen
//                 3. Datenbank (Kevin)
//                 4. Einzelwert lesen: ReadCellValue (Kevin)
//                 5. Suche (Dimi / Yanic)
//                 6. Menue, Ausgabe und Dialoge (Emil)
//                 7. Konsolen-Eingabe mit Umlauten (Emil)
//                 8. main() zum eigenstaendigen Testen (nur mit FORMELSAMMLUNG_MAIN)
//               Benoetigt sqlite3.c / sqlite3.h.

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/sqlite3.h"
#include "../include/formelsammlung.h"

// ==========================================================================
// 1. Interne Hilfsfunktionen (Deklarationen)
// ==========================================================================

#define EINGABE_MAX 1024

// Stellt die Konsole auf UTF-8 um bzw. wieder zurueck.
static void konsoleVorbereiten(void);
static void konsoleZuruecksetzen(void);

// Zeigt die Aufforderung an (darf NULL sein) und liest eine Zeile als
// UTF-8, ohne Zeilenumbruch und ohne Leerzeichen am Anfang und Ende.
// Rueckgabe: 1 = gelesen, 0 = Ende der Eingabe (EOF / Ctrl+Z).
static int leseZeile(const char *aufforderung, char *puffer, size_t groesse);

// 1, wenn die Eingabe beendet wurde (EOF). Alle Menues kehren dann zurueck.
static int eingabeBeendet(void);

// Wandelt text in eine ganze Zahl um. Rueckgabe: 1 = ok, 0 = keine Zahl.
static int alsGanzzahl(const char *text, int *wert);

// Stellt eine Ja/Nein-Frage. Rueckgabe: 1 = ja, 0 = nein oder EOF.
static int frageJaNein(const char *frage);

static void warteAufEnter(void);

// Entfernt Leerzeichen am Anfang und Ende.
static void trimme(char *text);

// Kopiert quelle nach ziel (Puffergroesse groesse) und kuerzt dabei,
// ohne ein UTF-8-Zeichen (z.B. ein ä) in der Mitte abzuschneiden.
static void kopiereBegrenzt(char *ziel, size_t groesse, const char *quelle);

// Gibt den deutschen Namen zurueck, oder den Begriff selbst,
// wenn keine Uebersetzung bekannt ist (z.B. bei neuen Kategorien).
static const char *aufDeutsch(const char *begriff);

// Vergleicht zwei Texte ohne Gross-/Kleinschreibung (nur A-Z).
static int vergleicheOhneGross(const char *a, const char *b);

// ==========================================================================
// 2. Uebersetzung der Kategorienamen
// Beschreibung: Deutsche Anzeigenamen fuer Kategorien und Unterkategorien.
// ==========================================================================

typedef struct {
    const char *englisch;
    const char *deutsch;
} Uebersetzung;

static const Uebersetzung UEBERSETZUNGEN[] = {
    // Kategorien
    {"Mathematics", "Mathematik"},
    {"Physics", "Physik"},
    {"Electronics", "Elektrotechnik"},
    // Unterkategorien
    {"Calculus", "Differential- und Integralrechnung"},
    {"Elementary functions", "Elementare Funktionen"},
    {"Sequences and series", "Folgen und Reihen"},
    {"Vector geometry and complex numbers", "Vektorgeometrie und komplexe Zahlen"},
    {"Kinematics and rotation", "Kinematik und Rotation"},
    {"Mechanics", "Mechanik"},
    {"Capacitors and inductors", "Kondensatoren und Spulen"},
    {"Charge and current", "Ladung und Strom"},
    {"DC circuits", "Gleichstromkreise"},
};

static int vergleicheOhneGross(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static const char *aufDeutsch(const char *begriff)
{
    if (begriff == NULL) {
        return "";
    }
    for (size_t i = 0; i < sizeof(UEBERSETZUNGEN) / sizeof(UEBERSETZUNGEN[0]); i++) {
        if (vergleicheOhneGross(begriff, UEBERSETZUNGEN[i].englisch) == 0) {
            return UEBERSETZUNGEN[i].deutsch;
        }
    }
    return begriff;
}

// ==========================================================================
// 3. Datenbank
// Beschreibung: Zugriff auf die SQLite-Datenbank equations.sqlite.
// ==========================================================================

#define ANZAHL_TEXTFELDER 12
#define PFAD_LAENGE 1024

static char gesetzterPfad[PFAD_LAENGE] = "";
static char gefundenerPfad[PFAD_LAENGE] = "";

// ---------------------------------------------------------------------------
// Felder der Equation-Struktur in der Reihenfolge der Datenbankspalten
// (ohne id): name, formula, latex, description, variables, units,
// category, subcategory, tags, conditions, source, search_en
// ---------------------------------------------------------------------------

static char **feld(Equation *formel, int index)
{
    switch (index) {
        case 0:  return &formel->name;
        case 1:  return &formel->formula;
        case 2:  return &formel->latex;
        case 3:  return &formel->description;
        case 4:  return &formel->variables;
        case 5:  return &formel->units;
        case 6:  return &formel->category;
        case 7:  return &formel->subcategory;
        case 8:  return &formel->tags;
        case 9:  return &formel->conditions;
        case 10: return &formel->source;
        default: return &formel->search_en;
    }
}

static const char *feldWert(const Equation *formel, int index)
{
    const char *wert = *feld((Equation *)formel, index);
    return wert != NULL ? wert : "";
}

// ---------------------------------------------------------------------------
// Datenbankpfad
// ---------------------------------------------------------------------------

static void kopierePfad(char *ziel, const char *quelle)
{
    strncpy(ziel, quelle, PFAD_LAENGE - 1);
    ziel[PFAD_LAENGE - 1] = '\0';
}

static int datenbankVorhanden(const char *pfad)
{
    sqlite3 *db = NULL;
    int rc = sqlite3_open_v2(pfad, &db, SQLITE_OPEN_READONLY, NULL);
    sqlite3_close(db);
    return rc == SQLITE_OK;
}

void setzeDatenbankPfad(const char *pfad)
{
    if (pfad == NULL) {
        gesetzterPfad[0] = '\0';
    } else {
        kopierePfad(gesetzterPfad, pfad);
    }
    gefundenerPfad[0] = '\0';
}

const char *datenbankPfad(void)
{
    const char *kandidaten[3];
    int anzahl = 0;

    if (gesetzterPfad[0] != '\0') {
        return gesetzterPfad;
    }
    if (gefundenerPfad[0] != '\0') {
        return gefundenerPfad;
    }

    const char *umgebung = getenv("FORMELSAMMLUNG_DB");
    if (umgebung != NULL && umgebung[0] != '\0') {
        kandidaten[anzahl++] = umgebung;
    }
#ifdef FORMELSAMMLUNG_DB_PATH
    kandidaten[anzahl++] = FORMELSAMMLUNG_DB_PATH;
#endif
    kandidaten[anzahl++] = "equations.sqlite";

    for (int i = 0; i < anzahl; i++) {
        if (datenbankVorhanden(kandidaten[i])) {
            kopierePfad(gefundenerPfad, kandidaten[i]);
            return gefundenerPfad;
        }
    }

    // Nichts gefunden: den ersten Kandidaten melden, damit die
    // Fehlermeldung zeigt, wo die Datenbank erwartet wurde.
    return kandidaten[0];
}

static sqlite3 *oeffneDatenbank(int flags)
{
    sqlite3 *db = NULL;
    const char *pfad = datenbankPfad();

    if (sqlite3_open_v2(pfad, &db, flags, NULL) != SQLITE_OK) {
        fprintf(stderr, "Fehler: Datenbank konnte nicht geöffnet werden (%s): %s\n",
                pfad, db != NULL ? sqlite3_errmsg(db) : "kein Speicher");
        sqlite3_close(db);
        return NULL;
    }
    sqlite3_busy_timeout(db, 2000);
    return db;
}

// ---------------------------------------------------------------------------
// Hilfsfunktionen fuer einzelne Formeln
// ---------------------------------------------------------------------------

char *kopiereText(const char *text)
{
    if (text == NULL) {
        text = "";
    }
    size_t laenge = strlen(text);
    char *kopie = malloc(laenge + 1);
    if (kopie != NULL) {
        memcpy(kopie, text, laenge + 1);
    }
    return kopie;
}

void gibFormelFrei(Equation *formel)
{
    if (formel == NULL) {
        return;
    }
    for (int i = 0; i < ANZAHL_TEXTFELDER; i++) {
        char **f = feld(formel, i);
        free(*f);
        *f = NULL;
    }
}

int kopiereFormel(Equation *ziel, const Equation *quelle)
{
    memset(ziel, 0, sizeof(*ziel));
    ziel->id = quelle->id;
    for (int i = 0; i < ANZAHL_TEXTFELDER; i++) {
        *feld(ziel, i) = kopiereText(feldWert(quelle, i));
        if (*feld(ziel, i) == NULL) {
            gibFormelFrei(ziel);
            return -1;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Laden
// ---------------------------------------------------------------------------

int ladeFormeln(FormelListe *liste)
{
    const char *sql =
        "SELECT id, name, formula, latex, description, variables, units, "
        "category, subcategory, tags, conditions, source, search_en "
        "FROM equations ORDER BY id";
    sqlite3_stmt *stmt = NULL;
    int kapazitaet = 0;
    int fehler = 0;
    int rc;

    liste->formeln = NULL;
    liste->anzahl = 0;

    sqlite3 *db = oeffneDatenbank(SQLITE_OPEN_READONLY);
    if (db == NULL) {
        return -1;
    }

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "Fehler beim Lesen der Formeln: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return -1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        if (liste->anzahl == kapazitaet) {
            int neueKapazitaet = kapazitaet == 0 ? 128 : kapazitaet * 2;
            Equation *neu = realloc(liste->formeln, sizeof(Equation) * (size_t)neueKapazitaet);
            if (neu == NULL) {
                fehler = 1;
                break;
            }
            liste->formeln = neu;
            kapazitaet = neueKapazitaet;
        }

        Equation *formel = &liste->formeln[liste->anzahl];
        memset(formel, 0, sizeof(*formel));
        liste->anzahl++;

        formel->id = sqlite3_column_int(stmt, 0);
        for (int i = 0; i < ANZAHL_TEXTFELDER; i++) {
            *feld(formel, i) = kopiereText((const char *)sqlite3_column_text(stmt, i + 1));
            if (*feld(formel, i) == NULL) {
                fehler = 1;
            }
        }
        if (fehler) {
            break;
        }
    }

    if (fehler) {
        fprintf(stderr, "Fehler: Nicht genug Speicher für die Formeln.\n");
    } else if (rc != SQLITE_DONE) {
        fprintf(stderr, "Fehler beim Lesen der Formeln: %s\n", sqlite3_errmsg(db));
        fehler = 1;
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);

    if (fehler) {
        gibFormelnFrei(liste);
        return -1;
    }
    return liste->anzahl;
}

void gibFormelnFrei(FormelListe *liste)
{
    if (liste == NULL) {
        return;
    }
    for (int i = 0; i < liste->anzahl; i++) {
        gibFormelFrei(&liste->formeln[i]);
    }
    free(liste->formeln);
    liste->formeln = NULL;
    liste->anzahl = 0;
}

const Equation *findeFormel(const FormelListe *liste, int id)
{
    for (int i = 0; i < liste->anzahl; i++) {
        if (liste->formeln[i].id == id) {
            return &liste->formeln[i];
        }
    }
    return NULL;
}

// ---------------------------------------------------------------------------
// Schreiben
// ---------------------------------------------------------------------------

// Fuehrt eine vorbereitete Schreib-Anweisung aus.
// Rueckgabe: Anzahl geaenderter Zeilen oder -1 bei einem Fehler.
static int fuehreAus(sqlite3 *db, sqlite3_stmt *stmt)
{
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Fehler beim Speichern: %s\n", sqlite3_errmsg(db));
        return -1;
    }
    return sqlite3_changes(db);
}

static sqlite3_stmt *bereiteVor(sqlite3 *db, const char *sql)
{
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "SQL-Fehler: %s\n", sqlite3_errmsg(db));
        return NULL;
    }
    return stmt;
}

static void bindeTextfelder(sqlite3_stmt *stmt, const Equation *formel)
{
    for (int i = 0; i < ANZAHL_TEXTFELDER; i++) {
        sqlite3_bind_text(stmt, i + 1, feldWert(formel, i), -1, SQLITE_TRANSIENT);
    }
}

int speichereFormel(Equation *formel)
{
    const char *sql =
        "INSERT INTO equations (name, formula, latex, description, variables, units, "
        "category, subcategory, tags, conditions, source, search_en) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)";

    sqlite3 *db = oeffneDatenbank(SQLITE_OPEN_READWRITE);
    if (db == NULL) {
        return -1;
    }
    sqlite3_stmt *stmt = bereiteVor(db, sql);
    if (stmt == NULL) {
        sqlite3_close(db);
        return -1;
    }

    bindeTextfelder(stmt, formel);
    int geaendert = fuehreAus(db, stmt);
    if (geaendert > 0) {
        formel->id = (int)sqlite3_last_insert_rowid(db);
    }

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    return geaendert > 0 ? 0 : -1;
}

int aktualisiereFormel(const Equation *formel)
{
    const char *sql =
        "UPDATE equations SET name = ?, formula = ?, latex = ?, description = ?, "
        "variables = ?, units = ?, category = ?, subcategory = ?, tags = ?, "
        "conditions = ?, source = ?, search_en = ? WHERE id = ?";

    sqlite3 *db = oeffneDatenbank(SQLITE_OPEN_READWRITE);
    if (db == NULL) {
        return -1;
    }
    sqlite3_stmt *stmt = bereiteVor(db, sql);
    if (stmt == NULL) {
        sqlite3_close(db);
        return -1;
    }

    bindeTextfelder(stmt, formel);
    sqlite3_bind_int(stmt, ANZAHL_TEXTFELDER + 1, formel->id);
    int geaendert = fuehreAus(db, stmt);

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    if (geaendert < 0) {
        return -1;
    }
    return geaendert == 0 ? 1 : 0;
}

int loescheFormel(int id)
{
    sqlite3 *db = oeffneDatenbank(SQLITE_OPEN_READWRITE);
    if (db == NULL) {
        return -1;
    }
    sqlite3_stmt *stmt = bereiteVor(db, "DELETE FROM equations WHERE id = ?");
    if (stmt == NULL) {
        sqlite3_close(db);
        return -1;
    }

    sqlite3_bind_int(stmt, 1, id);
    int geaendert = fuehreAus(db, stmt);

    sqlite3_finalize(stmt);
    sqlite3_close(db);
    if (geaendert < 0) {
        return -1;
    }
    return geaendert == 0 ? 1 : 0;
}

// ==========================================================================
// 4. Einzelwert lesen: ReadCellValue
// Created on 09.12.2026.
// ==========================================================================

// Read value from database using row ID and column name
// The returned string must be released with free().

char *ReadCellValue(int rowID, const char *column)
{
    sqlite3 *db = NULL;
    sqlite3_stmt *stmt = NULL;
    char *result = NULL;
    char query[256];
    int rc;

    // 1. Check if column name is valid
    const char *validColumns[] = {
        "id", "name", "formula", "latex",
        "description", "variables", "units",
        "category", "subcategory", "tags",
        "conditions", "source", "search_en"
    };

    int valid = 0;

    if (column == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < sizeof(validColumns) / sizeof(validColumns[0]); i++) {
        if (strcmp(column, validColumns[i]) == 0) {
            valid = 1;
            break;
        }
    }

    if (!valid) {
        printf("Ungültiger Spaltenname: %s\n", column);
        return NULL;
    }

    // 2. Open database and check access
    rc = sqlite3_open_v2(datenbankPfad(), &db,
                         SQLITE_OPEN_READONLY, NULL);

    if (rc != SQLITE_OK) {
        printf("Datenbank konnte nicht geöffnet werden: %s\n",
               sqlite3_errmsg(db));

        sqlite3_close(db);
        return NULL;
    }

    // 3. Create SQL query
    snprintf(query, sizeof(query),
             "SELECT \"%s\" FROM equations WHERE id = ?",
             column);

    // 4. Prepare SQL query
    rc = sqlite3_prepare_v2(db, query, -1, &stmt, NULL);

    if (rc != SQLITE_OK) {
        printf("SQL-Fehler: %s\n", sqlite3_errmsg(db));
        sqlite3_close(db);
        return NULL;
    }

    // 5. Bind row ID to SQL query
    rc = sqlite3_bind_int(stmt, 1, rowID);

    if (rc != SQLITE_OK) {
        printf("Zeilen-ID konnte nicht gesetzt werden.\n");
        sqlite3_finalize(stmt);
        sqlite3_close(db);
        return NULL;
    }

    // 6. Execute SQL query
    rc = sqlite3_step(stmt);

    // 7. Read and copy cell value
    if (rc == SQLITE_ROW) {
        const unsigned char *value =
            sqlite3_column_text(stmt, 0);

        if (value != NULL) {
            result = malloc(strlen((const char *)value) + 1);

            if (result != NULL) {
                strcpy(result, (const char *)value);
            }
        }
    }
    else if (rc == SQLITE_DONE) {
        printf("Zeile mit ID %d nicht gefunden.\n", rowID);
    }
    else {
        printf("Lesefehler: %s\n", sqlite3_errmsg(db));
    }

    // 8. Release database resources
    sqlite3_finalize(stmt);
    sqlite3_close(db);

    // 9. Return cell value
    return result;
}

// ==========================================================================
// 5. Suche
// Beschreibung: Stichwortsuche mit Relevanzbewertung und Kategoriefilter.
// Ablauf der Suche:
//   1. Suchtext normalisieren (klein, Umlaute ausgeschrieben) und in
//      einzelne Begriffe zerlegen.
//   2. Zu jedem deutschen Begriff passende englische Begriffe ergaenzen
//      (die Datenbank ist englisch, z.B. "Spannung" -> "voltage").
//   3. Jede Formel bewerten: pro Feld gibt es Punkte (Gewicht des Feldes
//      mal Qualitaet des Treffers: ganzes Wort > Wortanfang > Wortteil).
//      Durchsucht werden Name, Tags, Kategorie (englisch und deutsch),
//      Beschreibung, Variablen, Einheiten, Formel, Bedingungen und Quelle.
//      Der englische Originaltext (Spalte search_en) wird ebenfalls
//      durchsucht, so funktionieren auch englische Suchbegriffe.
//   4. Findet ein Begriff nichts, werden nacheinander versucht:
//      Wortformen ("Widerstaende" -> "Widerstand"), zusammengesetzte
//      Woerter ("Kondensatorladung" -> "Kondensator" + "Ladung") und
//      Tippfehler ("Kondesator" -> "Kondensator").
//   5. Bonus, wenn die ganze Suchphrase im Namen steht.
//   6. Sortieren: meiste gefundene Begriffe, dann Punkte, dann ID.
// ==========================================================================

#define MAX_BEGRIFFE 16
#define MAX_BEGRIFF_LAENGE 64
#define MAX_ALTERNATIVEN 6

// Gewichte der einzelnen Felder
enum {
    GEWICHT_NAME = 10,
    GEWICHT_TAGS = 8,
    GEWICHT_KATEGORIE = 4,
    GEWICHT_BESCHREIBUNG = 3,
    GEWICHT_VARIABLEN = 2,      // Variablen und Einheiten
    GEWICHT_FORMEL = 2,
    GEWICHT_BEDINGUNGEN = 1,
    GEWICHT_QUELLE = 1,
    GEWICHT_ENGLISCH = 5,       // englischer Originaltext (search_en)
    BONUS_NAME_GLEICH = 30,     // Suchtext = Name der Formel
    BONUS_PHRASE_NAME = 25,     // mehrere Begriffe stehen zusammen im Namen
    BONUS_PHRASE_SONST = 10     // ... in Stichwoertern oder englischem Text
};

// Qualitaet eines Treffers innerhalb eines Feldes
enum {
    TREFFER_UNSCHARF = 1,    // Tippfehler oder zusammengesetztes Wort
    TREFFER_WORTTEIL = 1,    // "charge" in "discharge"
    TREFFER_WORTANFANG = 2,  // "capac" in "capacitor"
    TREFFER_GANZES_WORT = 3  // "ohm" in "Ohm law"
};

// Deutsche Suchbegriffe (normalisiert, als Wortanfang) und ihre englischen
// Entsprechungen in der Datenbank.
typedef struct {
    const char *deutsch;
    const char *englisch[3];
} Synonym;

static const Synonym SYNONYME[] = {
    {"spannung", {"voltage"}},
    {"strom", {"current"}},
    {"widerstand", {"resistance", "resistor"}},
    {"ladung", {"charge"}},
    {"kondensator", {"capacitor"}},
    {"kapazitaet", {"capacitance"}},
    {"spule", {"inductor", "coil"}},
    {"induktivitaet", {"inductance"}},
    {"feldstaerke", {"field strength"}},
    {"feld", {"field"}},
    {"elektrisch", {"electric"}},
    {"magnet", {"magnet"}},
    {"permeabilitaet", {"permeability"}},
    {"permittivitaet", {"permittivity"}},
    {"leiter", {"conductor"}},
    {"knoten", {"node"}},
    {"masche", {"loop"}},
    {"energie", {"energy"}},
    {"leistung", {"power"}},
    {"arbeit", {"work"}},
    {"kraft", {"force"}},
    {"masse", {"mass"}},
    {"geschwindigkeit", {"velocity", "speed"}},
    {"beschleunigung", {"acceleration"}},
    {"bewegung", {"motion", "kinematics"}},
    {"drehimpuls", {"angular momentum"}},
    {"impuls", {"momentum"}},
    {"drehmoment", {"torque"}},
    {"drehung", {"rotation"}},
    {"traegheit", {"inertia"}},
    {"reibung", {"friction"}},
    {"feder", {"spring"}},
    {"druck", {"pressure"}},
    {"dichte", {"density"}},
    {"schwerkraft", {"gravity", "gravitational"}},
    {"gravitation", {"gravity", "gravitational"}},
    {"hoehe", {"height"}},
    {"zeit", {"time"}},
    {"weg", {"displacement", "position"}},
    {"strecke", {"displacement", "distance"}},
    {"verschiebung", {"displacement"}},
    {"winkel", {"angle", "angular"}},
    {"frequenz", {"frequency"}},
    {"periode", {"period"}},
    {"kreis", {"circular", "circle"}},
    {"zentripetal", {"centripetal"}},
    {"kinetisch", {"kinetic"}},
    {"potentiell", {"potential"}},
    {"potenziell", {"potential"}},
    {"wirkungsgrad", {"efficiency"}},
    {"flaeche", {"area"}},
    {"laenge", {"length"}},
    {"ableitung", {"derivative"}},
    {"stammfunktion", {"antiderivative"}},
    {"grenzwert", {"limit"}},
    {"produkt", {"product"}},
    {"kette", {"chain"}},
    {"potenz", {"power"}},
    {"folge", {"sequence"}},
    {"reihe", {"series"}},
    {"summe", {"sum"}},
    {"vektor", {"vector"}},
    {"skalarprodukt", {"dot product", "scalar product"}},
    {"kreuzprodukt", {"cross product"}},
    {"betrag", {"magnitude", "norm"}},
    {"projektion", {"projection"}},
    {"komplex", {"complex"}},
    {"gerade", {"line"}},
    {"ebene", {"plane"}},
    {"parabel", {"parabola"}},
    {"quadratisch", {"quadratic"}},
    {"nullstelle", {"roots"}},
    {"wurzel", {"root"}},
    {"steigung", {"slope"}},
    {"logarithmus", {"logarithm"}},
    {"exponent", {"exponential"}},
    {"sinus", {"sine"}},
    {"kosinus", {"cosine"}},
    {"cosinus", {"cosine"}},
    {"tangens", {"tangent"}},
    {"kotangens", {"cotangent"}},
    {"cotangens", {"cotangent"}},
    {"hyperbol", {"hyperbolic"}},
    {"identitaet", {"identity"}},
    {"entladung", {"discharge"}},
};

// Normalisierte Felder einer Formel (einmal pro Suche berechnet)
typedef struct {
    char name[256];
    char tags[512];
    char kategorie[512];
    char beschreibung[1024];
    char variablen[1024];
    char formel[512];
    char bedingungen[512];
    char quelle[512];
    char englisch[2048];
} NormalisierteFormel;

typedef struct {
    char alternativen[MAX_ALTERNATIVEN][MAX_BEGRIFF_LAENGE];
    int anzahl;
} Suchbegriff;

// ---------------------------------------------------------------------------
// Text normalisieren
// ---------------------------------------------------------------------------

// Haengt text an ausgabe an, wenn noch Platz ist (mit Abschluss-Null).
static size_t haengeAn(char *ausgabe, size_t position, size_t groesse, const char *text)
{
    size_t laenge = strlen(text);
    if (position + laenge + 1 > groesse) {
        return position;
    }
    memcpy(ausgabe + position, text, laenge);
    return position + laenge;
}

void normalisiereText(const char *eingabe, char *ausgabe, size_t groesse)
{
    size_t j = 0;

    if (groesse == 0) {
        return;
    }
    if (eingabe == NULL) {
        ausgabe[0] = '\0';
        return;
    }

    for (size_t i = 0; eingabe[i] != '\0'; i++) {
        unsigned char c = (unsigned char)eingabe[i];
        unsigned char naechstes = (unsigned char)eingabe[i + 1];

        if (c < 0x80) {
            char klein[2] = {(char)tolower(c), '\0'};
            j = haengeAn(ausgabe, j, groesse, klein);
        } else if (c == 0xC3 && naechstes >= 0x80 && naechstes <= 0xBF) {
            // Lateinische Buchstaben mit Akzent (UTF-8: C3 xx)
            const char *ersatz;
            switch (naechstes) {
                case 0xA4: case 0x84: ersatz = "ae"; break;  // ä Ä
                case 0xB6: case 0x96: ersatz = "oe"; break;  // ö Ö
                case 0xBC: case 0x9C: ersatz = "ue"; break;  // ü Ü
                case 0x9F:            ersatz = "ss"; break;  // ß
                case 0xA0: case 0xA1: case 0xA2: case 0x80: case 0x81: case 0x82:
                                      ersatz = "a"; break;   // à á â
                case 0xA8: case 0xA9: case 0xAA: case 0xAB:
                case 0x88: case 0x89: case 0x8A: case 0x8B:
                                      ersatz = "e"; break;   // è é ê ë
                case 0xB2: case 0xB3: case 0xB4: case 0x92: case 0x93: case 0x94:
                                      ersatz = "o"; break;   // ò ó ô
                case 0xA7: case 0x87: ersatz = "c"; break;   // ç
                default:              ersatz = NULL; break;
            }
            if (ersatz != NULL) {
                j = haengeAn(ausgabe, j, groesse, ersatz);
            } else {
                char roh[3] = {(char)c, (char)naechstes, '\0'};
                j = haengeAn(ausgabe, j, groesse, roh);
            }
            i++;
        } else {
            // Andere Zeichen (z.B. griechische Buchstaben) unveraendert
            // uebernehmen, aber nie mitten in einem Zeichen abschneiden.
            size_t laenge = 1;
            while ((((unsigned char)eingabe[i + laenge]) & 0xC0) == 0x80) {
                laenge++;
            }
            if (j + laenge + 1 <= groesse) {
                memcpy(ausgabe + j, eingabe + i, laenge);
                j += laenge;
            }
            i += laenge - 1;
        }
    }
    ausgabe[j] = '\0';
}

// ---------------------------------------------------------------------------
// Suchbegriffe vorbereiten
// ---------------------------------------------------------------------------

static void fuegeAlternativeHinzu(Suchbegriff *begriff, const char *text)
{
    if (begriff->anzahl >= MAX_ALTERNATIVEN) {
        return;
    }
    for (int i = 0; i < begriff->anzahl; i++) {
        if (strcmp(begriff->alternativen[i], text) == 0) {
            return;
        }
    }
    strncpy(begriff->alternativen[begriff->anzahl], text, MAX_BEGRIFF_LAENGE - 1);
    begriff->alternativen[begriff->anzahl][MAX_BEGRIFF_LAENGE - 1] = '\0';
    begriff->anzahl++;
}

static int istTrennzeichen(char c)
{
    return c == ' ' || c == '\t' || c == ',' || c == ';';
}

// Zerlegt den Suchtext in Begriffe. Rueckgabe: Anzahl Begriffe.
static int zerlegeSuchtext(const char *suchtext, Suchbegriff *begriffe)
{
    char normalisiert[1024];
    int anzahl = 0;

    normalisiereText(suchtext, normalisiert, sizeof(normalisiert));

    const char *p = normalisiert;
    while (*p != '\0' && anzahl < MAX_BEGRIFFE) {
        while (istTrennzeichen(*p)) {
            p++;
        }
        if (*p == '\0') {
            break;
        }

        char wort[MAX_BEGRIFF_LAENGE];
        size_t laenge = 0;
        while (*p != '\0' && !istTrennzeichen(*p)) {
            if (laenge < MAX_BEGRIFF_LAENGE - 1) {
                wort[laenge++] = *p;
            }
            p++;
        }
        wort[laenge] = '\0';

        // Doppelte Begriffe nur einmal zaehlen
        int doppelt = 0;
        for (int i = 0; i < anzahl; i++) {
            if (strcmp(begriffe[i].alternativen[0], wort) == 0) {
                doppelt = 1;
            }
        }
        if (doppelt) {
            continue;
        }

        Suchbegriff *begriff = &begriffe[anzahl++];
        begriff->anzahl = 0;
        fuegeAlternativeHinzu(begriff, wort);

        // Englische Entsprechungen deutscher Begriffe ergaenzen
        for (size_t s = 0; s < sizeof(SYNONYME) / sizeof(SYNONYME[0]); s++) {
            size_t schluessel = strlen(SYNONYME[s].deutsch);
            if (strncmp(wort, SYNONYME[s].deutsch, schluessel) == 0) {
                for (int e = 0; e < 3 && SYNONYME[s].englisch[e] != NULL; e++) {
                    fuegeAlternativeHinzu(begriff, SYNONYME[s].englisch[e]);
                }
            }
        }
    }
    return anzahl;
}

// ---------------------------------------------------------------------------
// Bewertung
// ---------------------------------------------------------------------------

static int istWortzeichen(char c)
{
    unsigned char u = (unsigned char)c;
    return isalnum(u) || u == '_' || u >= 0x80;
}

// Wie gut kommt begriff woertlich in text vor? 0 = gar nicht.
// Sehr kurze Begriffe (1-2 Zeichen, z.B. Variablen wie "U") zaehlen nur
// als ganzes Wort, sonst wuerden sie in fast jeder Formel gefunden.
static int direkterTreffer(const char *text, const char *begriff)
{
    size_t laenge = strlen(begriff);
    int nurGanzesWort = laenge <= 2;
    int beste = 0;

    if (laenge == 0) {
        return 0;
    }

    for (const char *p = strstr(text, begriff); p != NULL; p = strstr(p + 1, begriff)) {
        int anfang = (p == text) || !istWortzeichen(p[-1]);
        int ende = !istWortzeichen(p[laenge]);
        int qualitaet;

        if (anfang && ende) {
            qualitaet = TREFFER_GANZES_WORT;
        } else if (anfang) {
            qualitaet = TREFFER_WORTANFANG;
        } else {
            qualitaet = TREFFER_WORTTEIL;
        }

        if (nurGanzesWort && qualitaet != TREFFER_GANZES_WORT) {
            continue;
        }
        if (qualitaet > beste) {
            beste = qualitaet;
        }
        if (beste == TREFFER_GANZES_WORT) {
            break;
        }
    }
    return beste;
}

// --- Wortformen -----------------------------------------------------------

// Ersetzt ae/oe/ue durch a/o/u ("kraefte" -> "krafte"), fuer Plurale mit Umlaut.
static void ohneUmlaut(const char *wort, char *ausgabe, size_t groesse)
{
    size_t j = 0;
    for (size_t i = 0; wort[i] != '\0' && j + 1 < groesse; i++) {
        ausgabe[j++] = wort[i];
        if ((wort[i] == 'a' || wort[i] == 'o' || wort[i] == 'u') && wort[i + 1] == 'e') {
            i++;
        }
    }
    ausgabe[j] = '\0';
}

// Liefert Wortstaemme: Endungen wie -en, -n, -e, -s, -er werden abgeschnitten,
// zusaetzlich jeweils ohne Umlaut. Rueckgabe: Anzahl Staemme.
static int wortstaemme(const char *wort, char staemme[][MAX_BEGRIFF_LAENGE], int max)
{
    static const char *const ENDUNGEN[] = {"ungen", "en", "er", "es", "n", "s", "e"};
    size_t laenge = strlen(wort);
    int anzahl = 0;

    for (size_t i = 0; i < sizeof(ENDUNGEN) / sizeof(ENDUNGEN[0]) && anzahl + 2 <= max; i++) {
        size_t endung = strlen(ENDUNGEN[i]);
        if (laenge >= endung + 4 && strcmp(wort + laenge - endung, ENDUNGEN[i]) == 0) {
            size_t stamm = laenge - endung;
            if (strcmp(ENDUNGEN[i], "ungen") == 0) {
                stamm += 3;   // "spannungen" -> "spannung"
            }
            memcpy(staemme[anzahl], wort, stamm);
            staemme[anzahl][stamm] = '\0';
            ohneUmlaut(staemme[anzahl], staemme[anzahl + 1], MAX_BEGRIFF_LAENGE);
            anzahl += strcmp(staemme[anzahl], staemme[anzahl + 1]) == 0 ? 1 : 2;
        }
    }
    if (anzahl < max) {
        ohneUmlaut(wort, staemme[anzahl], MAX_BEGRIFF_LAENGE);
        if (strcmp(staemme[anzahl], wort) != 0) {
            anzahl++;
        }
    }
    return anzahl;
}

// Treffer ueber eine andere Wortform (hoechstens "Wortanfang").
static int wortformTreffer(const char *text, const char *begriff)
{
    char staemme[16][MAX_BEGRIFF_LAENGE];
    int anzahl = wortstaemme(begriff, staemme, 16);
    int beste = 0;

    for (int i = 0; i < anzahl; i++) {
        int q = direkterTreffer(text, staemme[i]);
        if (q > beste) {
            beste = q;
        }
    }
    return beste > TREFFER_WORTANFANG ? TREFFER_WORTANFANG : beste;
}

// --- Zusammengesetzte Woerter ---------------------------------------------

// "kondensatorladung": beide Teile (je mind. 4 Buchstaben) muessen im Text
// vorkommen, z.B. in "Ladung eines Plattenkondensators".
static int kompositumTreffer(const char *text, const char *begriff)
{
    size_t laenge = strlen(begriff);
    char links[MAX_BEGRIFF_LAENGE];

    if (laenge < 8) {
        return 0;
    }
    for (size_t teil = 4; teil + 4 <= laenge; teil++) {
        const char *rechts = begriff + teil;
        memcpy(links, begriff, teil);
        links[teil] = '\0';

        int linksOk = direkterTreffer(text, links) > 0;
        if (!linksOk && links[teil - 1] == 's' && teil > 4) {
            links[teil - 1] = '\0';   // Fugen-s: "geschwindigkeits|aenderung"
            linksOk = direkterTreffer(text, links) > 0;
        }
        if (linksOk && (direkterTreffer(text, rechts) > 0 || wortformTreffer(text, rechts) > 0)) {
            return TREFFER_UNSCHARF;
        }
    }
    return 0;
}

// --- Tippfehler -----------------------------------------------------------

// Abstand zweier Woerter: Anzahl Einfuegen, Loeschen, Ersetzen oder
// Vertauschen zweier Nachbarbuchstaben (Damerau-Levenshtein).
static int editierAbstand(const char *a, size_t la, const char *b, size_t lb)
{
    int d[MAX_BEGRIFF_LAENGE + 1][MAX_BEGRIFF_LAENGE + 1];

    if (la > MAX_BEGRIFF_LAENGE || lb > MAX_BEGRIFF_LAENGE) {
        return 99;
    }
    for (size_t i = 0; i <= la; i++) d[i][0] = (int)i;
    for (size_t j = 0; j <= lb; j++) d[0][j] = (int)j;

    for (size_t i = 1; i <= la; i++) {
        for (size_t j = 1; j <= lb; j++) {
            int kosten = a[i - 1] == b[j - 1] ? 0 : 1;
            int wert = d[i - 1][j] + 1;
            if (d[i][j - 1] + 1 < wert) wert = d[i][j - 1] + 1;
            if (d[i - 1][j - 1] + kosten < wert) wert = d[i - 1][j - 1] + kosten;
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]
                && d[i - 2][j - 2] + 1 < wert) {
                wert = d[i - 2][j - 2] + 1;
            }
            d[i][j] = wert;
        }
    }
    return d[la][lb];
}

// Findet Woerter im Text, die sich nur durch einen Tippfehler unterscheiden
// (ab 5 Buchstaben 1 Fehler, ab 8 Buchstaben 2 Fehler).
static int tippfehlerTreffer(const char *text, const char *begriff)
{
    size_t laenge = strlen(begriff);
    size_t erlaubt = laenge >= 8 ? 2 : 1;
    const char *p = text;

    if (laenge < 5) {
        return 0;
    }
    while (*p != '\0') {
        while (*p != '\0' && !istWortzeichen(*p)) {
            p++;
        }
        const char *anfang = p;
        while (*p != '\0' && istWortzeichen(*p)) {
            p++;
        }
        size_t wortLaenge = (size_t)(p - anfang);
        if (wortLaenge < 4) {
            continue;
        }
        // ganzes Wort oder Wortanfang gleicher Laenge ("kondesat" ~ "kondensa...")
        if (wortLaenge + erlaubt >= laenge && wortLaenge <= laenge + erlaubt
            && (size_t)editierAbstand(begriff, laenge, anfang, wortLaenge) <= erlaubt) {
            return TREFFER_UNSCHARF;
        }
        if (wortLaenge > laenge
            && (size_t)editierAbstand(begriff, laenge, anfang, laenge) <= erlaubt
            && begriff[0] == anfang[0]) {
            return TREFFER_UNSCHARF;
        }
    }
    return 0;
}

// Wie gut passt begriff zu text? Erst woertlich, sonst ueber Wortformen,
// zusammengesetzte Woerter und zuletzt Tippfehler.
static int trefferQualitaet(const char *text, const char *begriff)
{
    int q = direkterTreffer(text, begriff);
    if (q > 0 || strlen(begriff) <= 2) {
        return q;
    }
    q = wortformTreffer(text, begriff);
    if (q > 0) {
        return q;
    }
    q = kompositumTreffer(text, begriff);
    if (q > 0) {
        return q;
    }
    return tippfehlerTreffer(text, begriff);
}

static int bewerteText(const NormalisierteFormel *f, const char *text)
{
    return GEWICHT_NAME * trefferQualitaet(f->name, text)
         + GEWICHT_TAGS * trefferQualitaet(f->tags, text)
         + GEWICHT_KATEGORIE * trefferQualitaet(f->kategorie, text)
         + GEWICHT_BESCHREIBUNG * trefferQualitaet(f->beschreibung, text)
         + GEWICHT_VARIABLEN * trefferQualitaet(f->variablen, text)
         + GEWICHT_FORMEL * trefferQualitaet(f->formel, text)
         + GEWICHT_BEDINGUNGEN * trefferQualitaet(f->bedingungen, text)
         + GEWICHT_QUELLE * trefferQualitaet(f->quelle, text)
         + GEWICHT_ENGLISCH * trefferQualitaet(f->englisch, text);
}

static void normalisiereFormel(const Equation *e, NormalisierteFormel *f)
{
    char kategorie[512];
    char variablen[1024];
    size_t laenge = 0;
    const char *teile[4] = {
        e->category, e->subcategory, aufDeutsch(e->category), aufDeutsch(e->subcategory)
    };

    // Kategorie englisch und deutsch, damit "Physik" und "Physics" passen
    kategorie[0] = '\0';
    for (int i = 0; i < 4; i++) {
        laenge = haengeAn(kategorie, laenge, sizeof(kategorie), teile[i] != NULL ? teile[i] : "");
        laenge = haengeAn(kategorie, laenge, sizeof(kategorie), " | ");
        kategorie[laenge] = '\0';
    }

    normalisiereText(e->name, f->name, sizeof(f->name));
    normalisiereText(e->tags, f->tags, sizeof(f->tags));
    normalisiereText(kategorie, f->kategorie, sizeof(f->kategorie));
    normalisiereText(e->description, f->beschreibung, sizeof(f->beschreibung));

    // Variablen und Einheiten zusammen, damit auch "ohm" oder "m/s^2" gefunden wird
    laenge = haengeAn(variablen, 0, sizeof(variablen), e->variables != NULL ? e->variables : "");
    laenge = haengeAn(variablen, laenge, sizeof(variablen), " | ");
    laenge = haengeAn(variablen, laenge, sizeof(variablen), e->units != NULL ? e->units : "");
    variablen[laenge] = '\0';
    normalisiereText(variablen, f->variablen, sizeof(f->variablen));
    normalisiereText(e->formula, f->formel, sizeof(f->formel));
    normalisiereText(e->conditions, f->bedingungen, sizeof(f->bedingungen));
    normalisiereText(e->source, f->quelle, sizeof(f->quelle));
    normalisiereText(e->search_en, f->englisch, sizeof(f->englisch));
}

// Bonuspunkte, wenn der ganze Suchtext bzw. die Phrase zusammen vorkommt.
static int phrasenBonus(const NormalisierteFormel *f, const char *phrase, int anzahlBegriffe)
{
    if (phrase[0] == '\0') {
        return 0;
    }
    if (strcmp(f->name, phrase) == 0) {
        return BONUS_NAME_GLEICH;
    }
    if (anzahlBegriffe < 2) {
        return 0;
    }
    if (strstr(f->name, phrase) != NULL) {
        return BONUS_PHRASE_NAME;
    }
    if (strstr(f->tags, phrase) != NULL || strstr(f->englisch, phrase) != NULL) {
        return BONUS_PHRASE_SONST;
    }
    return 0;
}

static int passtZurKategorie(const Equation *e, const char *kategorie, const char *unterkategorie)
{
    if (kategorie != NULL && kategorie[0] != '\0'
        && vergleicheOhneGross(e->category, kategorie) != 0) {
        return 0;
    }
    if (unterkategorie != NULL && unterkategorie[0] != '\0'
        && vergleicheOhneGross(e->subcategory, unterkategorie) != 0) {
        return 0;
    }
    return 1;
}

static int vergleicheTreffer(const void *a, const void *b)
{
    const Suchtreffer *x = a;
    const Suchtreffer *y = b;

    if (x->begriffe != y->begriffe) {
        return y->begriffe - x->begriffe;
    }
    if (x->punkte != y->punkte) {
        return y->punkte - x->punkte;
    }
    return x->formel->id - y->formel->id;
}

// ---------------------------------------------------------------------------
// Oeffentliche Funktionen
// ---------------------------------------------------------------------------

int sucheFormeln(const FormelListe *liste, const char *suchtext, const char *kategorie,
                 Suchtreffer *treffer, int maxTreffer)
{
    Suchbegriff begriffe[MAX_BEGRIFFE];
    NormalisierteFormel normalisiert;
    int anzahlBegriffe;
    int anzahl = 0;

    if (liste == NULL || liste->anzahl == 0 || suchtext == NULL) {
        return 0;
    }
    anzahlBegriffe = zerlegeSuchtext(suchtext, begriffe);
    if (anzahlBegriffe == 0) {
        return 0;
    }

    // Suchbegriffe mit je einem Leerzeichen, z.B. "kinetische energie"
    char phrase[MAX_BEGRIFFE * MAX_BEGRIFF_LAENGE];
    size_t phrasenLaenge = 0;
    for (int b = 0; b < anzahlBegriffe; b++) {
        if (b > 0) {
            phrasenLaenge = haengeAn(phrase, phrasenLaenge, sizeof(phrase), " ");
        }
        phrasenLaenge = haengeAn(phrase, phrasenLaenge, sizeof(phrase), begriffe[b].alternativen[0]);
    }
    phrase[phrasenLaenge] = '\0';

    Suchtreffer *alle = malloc(sizeof(Suchtreffer) * (size_t)liste->anzahl);
    if (alle == NULL) {
        return 0;
    }

    for (int i = 0; i < liste->anzahl; i++) {
        const Equation *e = &liste->formeln[i];
        int punkte = 0;
        int gefunden = 0;

        if (!passtZurKategorie(e, kategorie, NULL)) {
            continue;
        }
        normalisiereFormel(e, &normalisiert);

        for (int b = 0; b < anzahlBegriffe; b++) {
            int beste = 0;
            for (int a = 0; a < begriffe[b].anzahl; a++) {
                int wert = bewerteText(&normalisiert, begriffe[b].alternativen[a]);
                if (wert > beste) {
                    beste = wert;
                }
            }
            if (beste > 0) {
                punkte += beste;
                gefunden++;
            }
        }

        if (gefunden > 0) {
            punkte += phrasenBonus(&normalisiert, phrase, anzahlBegriffe);
            alle[anzahl].formel = e;
            alle[anzahl].punkte = punkte;
            alle[anzahl].begriffe = gefunden;
            anzahl++;
        }
    }

    qsort(alle, (size_t)anzahl, sizeof(Suchtreffer), vergleicheTreffer);
    for (int i = 0; i < anzahl && i < maxTreffer; i++) {
        treffer[i] = alle[i];
    }
    free(alle);
    return anzahl;
}

int filtereFormeln(const FormelListe *liste, const char *kategorie, const char *unterkategorie,
                   Suchtreffer *treffer, int maxTreffer)
{
    int anzahl = 0;

    if (liste == NULL) {
        return 0;
    }
    for (int i = 0; i < liste->anzahl; i++) {
        const Equation *e = &liste->formeln[i];
        if (!passtZurKategorie(e, kategorie, unterkategorie)) {
            continue;
        }
        if (anzahl < maxTreffer) {
            treffer[anzahl].formel = e;
            treffer[anzahl].punkte = 0;
            treffer[anzahl].begriffe = 0;
        }
        anzahl++;
    }
    return anzahl;
}

static int vergleicheKategorien(const void *a, const void *b)
{
    const Kategorie *x = a;
    const Kategorie *y = b;
    return vergleicheOhneGross(aufDeutsch(x->name), aufDeutsch(y->name));
}

int sammleKategorien(const FormelListe *liste, const char *kategorie,
                     Kategorie *kategorien, int max)
{
    int anzahl = 0;

    if (liste == NULL) {
        return 0;
    }
    for (int i = 0; i < liste->anzahl; i++) {
        const Equation *e = &liste->formeln[i];
        const char *name;
        int gefunden = 0;

        if (kategorie == NULL) {
            name = e->category;
        } else if (vergleicheOhneGross(e->category, kategorie) == 0) {
            name = e->subcategory;
        } else {
            continue;
        }

        for (int k = 0; k < anzahl; k++) {
            if (vergleicheOhneGross(kategorien[k].name, name) == 0) {
                kategorien[k].anzahl++;
                gefunden = 1;
                break;
            }
        }
        if (!gefunden && anzahl < max) {
            strncpy(kategorien[anzahl].name, name, sizeof(kategorien[anzahl].name) - 1);
            kategorien[anzahl].name[sizeof(kategorien[anzahl].name) - 1] = '\0';
            kategorien[anzahl].anzahl = 1;
            anzahl++;
        }
    }

    qsort(kategorien, (size_t)anzahl, sizeof(Kategorie), vergleicheKategorien);
    return anzahl;
}

// ==========================================================================
// 6. Menue, Ausgabe und Dialoge
// Beschreibung: Hauptmenue der Formelsammlung, Ausgabe der Formeln und
//               Dialoge zum Suchen, Durchblaettern, Hinzufuegen,
//               Bearbeiten und Loeschen.
// ==========================================================================

#define LINIE "------------------------------------------------------------------------------"
#define TEXTBREITE 78       // maximale Zeilenbreite der Ausgabe
#define EINZUG 17           // Einzug der Werte in der Detailansicht
#define MAX_ANZEIGE 25      // maximale Anzahl angezeigter Suchtreffer
#define MAX_KATEGORIEN 64
#define MAX_PAARE 32

static void sucheDialog(const FormelListe *liste, const char *kategorie);

// ===========================================================================
// Ausgabe
// ===========================================================================

// Anzahl Zeichen (nicht Bytes) in den ersten bytes Bytes eines UTF-8-Textes.
static int zeichenZaehlen(const char *text, size_t bytes)
{
    int anzahl = 0;
    for (size_t i = 0; i < bytes && text[i] != '\0'; i++) {
        if ((((unsigned char)text[i]) & 0xC0) != 0x80) {
            anzahl++;
        }
    }
    return anzahl;
}

// Gibt text in einer Spalte fester Breite aus, zu lange Texte enden mit "...".
static void druckeSpalte(const char *text, int breite)
{
    int anzahl = zeichenZaehlen(text, strlen(text));

    if (anzahl <= breite) {
        printf("%s%*s", text, breite - anzahl, "");
        return;
    }

    const char *p = text;
    for (int z = 0; z < breite - 3 && *p != '\0'; z++) {
        p++;
        while ((((unsigned char)*p) & 0xC0) == 0x80) {
            p++;
        }
    }
    fwrite(text, 1, (size_t)(p - text), stdout);
    printf("...");
}

// Gibt text mit Zeilenumbruechen an Wortgrenzen aus. Die erste Zeile
// beginnt an der aktuellen Position (Spalte einzug), Folgezeilen werden
// eingerueckt.
static void druckeUmbrochen(const char *text, int einzug)
{
    int spalte = einzug;
    const char *p = text;

    while (*p == ' ') {
        p++;
    }
    while (*p != '\0') {
        const char *ende = p;
        while (*ende != '\0' && *ende != ' ') {
            ende++;
        }
        int laenge = zeichenZaehlen(p, (size_t)(ende - p));

        if (spalte > einzug) {
            if (spalte + 1 + laenge > TEXTBREITE) {
                printf("\n%*s", einzug, "");
                spalte = einzug;
            } else {
                putchar(' ');
                spalte++;
            }
        }
        fwrite(p, 1, (size_t)(ende - p), stdout);
        spalte += laenge;

        p = ende;
        while (*p == ' ') {
            p++;
        }
    }
    putchar('\n');
}

// "  Bezeichnung:   Wert" - leere Felder werden weggelassen.
static void druckeFeld(const char *bezeichnung, const char *text)
{
    if (text == NULL || text[0] == '\0') {
        return;
    }
    printf("  ");
    druckeSpalte(bezeichnung, EINZUG - 2);   // zaehlt Zeichen statt Bytes (ö, ä, ...)
    druckeUmbrochen(text, EINZUG);
}

// ---------------------------------------------------------------------------
// Variablen und Einheiten zusammenfuehren
// Datenbank: variables = "U: voltage; R: resistance"
//            units     = "U: V; R: ohm"
// Ausgabe:   U = voltage [V]
//            R = resistance [ohm]
// ---------------------------------------------------------------------------

typedef struct {
    char schluessel[64];
    char wert[256];
    int benutzt;
} Paar;

// Zerlegt "a: x; b: y" in Paare. Rueckgabe: Anzahl Paare oder -1, wenn der
// Text nicht in diesem Format ist (z.B. "Application dependent").
static int zerlegePaare(const char *text, Paar *paare, int max)
{
    char kopie[1024];
    char *teil = kopie;
    int anzahl = 0;

    kopiereBegrenzt(kopie, sizeof(kopie), text);
    while (teil != NULL && anzahl < max) {
        char *naechster = strchr(teil, ';');
        if (naechster != NULL) {
            *naechster = '\0';
            naechster++;
        }
        trimme(teil);
        if (teil[0] != '\0') {
            char *doppelpunkt = strchr(teil, ':');
            if (doppelpunkt == NULL) {
                return -1;
            }
            *doppelpunkt = '\0';
            trimme(teil);
            trimme(doppelpunkt + 1);
            kopiereBegrenzt(paare[anzahl].schluessel, sizeof(paare[anzahl].schluessel), teil);
            kopiereBegrenzt(paare[anzahl].wert, sizeof(paare[anzahl].wert), doppelpunkt + 1);
            paare[anzahl].benutzt = 0;
            anzahl++;
        }
        teil = naechster;
    }
    return anzahl;
}

// Liest aus einer Komma-Liste ("s,s_M") das naechste Symbol.
static int naechstesSymbol(const char **position, char *symbol, size_t groesse)
{
    const char *p = *position;
    if (*p == '\0') {
        return 0;
    }
    const char *ende = strchr(p, ',');
    size_t laenge = ende != NULL ? (size_t)(ende - p) : strlen(p);
    if (laenge >= groesse) {
        laenge = groesse - 1;
    }
    memcpy(symbol, p, laenge);
    symbol[laenge] = '\0';
    trimme(symbol);
    *position = ende != NULL ? ende + 1 : p + strlen(p);
    return 1;
}

static int listeEnthaelt(const char *liste, const char *symbol)
{
    char teil[64];
    const char *p = liste;
    while (naechstesSymbol(&p, teil, sizeof(teil))) {
        if (strcmp(teil, symbol) == 0) {
            return 1;
        }
    }
    return 0;
}

static Paar *einheitFuerSymbol(Paar *einheiten, int anzahl, const char *symbol)
{
    for (int i = 0; i < anzahl; i++) {
        if (strcmp(einheiten[i].schluessel, symbol) == 0) {
            return &einheiten[i];
        }
    }
    for (int i = 0; i < anzahl; i++) {
        if (listeEnthaelt(einheiten[i].schluessel, symbol)) {
            return &einheiten[i];
        }
    }
    return NULL;
}

// Sucht die Einheit zu einer Variablen (oder Variablenliste wie "a,b,c").
static const char *einheitFuer(Paar *einheiten, int anzahl, const char *schluessel)
{
    Paar *treffer = einheitFuerSymbol(einheiten, anzahl, schluessel);

    if (treffer == NULL && strchr(schluessel, ',') != NULL) {
        // Alle Symbole der Liste muessen dieselbe Einheit haben
        Paar *gefunden[16];
        int anzahlGefunden = 0;
        int passt = 1;
        char symbol[64];
        const char *p = schluessel;

        while (passt && naechstesSymbol(&p, symbol, sizeof(symbol)) && anzahlGefunden < 16) {
            Paar *e = einheitFuerSymbol(einheiten, anzahl, symbol);
            if (e == NULL || (anzahlGefunden > 0 && strcmp(e->wert, gefunden[0]->wert) != 0)) {
                passt = 0;
            } else {
                gefunden[anzahlGefunden++] = e;
            }
        }
        if (passt && anzahlGefunden > 0) {
            for (int i = 1; i < anzahlGefunden; i++) {
                gefunden[i]->benutzt = 1;
            }
            treffer = gefunden[0];
        }
    }
    if (treffer == NULL) {
        treffer = einheitFuerSymbol(einheiten, anzahl, "Alle");
    }
    if (treffer == NULL) {
        treffer = einheitFuerSymbol(einheiten, anzahl, "All");
    }
    if (treffer == NULL) {
        return NULL;
    }
    treffer->benutzt = 1;
    return treffer->wert;
}

static void zeigeVariablen(const char *variablen, const char *einheiten)
{
    Paar vars[MAX_PAARE];
    Paar units[MAX_PAARE];
    int anzahlVars = (variablen != NULL && variablen[0] != '\0')
                     ? zerlegePaare(variablen, vars, MAX_PAARE) : 0;
    int anzahlUnits = (einheiten != NULL && einheiten[0] != '\0')
                      ? zerlegePaare(einheiten, units, MAX_PAARE) : 0;
    int einheitenVollstaendig = anzahlUnits >= 0;

    if (anzahlVars < 0) {
        druckeFeld("Variablen:", variablen);
    } else if (anzahlVars > 0) {
        printf("  Variablen:\n");
        for (int i = 0; i < anzahlVars; i++) {
            printf("    %s = %s", vars[i].schluessel, vars[i].wert);
            const char *einheit = anzahlUnits > 0
                                  ? einheitFuer(units, anzahlUnits, vars[i].schluessel) : NULL;
            if (einheit != NULL) {
                if (strchr(einheit, '[') != NULL) {
                    printf("   (Einheit: %s)", einheit);
                } else {
                    printf(" [%s]", einheit);
                }
            }
            printf("\n");
        }
    }

    // Einheiten, die keiner Variablen zugeordnet werden konnten, im Original zeigen
    for (int i = 0; i < anzahlUnits; i++) {
        if (!units[i].benutzt) {
            einheitenVollstaendig = 0;
        }
    }
    if (!einheitenVollstaendig) {
        druckeFeld("Einheiten:", einheiten);
    }
}

static void zeigeDetails(const Equation *f)
{
    char kategorie[300];

    if (f->subcategory != NULL && f->subcategory[0] != '\0') {
        snprintf(kategorie, sizeof(kategorie), "%s / %s",
                 aufDeutsch(f->category), aufDeutsch(f->subcategory));
    } else {
        snprintf(kategorie, sizeof(kategorie), "%s", aufDeutsch(f->category));
    }

    printf("\n%s\n", LINIE);
    if (f->id > 0) {
        printf("  %s   (ID %d)\n", f->name, f->id);
    } else {
        printf("  %s   (neu)\n", f->name);
    }
    printf("%s\n", LINIE);
    druckeFeld("Formel:", f->formula);
    druckeFeld("LaTeX:", f->latex);
    druckeFeld("Kategorie:", kategorie);
    druckeFeld("Beschreibung:", f->description);
    zeigeVariablen(f->variables, f->units);
    druckeFeld("Bedingungen:", f->conditions);
    druckeFeld("Stichwörter:", f->tags);
    druckeFeld("Quelle:", f->source);
    printf("%s\n", LINIE);
}

// Tabelle mit ID, Name, Formel und Kategorie (hoechstens limit Zeilen).
static void zeigeTrefferliste(const Suchtreffer *treffer, int anzahl, int limit)
{
    int anzeigen = anzahl < limit ? anzahl : limit;

    printf("\n   ID  ");
    druckeSpalte("Name", 27);
    printf(" ");
    druckeSpalte("Formel", 30);
    printf(" Kategorie\n");
    printf("  %.*s\n", TEXTBREITE - 2, LINIE);

    for (int i = 0; i < anzeigen; i++) {
        const Equation *f = treffer[i].formel;
        printf("  %3d  ", f->id);
        druckeSpalte(f->name, 27);
        printf(" ");
        druckeSpalte(f->formula, 30);
        printf(" %s\n", aufDeutsch(f->category));
    }
    if (anzahl > anzeigen) {
        printf("  ... und %d weitere. Suche verfeinern, um sie zu sehen.\n", anzahl - anzeigen);
    }
}

// ===========================================================================
// Suchen und Durchblaettern
// ===========================================================================

// Zeigt eine Trefferliste an; der Benutzer kann Details ansehen oder neu suchen.
// suchtext != NULL: Suche (optional nur in kategorie).
// suchtext == NULL: alle Formeln der Kategorie bzw. Unterkategorie.
static void trefferDialog(const FormelListe *liste, const char *suchtext,
                          const char *kategorie, const char *unterkategorie)
{
    char suche[EINGABE_MAX] = "";
    char eingabe[EINGABE_MAX];
    int neuAnzeigen = 1;
    int id;
    Suchtreffer *treffer = malloc(sizeof(Suchtreffer) * (size_t)(liste->anzahl > 0 ? liste->anzahl : 1));

    if (treffer == NULL) {
        printf("Nicht genug Speicher.\n");
        return;
    }
    if (suchtext != NULL) {
        kopiereBegrenzt(suche, sizeof(suche), suchtext);
    }

    for (;;) {
        if (neuAnzeigen) {
            int anzahl;
            if (suche[0] != '\0') {
                anzahl = sucheFormeln(liste, suche, kategorie, treffer, liste->anzahl);
                printf("\n%d Treffer für \"%s\"", anzahl, suche);
                if (kategorie != NULL) {
                    printf(" in %s", aufDeutsch(kategorie));
                }
                printf(":\n");
                if (anzahl == 0) {
                    printf("  Keine Formel gefunden. Tipp: anderes Stichwort versuchen\n"
                           "  (Deutsch oder Englisch).\n");
                } else {
                    zeigeTrefferliste(treffer, anzahl, MAX_ANZEIGE);
                }
            } else {
                anzahl = filtereFormeln(liste, kategorie, unterkategorie, treffer, liste->anzahl);
                printf("\n=== %s ===   (%d Formeln)\n",
                       aufDeutsch(unterkategorie != NULL ? unterkategorie : kategorie), anzahl);
                zeigeTrefferliste(treffer, anzahl, anzahl);
            }
            neuAnzeigen = 0;
        }

        if (!leseZeile("\nID = Details | Text = neue Suche | Enter = zurück: ",
                       eingabe, sizeof(eingabe)) || eingabe[0] == '\0') {
            break;
        }

        if (alsGanzzahl(eingabe, &id)) {
            const Equation *f = findeFormel(liste, id);
            if (f == NULL) {
                printf("Es gibt keine Formel mit der ID %d.\n", id);
                continue;
            }
            zeigeDetails(f);
            warteAufEnter();
            if (eingabeBeendet()) {
                break;
            }
        } else {
            kopiereBegrenzt(suche, sizeof(suche), eingabe);
        }
        neuAnzeigen = 1;
    }
    free(treffer);
}

static void sucheDialog(const FormelListe *liste, const char *kategorie)
{
    char eingabe[EINGABE_MAX];

    if (kategorie != NULL) {
        printf("\n=== Suche in %s ===\n", aufDeutsch(kategorie));
    } else {
        printf("\n=== FORMEL SUCHEN ===\n");
    }
    printf("Mehrere Begriffe mit Leerzeichen trennen, Deutsch oder Englisch,\n"
           "z.B. \"Spannung\", \"kinetic energy\" oder \"R*I\".\n");

    if (!leseZeile("\nSuchbegriff (Enter = zurück): ", eingabe, sizeof(eingabe))
        || eingabe[0] == '\0') {
        return;
    }
    trefferDialog(liste, eingabe, kategorie, NULL);
}

static void unterkategorienDialog(const FormelListe *liste, const char *kategorie)
{
    Kategorie unter[MAX_KATEGORIEN];
    char eingabe[EINGABE_MAX];
    int wahl;

    while (!eingabeBeendet()) {
        int anzahl = sammleKategorien(liste, kategorie, unter, MAX_KATEGORIEN);

        printf("\n=== %s ===\n\n", aufDeutsch(kategorie));
        for (int i = 0; i < anzahl; i++) {
            printf("  %2d. %s (%d)\n", i + 1, aufDeutsch(unter[i].name), unter[i].anzahl);
        }
        printf("\n   A. Alle Formeln dieser Kategorie\n");
        printf("   S. In dieser Kategorie suchen\n");
        printf("   0. Zurück\n");

        if (!leseZeile("\nAuswahl: ", eingabe, sizeof(eingabe))
            || eingabe[0] == '\0' || strcmp(eingabe, "0") == 0) {
            return;
        }
        if (alsGanzzahl(eingabe, &wahl) && wahl >= 1 && wahl <= anzahl) {
            trefferDialog(liste, NULL, kategorie, unter[wahl - 1].name);
        } else if (vergleicheOhneGross(eingabe, "a") == 0) {
            trefferDialog(liste, NULL, kategorie, NULL);
        } else if (vergleicheOhneGross(eingabe, "s") == 0) {
            sucheDialog(liste, kategorie);
        } else {
            printf("Ungültige Auswahl.\n");
        }
    }
}

static void kategorienDialog(const FormelListe *liste)
{
    Kategorie kategorien[MAX_KATEGORIEN];
    char eingabe[EINGABE_MAX];
    int wahl;

    while (!eingabeBeendet()) {
        int anzahl = sammleKategorien(liste, NULL, kategorien, MAX_KATEGORIEN);

        printf("\n=== KATEGORIEN ===\n\n");
        for (int i = 0; i < anzahl; i++) {
            printf("  %2d. %s (%d Formeln)\n", i + 1,
                   aufDeutsch(kategorien[i].name), kategorien[i].anzahl);
        }
        printf("\n   0. Zurück\n");

        if (!leseZeile("\nAuswahl: ", eingabe, sizeof(eingabe))
            || eingabe[0] == '\0' || strcmp(eingabe, "0") == 0) {
            return;
        }
        if (alsGanzzahl(eingabe, &wahl) && wahl >= 1 && wahl <= anzahl) {
            unterkategorienDialog(liste, kategorien[wahl - 1].name);
        } else {
            printf("Ungültige Auswahl.\n");
        }
    }
}

// ===========================================================================
// Hinzufuegen, Bearbeiten, Loeschen
// ===========================================================================

static void neuLaden(FormelListe *liste)
{
    gibFormelnFrei(liste);
    if (ladeFormeln(liste) < 0) {
        printf("Die Formeln konnten nicht neu geladen werden.\n");
    }
}

static void setzeText(char **feld, const char *wert)
{
    char *neu = kopiereText(wert);
    if (neu == NULL) {
        printf("Nicht genug Speicher.\n");
        return;
    }
    free(*feld);
    *feld = neu;
}

// Fragt ein Textfeld ab. Rueckgabe: 1 = ok, 0 = abgebrochen.
// Neue Formel:  Enter laesst ein optionales Feld leer.
// Bearbeiten:   Enter behaelt den Wert, "-" leert ein optionales Feld.
static int frageFeld(const char *bezeichnung, int pflicht, int bearbeiten, char **feld)
{
    char eingabe[EINGABE_MAX];
    char aufforderung[256];

    for (;;) {
        if (bearbeiten) {
            printf("\n%s%s\n  aktuell: %s\n", bezeichnung, pflicht ? " *" : "",
                   (*feld != NULL && (*feld)[0] != '\0') ? *feld : "(leer)");
            snprintf(aufforderung, sizeof(aufforderung), "  neu (Enter = behalten%s): ",
                     pflicht ? "" : ", - = leeren");
        } else {
            snprintf(aufforderung, sizeof(aufforderung), "%s%s: ", bezeichnung, pflicht ? " *" : "");
        }
        if (!leseZeile(aufforderung, eingabe, sizeof(eingabe))) {
            return 0;
        }

        if (eingabe[0] == '\0') {
            if (bearbeiten || !pflicht) {
                return 1;
            }
            printf("  Dieses Feld muss ausgefüllt werden.\n");
            if (frageJaNein("  Eingabe abbrechen?")) {
                return 0;
            }
            continue;
        }
        if (bearbeiten && !pflicht && strcmp(eingabe, "-") == 0) {
            setzeText(feld, "");
        } else {
            setzeText(feld, eingabe);
        }
        return 1;
    }
}

// Kategorie bzw. Unterkategorie aus der Liste waehlen oder neu anlegen.
// oberkategorie == NULL: Kategorien, sonst Unterkategorien dieser Kategorie.
static int frageKategorie(const FormelListe *liste, const char *bezeichnung,
                          const char *oberkategorie, int bearbeiten, char **feld)
{
    Kategorie auswahl[MAX_KATEGORIEN];
    char eingabe[EINGABE_MAX];
    int anzahl = sammleKategorien(liste, oberkategorie, auswahl, MAX_KATEGORIEN);
    int wahl;

    for (;;) {
        printf("\n%s *\n", bezeichnung);
        for (int i = 0; i < anzahl; i++) {
            printf("  %2d. %s", i + 1, auswahl[i].name);
            if (strcmp(aufDeutsch(auswahl[i].name), auswahl[i].name) != 0) {
                printf(" (%s)", aufDeutsch(auswahl[i].name));
            }
            printf("\n");
        }
        if (bearbeiten) {
            printf("  aktuell: %s\n", *feld);
        }
        if (!leseZeile(bearbeiten ? "  Nummer oder neuer Name (Enter = behalten): "
                                  : "  Nummer oder neuer Name: ",
                       eingabe, sizeof(eingabe))) {
            return 0;
        }

        if (eingabe[0] == '\0') {
            if (bearbeiten) {
                return 1;
            }
            printf("  Dieses Feld muss ausgefüllt werden.\n");
            if (frageJaNein("  Eingabe abbrechen?")) {
                return 0;
            }
            continue;
        }
        if (alsGanzzahl(eingabe, &wahl)) {
            if (wahl >= 1 && wahl <= anzahl) {
                setzeText(feld, auswahl[wahl - 1].name);
                return 1;
            }
            printf("  Ungültige Nummer.\n");
            continue;
        }

        // Bestehende Kategorie auch ueber den (deutschen) Namen finden
        for (int i = 0; i < anzahl; i++) {
            if (vergleicheOhneGross(eingabe, auswahl[i].name) == 0
                || vergleicheOhneGross(eingabe, aufDeutsch(auswahl[i].name)) == 0) {
                setzeText(feld, auswahl[i].name);
                return 1;
            }
        }
        printf("  \"%s\" gibt es noch nicht.\n", eingabe);
        if (frageJaNein("  Neu anlegen?")) {
            setzeText(feld, eingabe);
            return 1;
        }
    }
}

// Fragt alle Felder einer Formel ab. Rueckgabe: 1 = ok, 0 = abgebrochen.
static int formelFormular(const FormelListe *liste, Equation *f, int bearbeiten)
{
    return frageFeld("Name", 1, bearbeiten, &f->name)
        && frageFeld("Formel (z.B. U = R*I)", 1, bearbeiten, &f->formula)
        && frageFeld("LaTeX (z.B. U = R \\cdot I)", 0, bearbeiten, &f->latex)
        && frageFeld("Beschreibung", 0, bearbeiten, &f->description)
        && frageFeld("Variablen (z.B. U: Spannung; R: Widerstand; I: Stromstärke)", 0, bearbeiten, &f->variables)
        && frageFeld("Einheiten (z.B. U: V; R: Ohm; I: A)", 0, bearbeiten, &f->units)
        && frageKategorie(liste, "Kategorie", NULL, bearbeiten, &f->category)
        && frageKategorie(liste, "Unterkategorie", f->category, bearbeiten, &f->subcategory)
        && frageFeld("Stichwörter (mit Komma getrennt)", 0, bearbeiten, &f->tags)
        && frageFeld("Bedingungen (wann gilt die Formel?)", 0, bearbeiten, &f->conditions)
        && frageFeld("Quelle (Skript, Seite)", 0, bearbeiten, &f->source);
}

// Laesst den Benutzer eine Formel per ID oder Suche waehlen. NULL = zurueck.
static const Equation *waehleFormel(const FormelListe *liste, const char *aktion)
{
    char eingabe[EINGABE_MAX];
    char aufforderung[160];
    const Equation *gewaehlt = NULL;
    int id;
    Suchtreffer *treffer = malloc(sizeof(Suchtreffer) * (size_t)(liste->anzahl > 0 ? liste->anzahl : 1));

    if (treffer == NULL) {
        printf("Nicht genug Speicher.\n");
        return NULL;
    }
    snprintf(aufforderung, sizeof(aufforderung),
             "\nID der Formel, die du %s willst, oder Suchbegriff (Enter = zurück): ", aktion);

    while (gewaehlt == NULL) {
        if (!leseZeile(aufforderung, eingabe, sizeof(eingabe)) || eingabe[0] == '\0') {
            break;
        }
        if (alsGanzzahl(eingabe, &id)) {
            gewaehlt = findeFormel(liste, id);
            if (gewaehlt == NULL) {
                printf("Es gibt keine Formel mit der ID %d.\n", id);
            }
        } else {
            int anzahl = sucheFormeln(liste, eingabe, NULL, treffer, liste->anzahl);
            if (anzahl == 0) {
                printf("Keine Formel gefunden.\n");
            } else {
                zeigeTrefferliste(treffer, anzahl, MAX_ANZEIGE);
            }
        }
    }
    free(treffer);
    return gewaehlt;
}

static void hinzufuegenDialog(FormelListe *liste)
{
    Equation leer;
    Equation neu;

    memset(&leer, 0, sizeof(leer));
    if (kopiereFormel(&neu, &leer) != 0) {
        printf("Nicht genug Speicher.\n");
        return;
    }

    printf("\n=== FORMEL HINZUFÜGEN ===\n");
    printf("Felder mit * müssen ausgefüllt werden. Englische Suchbegriffe\n"
           "können zusätzlich bei den Tags eingetragen werden.\n\n");

    if (!formelFormular(liste, &neu, 0)) {
        printf("\nAbgebrochen, es wurde nichts gespeichert.\n");
        gibFormelFrei(&neu);
        return;
    }

    printf("\nVorschau:");
    zeigeDetails(&neu);
    if (frageJaNein("Formel speichern?")) {
        if (speichereFormel(&neu) == 0) {
            printf("Gespeichert. Die neue Formel hat die ID %d.\n", neu.id);
            neuLaden(liste);
        } else {
            printf("Die Formel konnte nicht gespeichert werden.\n");
        }
    } else {
        printf("Nicht gespeichert.\n");
    }
    gibFormelFrei(&neu);
}

static void bearbeitenDialog(FormelListe *liste)
{
    Equation kopie;

    printf("\n=== FORMEL BEARBEITEN ===\n");
    const Equation *f = waehleFormel(liste, "bearbeiten");
    if (f == NULL) {
        return;
    }
    if (kopiereFormel(&kopie, f) != 0) {
        printf("Nicht genug Speicher.\n");
        return;
    }

    zeigeDetails(&kopie);
    printf("\nFür jedes Feld: Enter = Wert behalten, Text = ersetzen,\n"
           "- = leeren (nur bei Feldern ohne *).\n");

    if (!formelFormular(liste, &kopie, 1)) {
        printf("\nAbgebrochen, es wurde nichts geändert.\n");
        gibFormelFrei(&kopie);
        return;
    }

    printf("\nVorschau:");
    zeigeDetails(&kopie);
    if (frageJaNein("Änderungen speichern?")) {
        int ergebnis = aktualisiereFormel(&kopie);
        if (ergebnis == 0) {
            printf("Gespeichert.\n");
            neuLaden(liste);
        } else if (ergebnis == 1) {
            printf("Die Formel %d gibt es nicht mehr.\n", kopie.id);
        } else {
            printf("Die Änderungen konnten nicht gespeichert werden.\n");
        }
    } else {
        printf("Nicht gespeichert.\n");
    }
    gibFormelFrei(&kopie);
}

static void loeschenDialog(FormelListe *liste)
{
    char frage[200];

    printf("\n=== FORMEL LÖSCHEN ===\n");
    const Equation *f = waehleFormel(liste, "löschen");
    if (f == NULL) {
        return;
    }

    int id = f->id;
    zeigeDetails(f);
    snprintf(frage, sizeof(frage), "Formel %d endgültig löschen?", id);
    if (frageJaNein(frage)) {
        int ergebnis = loescheFormel(id);
        if (ergebnis == 0) {
            printf("Formel %d wurde gelöscht.\n", id);
            neuLaden(liste);
        } else if (ergebnis == 1) {
            printf("Die Formel %d gibt es nicht mehr.\n", id);
        } else {
            printf("Die Formel konnte nicht gelöscht werden.\n");
        }
    } else {
        printf("Nicht gelöscht.\n");
    }
}

// ===========================================================================
// Hauptmenue
// ===========================================================================

void formelsammlung(void)
{
    FormelListe liste = {NULL, 0};
    char eingabe[EINGABE_MAX];
    int weiter = 1;
    int wahl;

    konsoleVorbereiten();

    if (ladeFormeln(&liste) < 0) {
        printf("\nDie Formelsammlung konnte nicht geladen werden.\n");
        printf("Erwartete Datenbank: %s\n", datenbankPfad());
        printf("Tipp: Den Pfad mit der Umgebungsvariable FORMELSAMMLUNG_DB angeben.\n");
        warteAufEnter();
        konsoleZuruecksetzen();
        return;
    }

    while (weiter && !eingabeBeendet()) {
        printf("\n=== FORMELSAMMLUNG ===   (%d Formeln)\n\n", liste.anzahl);
        printf("  1. Formel suchen\n");
        printf("  2. Kategorien anzeigen\n");
        printf("  3. Formel hinzufügen\n");
        printf("  4. Formel bearbeiten\n");
        printf("  5. Formel löschen\n");
        printf("  0. Zurück zum Engineering Toolkit\n");

        if (!leseZeile("\nAuswahl (oder direkt einen Suchbegriff): ", eingabe, sizeof(eingabe))) {
            break;
        }
        if (eingabe[0] == '\0') {
            continue;
        }
        if (!alsGanzzahl(eingabe, &wahl)) {
            trefferDialog(&liste, eingabe, NULL, NULL);
            continue;
        }

        switch (wahl) {
            case 1: sucheDialog(&liste, NULL); break;
            case 2: kategorienDialog(&liste); break;
            case 3: hinzufuegenDialog(&liste); break;
            case 4: bearbeitenDialog(&liste); break;
            case 5: loeschenDialog(&liste); break;
            case 0: weiter = 0; break;
            default: printf("Ungültige Auswahl.\n"); break;
        }
    }

    gibFormelnFrei(&liste);
    konsoleZuruecksetzen();
}

// ==========================================================================
// 7. Konsolen-Eingabe mit Umlauten
// Beschreibung: Konsolen-Ein- und Ausgabe mit Umlauten (UTF-8).
// Unter Windows liefert fgets() Umlaute aus der Konsole nicht zuverlaessig
// als UTF-8. Deshalb wird dort direkt mit ReadConsoleW gelesen und nach
// UTF-8 umgewandelt. Kommt die Eingabe aus einer Datei oder einer Pipe
// (z.B. CLion-Konsole), wird normal mit fgets gelesen.
// ==========================================================================
// windows.h steht bewusst hier am Ende, damit seine Makros den Rest nicht stoeren.

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static UINT alteCodepage = 0;
#endif

static int eofErreicht = 0;

static void konsoleVorbereiten(void)
{
#ifdef _WIN32
    alteCodepage = GetConsoleOutputCP();
    if (alteCodepage != 0) {
        SetConsoleOutputCP(CP_UTF8);
    }
#endif
}

static void konsoleZuruecksetzen(void)
{
    fflush(stdout);
#ifdef _WIN32
    if (alteCodepage != 0) {
        SetConsoleOutputCP(alteCodepage);
        alteCodepage = 0;
    }
#endif
}

static int eingabeBeendet(void)
{
    return eofErreicht;
}

static void trimme(char *text)
{
    size_t laenge = strlen(text);
    size_t anfang = 0;

    while (laenge > 0 && isspace((unsigned char)text[laenge - 1])) {
        laenge--;
    }
    while (anfang < laenge && isspace((unsigned char)text[anfang])) {
        anfang++;
    }
    memmove(text, text + anfang, laenge - anfang);
    text[laenge - anfang] = '\0';
}

// Kopiert quelle nach ziel und kuerzt, ohne ein UTF-8-Zeichen zu zerschneiden.
static void kopiereBegrenzt(char *ziel, size_t groesse, const char *quelle)
{
    size_t laenge = strlen(quelle);
    if (laenge >= groesse) {
        laenge = groesse - 1;
        while (laenge > 0 && (((unsigned char)quelle[laenge]) & 0xC0) == 0x80) {
            laenge--;
        }
    }
    memcpy(ziel, quelle, laenge);
    ziel[laenge] = '\0';
}

static int istGueltigesUtf8(const char *text)
{
    const unsigned char *s = (const unsigned char *)text;
    while (*s != '\0') {
        int folgebytes;
        if (*s < 0x80) {
            s++;
            continue;
        } else if (*s >= 0xC2 && *s <= 0xDF) {
            folgebytes = 1;
        } else if (*s >= 0xE0 && *s <= 0xEF) {
            folgebytes = 2;
        } else if (*s >= 0xF0 && *s <= 0xF4) {
            folgebytes = 3;
        } else {
            return 0;
        }
        s++;
        for (int i = 0; i < folgebytes; i++, s++) {
            if ((*s & 0xC0) != 0x80) {
                return 0;
            }
        }
    }
    return 1;
}

// Eingaben in der alten Windows-Codepage (Latin-1 / Windows-1252) nach UTF-8.
static void latin1NachUtf8(char *text, size_t groesse)
{
    char umgewandelt[EINGABE_MAX * 2];
    size_t j = 0;

    for (size_t i = 0; text[i] != '\0' && j + 3 < sizeof(umgewandelt); i++) {
        unsigned char c = (unsigned char)text[i];
        if (c < 0x80) {
            umgewandelt[j++] = (char)c;
        } else if (c < 0xA0) {
            umgewandelt[j++] = '?';
        } else {
            umgewandelt[j++] = (char)(0xC0 | (c >> 6));
            umgewandelt[j++] = (char)(0x80 | (c & 0x3F));
        }
    }
    umgewandelt[j] = '\0';
    kopiereBegrenzt(text, groesse, umgewandelt);
}

#ifdef _WIN32
static int leseWindowsKonsole(HANDLE eingabe, char *puffer, size_t groesse)
{
    wchar_t zeile[EINGABE_MAX];
    char utf8[EINGABE_MAX * 4];
    size_t laenge = 0;
    int zeilenende = 0;
    int etwasGelesen = 0;

    while (!zeilenende) {
        wchar_t teil[256];
        DWORD gelesen = 0;
        if (!ReadConsoleW(eingabe, teil, 256, &gelesen, NULL) || gelesen == 0) {
            break;
        }
        etwasGelesen = 1;
        for (DWORD i = 0; i < gelesen; i++) {
            if (teil[i] == L'\n') {
                zeilenende = 1;
                break;
            }
            if (teil[i] != L'\r' && laenge + 1 < EINGABE_MAX) {
                zeile[laenge++] = teil[i];
            }
        }
    }
    if (!etwasGelesen) {
        return 0;
    }
    zeile[laenge] = L'\0';
    if (laenge > 0 && zeile[0] == 0x1A) {
        return 0;  // Ctrl+Z = Ende der Eingabe
    }

    if (WideCharToMultiByte(CP_UTF8, 0, zeile, -1, utf8, (int)sizeof(utf8), NULL, NULL) <= 0) {
        utf8[0] = '\0';
    }
    kopiereBegrenzt(puffer, groesse, utf8);
    return 1;
}
#endif

static int leseZeile(const char *aufforderung, char *puffer, size_t groesse)
{
    char zeile[EINGABE_MAX * 2];

    if (groesse == 0) {
        return 0;
    }
    puffer[0] = '\0';
    if (eofErreicht) {
        return 0;
    }
    if (aufforderung != NULL) {
        printf("%s", aufforderung);
    }
    fflush(stdout);

#ifdef _WIN32
    HANDLE eingabe = GetStdHandle(STD_INPUT_HANDLE);
    DWORD modus;
    if (eingabe != INVALID_HANDLE_VALUE && GetConsoleMode(eingabe, &modus)) {
        if (!leseWindowsKonsole(eingabe, puffer, groesse)) {
            eofErreicht = 1;
            printf("\n");
            return 0;
        }
        trimme(puffer);
        return 1;
    }
#endif

    if (fgets(zeile, sizeof(zeile), stdin) == NULL) {
        eofErreicht = 1;
        printf("\n");
        return 0;
    }
    if (strchr(zeile, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
            // Rest einer zu langen Zeile verwerfen
        }
    }
    zeile[strcspn(zeile, "\r\n")] = '\0';
    if (!istGueltigesUtf8(zeile)) {
        latin1NachUtf8(zeile, sizeof(zeile));
    }
    kopiereBegrenzt(puffer, groesse, zeile);
    trimme(puffer);
    return 1;
}

static int alsGanzzahl(const char *text, int *wert)
{
    char *ende;
    long zahl;

    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    errno = 0;
    zahl = strtol(text, &ende, 10);
    if (errno != 0 || ende == text) {
        return 0;
    }
    while (isspace((unsigned char)*ende)) {
        ende++;
    }
    if (*ende != '\0' || zahl < INT_MIN || zahl > INT_MAX) {
        return 0;
    }
    *wert = (int)zahl;
    return 1;
}

static int frageJaNein(const char *frage)
{
    char antwort[16];

    for (;;) {
        printf("%s (j/n): ", frage);
        if (!leseZeile(NULL, antwort, sizeof(antwort))) {
            return 0;
        }
        if (antwort[0] == 'j' || antwort[0] == 'J' || antwort[0] == 'y' || antwort[0] == 'Y') {
            return 1;
        }
        if (antwort[0] == 'n' || antwort[0] == 'N') {
            return 0;
        }
        printf("Bitte 'j' oder 'n' eingeben.\n");
    }
}

static void warteAufEnter(void)
{
    char puffer[16];
    leseZeile("\nWeiter mit Enter ...", puffer, sizeof(puffer));
}

// ==========================================================================
// 8. main() zum eigenstaendigen Testen
// Beschreibung: Startet die Formelsammlung zum eigenstaendigen Testen.
//              Im Engineering Toolkit wird stattdessen formelsammlung() aufgerufen.
// Autor: Emil
// Datum:09.12.2026
// ==========================================================================
// Wird nur mit -DFORMELSAMMLUNG_MAIN gebaut (CMake-Ziel "Formelsammlung").
// Im Engineering Toolkit ruft dessen main() formelsammlung() auf.

#ifdef FORMELSAMMLUNG_MAIN
int main(void)
{
    formelsammlung();
    return 0;
}
#endif
