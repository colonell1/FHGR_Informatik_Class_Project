/* termine.c
Sub-Function "Termine" of the Function "Studienplaner"
Author: 	Erni Simon
Firm: 		FHGR
Version: 	0.1
Date:		13.12.2026

Changes:
V0.1	12.13.2026	first version

*/

// Libraries
#include "../../include/studienplaner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*#define TERMINE_TEST*/
#define DATEI "termine.csv"

#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_RESET   "\x1b[0m"


// Defining Struct
typedef struct {
    int id;
    int fach_id;
    char typ[10];
    char titel[40];
    char datum[11]; // "2027-01-20"
    char uhrzeit[6]; // "09:00"
} Termin;


//Linked-List: Definition Knoten
typedef struct Knoten {
    Termin daten;
    struct Knoten *next;
} Knoten;

typedef struct Knoten Knoten_t;
typedef Knoten *KnotenPtr_t;
static KnotenPtr_t kopf = NULL; //Anfang der Liste

/* ------------------ Eingabe-Hilfsfunktionen ------------------ */

// Liest eine ganze Zeile in buf (ohne '\n').
// Rückgabe: 1 = ok, 0 = Fehler/EOF oder Eingabe länger als der Puffer.
static int zeile_lesen(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) {
        return 0;
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        return 1;
    }
    if (feof(stdin)) {
        return 1;               // letzte Zeile ohne '\n'
    }
    int ch;                     // Zeile war zu lang: Rest verwerfen
    do {
        ch = getchar();
    } while (ch != EOF && ch != '\n');
    return 0;
}

// Liest eine ganze Zahl.
static int zahl_lesen(const char *prompt, int *wert) {
    char buf[32];
    if (!zeile_lesen(prompt, buf, sizeof buf)) {
        return 0;
    }
    return sscanf(buf, "%d", wert) == 1;
}

// Format JJJJ-MM-DD und sinnvolle Bereiche
static int datum_gueltig(const char *s) {
    int j, m, t;
    char rest;
    if (strlen(s) != 10) return 0;
    if (sscanf(s, "%4d-%2d-%2d%c", &j, &m, &t, &rest) != 3) return 0;
    return j >= 2000 && m >= 1 && m <= 12 && t >= 1 && t <= 31;
}

// Format hh:mm
static int uhrzeit_gueltig(const char *s) {
    int h, min;
    char rest;
    if (strlen(s) != 5) return 0;
    if (sscanf(s, "%2d:%2d%c", &h, &min, &rest) != 2) return 0;
    return h >= 0 && h <= 23 && min >= 0 && min <= 59;
}

/* ------------------ Linked-List ------------------ */

// Vergleich: zuerst Datum, bei Gleichstand Uhrzeit
// (JJJJ-MM-DD und hh:mm sortieren als Text gleich wie chronologisch)
static int termin_vergleich(const Termin *a, const Termin *b) {
        int c = strcmp(a->datum, b->datum);
        if (c != 0) return c;
        return strcmp(a->uhrzeit, b->uhrzeit);
}

//Linked-List: Neuen Knoten einfügen
static void einfuegenKnoten (KnotenPtr_t neu) {
    if (kopf == NULL || termin_vergleich(&neu->daten, &kopf->daten) < 0) {
        neu->next = kopf;
        kopf = neu;
        return;
    }
    KnotenPtr_t k = kopf;
    while (k->next != NULL &&
           termin_vergleich(&k->next->daten, &neu->daten) <= 0) {
        k = k->next;
           }
    neu->next = k->next;
    k->next = neu;
}

//Linked-List: Knoten löschen
static int loescheKnoten (int deleteID) {
    KnotenPtr_t vor, weg;

    if ( kopf == NULL) {
        return 0;
    }

    if (kopf->daten.id == deleteID) {
        weg = kopf;
        kopf = kopf->next;
        free(weg);
        return 1;
    }
    vor = kopf;
    while (vor->next != NULL && vor->next->daten.id != deleteID) {
        vor = vor->next;
    }
    if (vor->next == NULL) {
        return 0;
    }
    weg = vor->next;
    vor->next = weg->next;
    free(weg);
    return 1;
}

// Alle Knoten freigeben
static void listeFreigeben() {
    while (kopf != NULL) {
        KnotenPtr_t weg = kopf;
        kopf = kopf->next;
        free(weg);
    }
}

// Höchste ID + 1 (so entstehen auch nach dem Löschen keine doppelten IDs)
static int naechsteID() {
    int max = 0;
    for (KnotenPtr_t k = kopf; k != NULL; k = k->next) {
        if (k->daten.id > max) max = k->daten.id;
    }
    return max + 1;
}


/* --------------------- Datei ---------------------------- */

//Termine speichern: ganze Datei mit "w" neu schreiben
static void termine_speichern() {
    FILE *fp = fopen(DATEI, "w");   //"w": ganze Datei neu schreiben
    if (fp == NULL) {
        fprintf(stderr, "Can't write file %s\n", DATEI);
        return;
    }
    fprintf(fp, "id;fach_id;typ;titel;datum;uhrzeit\n");
    for (KnotenPtr_t k = kopf; k != NULL; k = k->next) {
        fprintf(fp, "%d;%d;%s;%s;%s;%s\n",
                k->daten.id, k->daten.fach_id, k->daten.typ,
                k->daten.titel, k->daten.datum, k->daten.uhrzeit);
    }
    fclose(fp);
}

//Termine laden. Ungültige Zeilen werden übersprungen
static void termine_laden() {
    FILE *fp = fopen(DATEI, "r");
    if (fp == NULL) {
        return;                 // erster Start: Datei gibt es noch nicht
    }
    char zeile[256];
    while (fgets(zeile, sizeof zeile, fp) != NULL) {
        Termin t;
        if (sscanf(zeile, "%d;%d;%9[^;];%39[^;];%10[^;];%5s",
                   &t.id, &t.fach_id, t.typ, t.titel,
                   t.datum, t.uhrzeit) != 6) {
            continue;
                   }
        KnotenPtr_t neu = malloc(sizeof(Knoten_t));
        if (neu == NULL) {
            fprintf(stderr, "Speicherfehler beim Laden\n");
            break;
        }
        neu->daten = t;         // Structs lassen sich direkt zuweisen
        einfuegenKnoten(neu);
    }
    fclose(fp);
}


/* ------------------------ Countdown-Berechnung --------------------*/

// Differenz in Sekunden bestimmen
static double sekunden_bis(const char *datum, const char *uhrzeit) {
    int jahr, monat, tag, std, min;

    // String to Int
    if (sscanf(datum, "%d-%d-%d", &jahr, &monat, &tag) != 3 || sscanf(uhrzeit, "%d:%d", &std, &min) != 2) {
        return 0;
    }

    //Ausgelesenes Datum und Zeit in struct speichern
    struct tm ziel = {0};
    ziel.tm_year  = jahr - 1900;    // tm_year zählt ab 1900
    ziel.tm_mon   = monat - 1;      // tm_mon geht von 0 bis 11
    ziel.tm_mday  = tag;
    ziel.tm_hour  = std;
    ziel.tm_min   = min;
    ziel.tm_isdst = -1;             // Sommerzeit automatisch bestimmen


    //Auslesen heutiges Datum
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    struct tm today = {0};
    today.tm_year = t->tm_year;
    today.tm_mon = t->tm_mon;  // January
    today.tm_mday = t->tm_mday;
    today.tm_hour = t->tm_hour;
    today.tm_min = t->tm_min;

    //Differenz Berechnen

    double seconds = difftime(mktime(&ziel), mktime(&today));
    return seconds;
}


/* ---------------------- Daten-Verarbeitung ------------------------*/

//Neuer Termin einlesen. Rückgabe 1 = hinzugefügt, 0 = abgebrochen
static int neuerTermin() {
    Termin t;
    char buf[64];
    int auswahl;

    // Zuweisung ID
    t.id = naechsteID();

    // Ohne Fächer kann kein Termin erfasst werden
    Fach faecher[MAX_FAECHER];
    int anzahlFaecher = faecher_laden(faecher, MAX_FAECHER);
    if (anzahlFaecher == 0) {
        printf("Noch keine Fächer vorhanden.\n");
        printf("Zuerst im Hauptmenü unter 5) Fächer ein Fach anlegen.\n");
        return 0;
    }

    //Fach
    faecher_anzeigen(); //Funktion von faecher.c
    if (!zahl_lesen("Fach-Nummer eingeben: ", &t.fach_id)) {
        fprintf(stderr, "Ungültiges Fach\n");
        return 0;
    }

    // Prüfen, ob die eingegebene id in faecher.csv vorkommt (beliebig viele Fächer möglich)
    int gefunden = 0;
    for (int i = 0; i < anzahlFaecher; i++) {
        if (faecher[i].id == t.fach_id) {
            gefunden = 1;
            break;
        }
    }
    if (!gefunden) {
        fprintf(stderr, "Ungültiges Fach\n");
        return 0;
    }

    // Typ
    printf("\n-1- PRÜFUNG\n");
    printf("-2- ABGABE\n");
    if (!zahl_lesen("Termin-Typ auswählen (1 oder 2): ", &auswahl)
        || (auswahl != 1 && auswahl != 2)) {
        fprintf(stderr, "Ungültiger Typ\n");
        return 0;
        }
    strcpy(t.typ, auswahl == 1 ? "PRÜFUNG" : "ABGABE");

    // Titel
    if (!zeile_lesen("Termin-Bezeichnung (max. 39 Zeichen, kein ';'): ",buf, sizeof buf) || buf[0] == '\0' || strlen(buf) > 39 || strchr(buf, ';') != NULL) {
        fprintf(stderr, "Ungültige Bezeichnung\n");
        return 0;
        }
    strcpy(t.titel, buf);

    // Datum
    if (!zeile_lesen("Datum eingeben (JJJJ-MM-DD): ", buf, sizeof buf)
        || !datum_gueltig(buf)) {
        fprintf(stderr, "Ungültiges Datum\n");
        return 0;
        }
    strcpy(t.datum, buf);

    // Uhrzeit
    if (!zeile_lesen("Uhrzeit eingeben (hh:mm): ", buf, sizeof buf)
        || !uhrzeit_gueltig(buf)) {
        fprintf(stderr, "Ungültige Uhrzeit\n");
        return 0;
        }
    strcpy(t.uhrzeit, buf);

    // Knoten anlegen und einfügen
    KnotenPtr_t neu = malloc(sizeof(Knoten_t));
    if (neu == NULL) {
        fprintf(stderr, "Kein Speicher vorhanden!\n");
        return 0;
    }
    neu->daten = t;
    einfuegenKnoten(neu);
    return 1;
}



//Termin ausgeben
static void terminAusgeben (const Knoten *k) {

    double diffSekD = sekunden_bis(k->daten.datum, k->daten.uhrzeit);
    long diffSek = (long)diffSekD;
    int diffStd = (diffSek % (60 * 60 * 24)) / (60 * 60);
    int diffTag = (diffSek / (60 * 60 * 24));

    if (kopf == NULL) {
        printf("(keine Termine vorhanden)\n");
    }
        
    // Fächer aus faecher.csv laden
    Fach faecher[MAX_FAECHER];
    int anzahlFaecher = faecher_laden(faecher, MAX_FAECHER);

    // Fallback, falls die fach_id nicht in faecher.csv steht
    char fachName[40] = "Unbekannt";

    // fach_id des Termins mit den ids aus faecher.csv vergleichen
    for (int i = 0; i < anzahlFaecher; i++) {
        if (faecher[i].id == k->daten.fach_id) {
            strcpy(fachName, faecher[i].name);
            break;
        }
    }

        printf("%3d;  %-9s;  %s, %s; %s:  %s",k->daten.id, k->daten.typ, k->daten.datum,k->daten.uhrzeit, fachName, k->daten.titel);

        if (diffSek < 0) {
            printf(ANSI_COLOR_BLUE "\t VORBEI" ANSI_COLOR_RESET "\n");
        }
        else {
            if (diffTag > 30) {
                printf(ANSI_COLOR_GREEN "\t Noch %d Tage und %d Stunden\n" ANSI_COLOR_RESET, diffTag, diffStd);
            }
            else if ((diffTag <= 30) && (diffTag > 10)) {
                printf(ANSI_COLOR_YELLOW "\t Noch %d Tage und %d Stunden\n" ANSI_COLOR_RESET, diffTag, diffStd);
            }
            else if (diffTag <= 10) {
                printf(ANSI_COLOR_RED "\t Noch %d Tage und %d Stunden\n" ANSI_COLOR_RESET, diffTag, diffStd);
            }

        }
}

//Termine auflisten
static void termineAuflisten() {

    printf("\nAnstehende Termine\n");
    if (kopf == NULL) {
        printf("(keine Termine vorhanden)\n");
    }
    for (KnotenPtr_t k = kopf; k != NULL; k = k->next) {
        terminAusgeben(k);
    }
    printf("\n");
}


/* ------------------------ Globale Anwendungen ------------------------- */


void termine_menue() {
    int wahl = 0;

    termine_laden();            // einmal vor der Schleife

    do {
        printf("\n\n========================================\n");
        printf("            TERMINE\n");
        printf("========================================\n");
        printf("\n1) Termine anzeigen\n");
        printf("2) Termin hinzufügen\n");
        printf("3) Termin entfernen\n");
        printf("4) Unterprogramm Termine beenden\n");
        char eingabe[32];
        if (!zeile_lesen("Auswahl: ", eingabe, sizeof eingabe)) {
            if (feof(stdin)) {
                wahl = 4;               // bei EOF sauber beenden
                continue;
            }
            wahl = 0;                   // Eingabe zu lang -> ungültig
        }
        else if (eingabe[0] == '\0') {
            wahl = 0;                   // leere Zeile (nur Enter): ohne Meldung neu anzeigen
            continue;
        }
        else if (sscanf(eingabe, "%d", &wahl) != 1) {
            wahl = 0;                   // keine Zahl -> ungültig
        }

        switch (wahl) {
            case 1:
                termineAuflisten();
                break;
            case 2:
                printf("\n");
                if (neuerTermin()) {
                    termine_speichern();
                }
                break;
            case 3: {
                int deleteID;
                if (kopf == NULL) {
                    printf("Liste ist leer\n");
                } else if (!zahl_lesen("Zu löschende Termin-ID: ", &deleteID)) {
                    fprintf(stderr, "Fehler bei der Auswahl\n");
                } else if (loescheKnoten(deleteID)) {
                    termine_speichern();
                    printf("Termin %d gelöscht\n", deleteID);
                } else {
                    printf("Keine Termin-ID %d gefunden\n", deleteID);
                }
                break;
            }
            case 4:
                break;
            default:
                printf("Ungültige Auswahl\n");
        }
    } while (wahl != 4);

    listeFreigeben();
}






