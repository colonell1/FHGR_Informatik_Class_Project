/* faecher.c
Programm: Studienplaner – gemeinsame Fächerverwaltung
Autor: Leo Gabathuler
Firma: FHGR
Version: 0.2
Datum: 12.12.2026
Änderungen:
0.1, 11.12.2026 Erste Version
0.2, 12.12.2026 Mit Claude zusammen das lesen erstellen und speichern in .csv Dateien erstellt

Aufbau von faecher.csv:
id;name
1;Grundlagen Informatik

Fächer löschen gibt es bewusst nicht, weil die anderen CSV-Dateien auf die fach_id verweisen.
*/

#include <stdio.h>      // printf, scanf, fgets, fopen, fprintf, sscanf, fclose
#include <string.h>     // strcspn, strchr, strlen, strcpy
#include "../../include/studienplaner.h"

#define FAECHER_DATEI "faecher.csv"


// Schreibt alle Fächer neu in faecher.csv (alter Inhalt wird überschrieben)
static void faecher_speichern(Fach faecher[], int anzahl) {
    // "w" = write: Datei neu anlegen bzw. alten Inhalt löschen
    FILE *datei = fopen(FAECHER_DATEI, "w");
    if (datei == NULL) {
        printf("Fehler: %s konnte nicht gespeichert werden.\n", FAECHER_DATEI);
        return;
    }

    // fprintf = printf in eine Datei
    fprintf(datei, "id;name\n");
    for (int i = 0; i < anzahl; i++) {
        fprintf(datei, "%d;%s\n", faecher[i].id, faecher[i].name);
    }
    fclose(datei);
}


int faecher_laden(Fach faecher[], int max) {
    // "r" = read. Fehlt die Datei, liefert fopen NULL -> 0 Fächer
    FILE *datei = fopen(FAECHER_DATEI, "r");
    if (datei == NULL) {
        // Erster Programmstart: leere Datei (nur Kopfzeile) anlegen,
        // die Fächer werden später über Menüpunkt 5 eingetragen
        faecher_speichern(faecher, 0);
        return 0;
    }

    char zeile[100];
    int anzahl = 0;

    // fgets liest Zeile für Zeile, am Dateiende kommt NULL
    while (anzahl < max && fgets(zeile, sizeof(zeile), datei) != NULL) {
        // %39[^\n] = bis zu 39 Zeichen bis zum Zeilenende.
        // Die Kopfzeile "id;name" ergibt nicht 2 Werte -> wird übersprungen.
        if (sscanf(zeile, "%d;%39[^\n]", &faecher[anzahl].id, faecher[anzahl].name) == 2) {
            anzahl++;
        }
    }

    fclose(datei);
    return anzahl;
}

void faecher_anzeigen(void) {
    Fach faecher[MAX_FAECHER];
    int anzahl = faecher_laden(faecher, MAX_FAECHER);

    if (anzahl == 0) {
        printf("Keine Fächer vorhanden.\n");
    }
    for (int i = 0; i < anzahl; i++) {
        printf("%d) %s\n", faecher[i].id, faecher[i].name);
    }
}

int faecher_hinzufuegen(const char *name) {
    // Name prüfen: nicht leer, max. 39 Zeichen, kein ';'
    if (strlen(name) == 0 || strlen(name) > 39 || strchr(name, ';') != NULL) {
        return -1;
    }

    Fach faecher[MAX_FAECHER];
    int anzahl = faecher_laden(faecher, MAX_FAECHER);
    if (anzahl >= MAX_FAECHER) {
        return -1;
    }

    // Neue id = grösste bisherige id + 1 (nicht anzahl + 1!)
    int max_id = 0;
    for (int i = 0; i < anzahl; i++) {
        if (faecher[i].id > max_id) {
            max_id = faecher[i].id;
        }
    }

    faecher[anzahl].id = max_id + 1;
    strcpy(faecher[anzahl].name, name);
    anzahl++;

    faecher_speichern(faecher, anzahl);
    return max_id + 1;
}

void faecher_menue(void) {
    int wahl;
    do {
        printf("\n\n========================================\n");
        printf("                FÄCHER\n");
        printf("========================================\n");
        printf("1) Fächer anzeigen\n2) Fach hinzufügen\n0) Zurück\nWahl: ");
        wahl = -1;
        scanf("%d", &wahl);
        while (getchar() != '\n');          // Rest der Zeile wegwerfen

        if (wahl == 1) {
            printf("\n\n------------ Fächer anzeigen ------------\n");
            faecher_anzeigen();
        } else if (wahl == 2) {
            printf("\n\n------------ Fach hinzufügen ------------\n");
            char name[100];
            printf("Name des neuen Fachs: ");
            fgets(name, sizeof(name), stdin);
            name[strcspn(name, "\n")] = '\0';

            int id = faecher_hinzufuegen(name);
            if (id == -1) {
                printf("Fehler: Name leer, zu lang (max. 39), mit ';' oder schon %d Fächer.\n",
                       MAX_FAECHER);
            } else {
                printf("Fach \"%s\" hinzugefügt.\n", name);
            }
        } else if (wahl != 0) {
            printf("Ungültige Wahl.\n");
        }
    } while (wahl != 0);
}
