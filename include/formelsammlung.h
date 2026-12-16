// Name: formelsammlung.h
// Beschreibung: Formelsammlung fuer das Engineering Toolkit.
//               Fuer die Einbindung genuegt formelsammlung(). Die weiteren
//               Typen und Funktionen werden von den Tests benutzt und
//               koennen fuer Erweiterungen verwendet werden.
// Team: Emil (Oberflaeche), Kevin (Datenbank), Dimi / Yanic (Suche)

#ifndef FORMELSAMMLUNG_H
#define FORMELSAMMLUNG_H

#include <stddef.h>

// Zeigt das Hauptmenue der Formelsammlung an und kehrt zurueck,
// sobald der Benutzer "0. Zurueck zum Engineering Toolkit" waehlt.
void formelsammlung(void);

// ==========================================================================
// Datenstruktur einer Formel
// ==========================================================================

typedef struct {
    int id;
    char *name;
    char *formula;
    char *latex;
    char *description;
    char *variables;
    char *units;
    char *category;
    char *subcategory;
    char *tags;
    char *conditions;
    char *source;
    char *search_en;   // englischer Originaltext, nur fuer die Suche
} Equation;

// ==========================================================================
// Datenbank (equations.sqlite)
// ==========================================================================

// Alle Formeln der Datenbank im Speicher, sortiert nach ID.
typedef struct {
    Equation *formeln;
    int anzahl;
} FormelListe;

// Pfad zur Datenbank. Reihenfolge der Suche:
//   1. Pfad aus setzeDatenbankPfad()
//   2. Umgebungsvariable FORMELSAMMLUNG_DB
//   3. equations.sqlite im Projektordner (von CMake eingetragen)
//   4. equations.sqlite im aktuellen Arbeitsordner
void setzeDatenbankPfad(const char *pfad);
const char *datenbankPfad(void);

// Laedt alle Formeln. Gibt die Anzahl zurueck oder -1 bei einem Fehler.
// Die Liste muss danach mit gibFormelnFrei() freigegeben werden.
int ladeFormeln(FormelListe *liste);
void gibFormelnFrei(FormelListe *liste);

// Sucht eine Formel ueber ihre ID. NULL, wenn es sie nicht gibt.
const Equation *findeFormel(const FormelListe *liste, int id);

// Fuegt eine neue Formel ein und traegt die neue ID in formel->id ein.
// Rueckgabe: 0 = gespeichert, -1 = Fehler.
int speichereFormel(Equation *formel);

// Ueberschreibt die Formel mit formel->id.
// Rueckgabe: 0 = gespeichert, 1 = ID nicht gefunden, -1 = Fehler.
int aktualisiereFormel(const Equation *formel);

// Loescht die Formel mit der ID.
// Rueckgabe: 0 = geloescht, 1 = ID nicht gefunden, -1 = Fehler.
int loescheFormel(int id);

// Hilfsfunktionen fuer einzelne Formeln (z.B. beim Bearbeiten).
char *kopiereText(const char *text);                       // NULL wird zu ""
int kopiereFormel(Equation *ziel, const Equation *quelle);  // 0 = ok, -1 = kein Speicher
void gibFormelFrei(Equation *formel);

// Liest einen einzelnen Wert (Spalte column der Formel rowID).
// Rueckgabe: neuer String (mit free() freigeben) oder NULL.
char *ReadCellValue(int rowID, const char *column);

// ==========================================================================
// Suche
// ==========================================================================

// Ein Suchergebnis. Zeigt auf eine Formel in der FormelListe.
typedef struct {
    const Equation *formel;
    int punkte;     // Relevanz: je hoeher, desto besser
    int begriffe;   // wie viele der Suchbegriffe gefunden wurden
} Suchtreffer;

// Eine Kategorie bzw. Unterkategorie mit Anzahl Formeln.
typedef struct {
    char name[128];
    int anzahl;
} Kategorie;

// Sucht Formeln zu einem oder mehreren Begriffen (durch Leerzeichen,
// Komma oder Semikolon getrennt). Gross-/Kleinschreibung und Umlaut-
// Schreibweisen (ae/ä) spielen keine Rolle, deutsche Begriffe werden
// zusaetzlich auf Englisch gesucht.
//
// kategorie: nur in dieser Kategorie suchen (NULL oder "" = alle).
// Die Treffer werden sortiert: zuerst Formeln, die die meisten Begriffe
// enthalten, dann nach Punkten, dann nach ID.
//
// Rueckgabe: Anzahl aller Treffer. In treffer werden hoechstens
// maxTreffer davon (die besten) gespeichert.
int sucheFormeln(const FormelListe *liste, const char *suchtext, const char *kategorie,
                 Suchtreffer *treffer, int maxTreffer);

// Alle Formeln einer Kategorie (und optional Unterkategorie), nach ID sortiert.
int filtereFormeln(const FormelListe *liste, const char *kategorie, const char *unterkategorie,
                   Suchtreffer *treffer, int maxTreffer);

// Sammelt die Kategorien (kategorie == NULL) oder die Unterkategorien einer
// Kategorie, alphabetisch nach deutschem Namen sortiert.
// Rueckgabe: Anzahl gefundener (Unter-)Kategorien, hoechstens max.
int sammleKategorien(const FormelListe *liste, const char *kategorie,
                     Kategorie *kategorien, int max);

// Wandelt Text fuer den Vergleich um: Kleinbuchstaben, ä -> ae, ö -> oe,
// ü -> ue, ß -> ss, é/è -> e usw.
void normalisiereText(const char *eingabe, char *ausgabe, size_t groesse);

#endif
