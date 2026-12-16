/* noten.c
Programm: Studienplaner – Teil Noten und Zusammenfassung
Autor: Leo Gabathuler
Firma: FHGR
Version: 0.3
Datum: 14.12.2026
Änderungen:
0.1, 12.12.2026 Menü führung fürs Terminal erstellt mit kurzen Testwerten
0.2, 13.12.2026 Einfügen von den Berechnungen und Funktionen zum löschen und speichern von Noten
0.3, 14.12.2026 Abfangen von falschen Eingabewerten eingefügt, finale optische Formatierung

Aufbau von noten.csv:
id;fach_id;titel;punkte;max_punkte;note
1;1;Zwischentest;38.00;50.00;4.80
*/

#include <stdio.h>      // printf, scanf, fgets, fopen, fprintf, sscanf, fclose
#include <string.h>     // strcspn, strchr, strlen, strcpy
#include "../../include/studienplaner.h"

#define NOTEN_DATEI "noten.csv"
#define MAX_NOTEN   100

typedef struct {
    int   id;
    int   fach_id;
    char  titel[40];
    float punkte;
    float max_punkte;
    float note;
} Note;


/* ---------- Datei lesen und schreiben ---------- */

// Liest alle Noten aus noten.csv ins Array. Rückgabe: Anzahl Noten.
static int noten_laden(Note n[], int max) {
    // fopen öffnet die Datei. "r" = read (nur lesen).
    // Gibt es die Datei nicht, liefert fopen NULL -> wir starten mit 0 Noten.
    FILE *datei = fopen(NOTEN_DATEI, "r");
    if (datei == NULL) {
        return 0;
    }

    char zeile[200];
    int anzahl = 0;

    // fgets liest eine Zeile aus der Datei in "zeile".
    // Am Dateiende liefert fgets NULL -> Schleife hört auf.
    while (anzahl < max && fgets(zeile, sizeof(zeile), datei) != NULL) {
        // sscanf zerlegt den Text der Zeile in die einzelnen Werte.
        // %39[^;] heisst: bis zu 39 Zeichen lesen, aber nur bis zum nächsten ';'.
        // sscanf gibt zurück, wie viele Werte es lesen konnte.
        // Die Kopfzeile "id;fach_id;..." ergibt 0 -> sie wird so automatisch übersprungen.
        int gelesen = sscanf(zeile, "%d;%d;%39[^;];%f;%f;%f",
                             &n[anzahl].id, &n[anzahl].fach_id, n[anzahl].titel,
                             &n[anzahl].punkte, &n[anzahl].max_punkte, &n[anzahl].note);
        if (gelesen == 6) {
            anzahl++;
        }
    }

    // Datei immer wieder schliessen
    fclose(datei);
    return anzahl;
}

// Schreibt alle Noten neu in noten.csv (die alte Datei wird überschrieben).
static void noten_speichern(Note n[], int anzahl) {
    // "w" = write: Datei wird neu angelegt bzw. der alte Inhalt gelöscht.
    FILE *datei = fopen(NOTEN_DATEI, "w");
    if (datei == NULL) {
        printf("Fehler: %s konnte nicht gespeichert werden.\n", NOTEN_DATEI);
        return;
    }

    // fprintf funktioniert wie printf, schreibt aber in die Datei statt auf den Bildschirm.
    fprintf(datei, "id;fach_id;titel;punkte;max_punkte;note\n");
    for (int i = 0; i < anzahl; i++) {
        fprintf(datei, "%d;%d;%s;%.2f;%.2f;%.2f\n",
                n[i].id, n[i].fach_id, n[i].titel,
                n[i].punkte, n[i].max_punkte, n[i].note);
    }

    // Ohne fclose landen die Daten evtl. nicht in der Datei!
    fclose(datei);
}


/* ---------- Berechnung ---------- */

// Schnitt = Summe aller Noten des Fachs / Anzahl Noten des Fachs
static float schnitt_berechnen(Note n[], int anzahl, int fach_id) {
    float summe = 0;
    int anzahl_fach = 0;

    for (int i = 0; i < anzahl; i++) {
        if (n[i].fach_id == fach_id) {
            summe = summe + n[i].note;
            anzahl_fach++;
        }
    }

    if (anzahl_fach == 0) {
        return 0.0;              // keine Noten in diesem Fach
    }
    return summe / anzahl_fach;
}


/* ---------- Menüpunkte ---------- */

static void note_eintragen(void) {
    printf("\n\n------------ Note eintragen ------------\n");

    Note noten[MAX_NOTEN];
    int anzahl = noten_laden(noten, MAX_NOTEN);
    if (anzahl >= MAX_NOTEN) {
        printf("Es sind schon %d Noten gespeichert, mehr geht nicht.\n", MAX_NOTEN);
        return;
    }

    Note neu;

    // Ohne Fächer kann keine Note eingetragen werden
    Fach faecher[MAX_FAECHER];
    int anzahl_faecher = faecher_laden(faecher, MAX_FAECHER);
    if (anzahl_faecher == 0) {
        printf("Noch keine Fächer vorhanden.\n");
        printf("Zuerst im Hauptmenü unter 5) Fächer ein Fach anlegen.\n");
        return;
    }

    // Fach wählen
    faecher_anzeigen();
    printf("Fach wählen: ");
    neu.fach_id = -1;
    scanf("%d", &neu.fach_id);
    while (getchar() != '\n');          // Rest der Zeile (inkl. '\n') wegwerfen

    // Prüfen, ob es das Fach gibt (faecher wurde oben schon geladen)
    int gefunden = 0;
    for (int i = 0; i < anzahl_faecher; i++) {
        if (faecher[i].id == neu.fach_id) {
            gefunden = 1;
        }
    }
    if (gefunden == 0) {
        printf("Dieses Fach gibt es nicht.\n");
        return;
    }

    // Titel mit fgets, weil er Leerzeichen enthalten kann
    char text[100];
    printf("Titel: ");
    fgets(text, sizeof(text), stdin);
    text[strcspn(text, "\n")] = '\0';   // '\n' am Ende abschneiden

    if (strlen(text) == 0 || strlen(text) > 39 || strchr(text, ';') != NULL) {
        printf("Titel ungültig (leer, länger als 39 Zeichen oder mit ';').\n");
        return;
    }
    strcpy(neu.titel, text);

    // Zahlen einlesen. Startwert -1: wird etwas Falsches eingegeben (z. B. Buchstaben),
    // bleibt -1 stehen und die Prüfung unten merkt es.
    neu.punkte = -1;
    neu.max_punkte = -1;
    neu.note = -1;

    printf("Erreichte Punkte: ");
    scanf("%f", &neu.punkte);
    while (getchar() != '\n');

    printf("Max. Punkte: ");
    scanf("%f", &neu.max_punkte);
    while (getchar() != '\n');

    printf("Note (1.0 - 6.0): ");
    scanf("%f", &neu.note);
    while (getchar() != '\n');

    // Einfache Prüfungen
    if (neu.max_punkte <= 0 || neu.punkte < 0 || neu.punkte > neu.max_punkte) {
        printf("Punkte ungültig. Note wurde nicht gespeichert.\n");
        return;
    }
    if (neu.note < 1.0 || neu.note > 6.0) {
        printf("Note muss zwischen 1.0 und 6.0 liegen. Note wurde nicht gespeichert.\n");
        return;
    }

    // Neue id = grösste bisherige id + 1 (wird nur intern und beim Löschen gebraucht)
    int max_id = 0;
    for (int i = 0; i < anzahl; i++) {
        if (noten[i].id > max_id) {
            max_id = noten[i].id;
        }
    }
    neu.id = max_id + 1;

    // Ans Array anhängen und alles speichern
    noten[anzahl] = neu;
    anzahl++;
    noten_speichern(noten, anzahl);

    printf("Note gespeichert.\n");
}

static void noten_anzeigen(void) {
    printf("\n\n------------ Noten anzeigen ------------\n");

    Fach faecher[MAX_FAECHER];
    int anzahl_faecher = faecher_laden(faecher, MAX_FAECHER);

    Note noten[MAX_NOTEN];
    int anzahl = noten_laden(noten, MAX_NOTEN);

    // Für jedes Fach alle seine Noten ausgeben
    for (int f = 0; f < anzahl_faecher; f++) {
        printf("\n%s\n", faecher[f].name);

        int hat_noten = 0;
        for (int i = 0; i < anzahl; i++) {
            if (noten[i].fach_id == faecher[f].id) {
                float prozent = noten[i].punkte / noten[i].max_punkte * 100;
                printf("  %-25s %5.1f / %5.1f  (%5.1f %%)  Note %.2f\n",
                       noten[i].titel, noten[i].punkte, noten[i].max_punkte,
                       prozent, noten[i].note);
                hat_noten = 1;
            }
        }

        if (hat_noten == 1) {
            printf("  Schnitt: %.2f\n", schnitt_berechnen(noten, anzahl, faecher[f].id));
        } else {
            printf("  (keine Noten)\n");
        }
    }
}

static void note_loeschen(void) {
    printf("\n\n------------ Note löschen ------------\n");

    Note noten[MAX_NOTEN];
    int anzahl = noten_laden(noten, MAX_NOTEN);
    if (anzahl == 0) {
        printf("Keine Noten vorhanden.\n");
        return;
    }

    // Alle Noten mit ihrer Nummer (= id) auflisten
    for (int i = 0; i < anzahl; i++) {
        printf("  Nr. %-3d %-25s Note %.2f\n", noten[i].id, noten[i].titel, noten[i].note);
    }

    int id = -1;
    printf("Welche Nr. löschen? ");
    scanf("%d", &id);
    while (getchar() != '\n');

    // Position der Note im Array suchen
    int pos = -1;
    for (int i = 0; i < anzahl; i++) {
        if (noten[i].id == id) {
            pos = i;
        }
    }
    if (pos == -1) {
        printf("Keine Note mit dieser Nr.\n");
        return;
    }

    char antwort = 'n';
    printf("\"%s\" wirklich löschen? (j/n): ", noten[pos].titel);
    scanf(" %c", &antwort);
    while (getchar() != '\n');
    if (antwort != 'j') {
        printf("Nicht gelöscht.\n");
        return;
    }

    // Alle Noten danach um eins nach vorne schieben
    for (int i = pos; i < anzahl - 1; i++) {
        noten[i] = noten[i + 1];
    }
    anzahl--;
    noten_speichern(noten, anzahl);

    printf("Note gelöscht.\n");
}


/* ---------- Öffentliche Funktionen (studienplaner.h) ---------- */

void noten_menue(void) {
    int wahl;
    do {
        printf("\n\n========================================\n");
        printf("                 NOTEN\n");
        printf("========================================\n");
        printf("1) Note eintragen\n2) Noten anzeigen\n3) Note löschen\n0) Zurück\nWahl: ");
        wahl = -1;
        scanf("%d", &wahl);
        while (getchar() != '\n');

        switch (wahl) {
            case 1: note_eintragen(); break;
            case 2: noten_anzeigen(); break;
            case 3: note_loeschen();  break;
            case 0: break;
            default: printf("Ungültige Wahl.\n");
        }
    } while (wahl != 0);
}

float noten_schnitt_fuer_fach(int fach_id) {
    Note noten[MAX_NOTEN];
    int anzahl = noten_laden(noten, MAX_NOTEN);
    return schnitt_berechnen(noten, anzahl, fach_id);
}

void noten_zusammenfassung(void) {
    printf("\n\n========================================\n");
    printf("            ZUSAMMENFASSUNG\n");
    printf("========================================\n");

    Fach faecher[MAX_FAECHER];
    int anzahl_faecher = faecher_laden(faecher, MAX_FAECHER);

    printf("%-25s %-9s %-13s %s\n", "Fach", "Schnitt", "Lernzeit", "Prüfung in");

    for (int i = 0; i < anzahl_faecher; i++) {
        int id = faecher[i].id;
        float schnitt = noten_schnitt_fuer_fach(id);        // eigene Daten
        int minuten   = lernzeit_minuten_fuer_fach(id);     // von Person 2
        //int tage      = termine_tage_bis_pruefung(id);      // von Person 1

        printf("%-25s ", faecher[i].name);

        if (schnitt > 0) {
            printf("%-9.2f ", schnitt);
        } else {
            printf("%-9s ", "-");
        }

        printf("%2d h %02d min   ", minuten / 60, minuten % 60);

        //if (tage >= 0) {
            //printf("%d Tagen\n", tage);
        //} else {
          //  printf("-\n");
        //}
    }
}
