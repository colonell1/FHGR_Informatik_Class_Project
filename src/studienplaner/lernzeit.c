
/* lernzeit.c
 *Desc: Allows user to add subjects and measure study time for it.
 *Note: Code was written with german text for simpler usage by FHGR-Students.
 *Author: Ignacio Staubli
 *Company: FHGR
 *Version 0.4
 *Changelog:
 *V.0.1 - 09.12.2026 - File creation, definition of Main Functions
 *V.0.2 - 12.12.2026 - Construction of functions: "lernzeit_laden", "lernzeit_nachtragen", "lernzeit_messen".
 *V.0.3 - 14.12.2026 - Construction of functions: "lernzeit_menue", "lernzeit_uebersicht".
 *V.0.4 - 16.12.2026 - Additional code to display faecher for "lernzeit_messen" and "lernzeit_nachtragen".
 */

//Include relevant libraries
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
//Relevant header files
#include "../../include/studienplaner.h"

//Local limit of file
#define MAX_LERNZEIT 100


//Struct definition of singular Learning unit
typedef struct {
    int fach_id;
    char thema[32];
    char datum[11];
    int minuten;
} Lerneinheit;


static int lernzeit_laden(Lerneinheit eintraege[], int max);
static void eintrag_anlegen(Lerneinheit eintrag);
static void lernzeit_nachtragen(void);
static void lernzeit_messen(void);
static void lernzeit_uebersicht(void);
static const char *fach_name(const Fach faecher[], int anzahl, int fach_id);
static int faecher_vorhanden(void);


//Prüft, ob Fächer existieren. Wenn nicht: Hinweis ausgeben und 0 zurückgeben
static int faecher_vorhanden(void)
{
    Fach faecher[MAX_FAECHER];
    if (faecher_laden(faecher, MAX_FAECHER) == 0) {
        printf("Noch keine Fächer vorhanden.\n");
        printf("Zuerst im Hauptmenü unter 5) Fächer ein Fach anlegen.\n");
        return 0;
    }
    return 1;
}


//Sucht den Fachnamen zur fach_id, "Unbekanntes Fach" wenn nicht gefunden
static const char *fach_name(const Fach faecher[], int anzahl, int fach_id)
{
    for (int i = 0; i < anzahl; i++) {
        if (faecher[i].id == fach_id) {
            return faecher[i].name;
        }
    }
    return "Unbekanntes Fach";
}

//Laedt "lernzeit.csv"
static int lernzeit_laden(Lerneinheit eintraege[], int max)
{
    FILE *datei;
    char zeile[128];
    int anzahl = 0;

    datei = fopen("lernzeit.csv", "r");

    if (datei == NULL) {
        return 0;
    }

    // Kopfzeile überspringen
    if (fgets(zeile, sizeof(zeile), datei) == NULL) {
        fclose(datei);
        return 0;
    }

    // Alle Einträge einlesen
    while (anzahl < max &&
           fgets(zeile, sizeof(zeile), datei) != NULL) {

        if (sscanf(zeile, "%d;%31[^;];%10[^;];%d",
                   &eintraege[anzahl].fach_id,
                   eintraege[anzahl].thema,
                   eintraege[anzahl].datum,
                   &eintraege[anzahl].minuten) == 4) {

            anzahl++;
                   }
           }

    fclose(datei);

    return anzahl;
}


//Funktion für neuen Eintrag.
static void eintrag_anlegen(Lerneinheit eintrag)
{
    FILE *datei;

    // Datei öffnen oder erstellen
    datei = fopen("lernzeit.csv", "a+");

    if (datei == NULL) {
        printf("Fehler beim Oeffnen der Datei!\n");
        return;
    }

    // Prüfen, ob die Datei leer ist
    fseek(datei, 0, SEEK_END);

    if (ftell(datei) == 0) {
        fprintf(datei, "fach_id;thema;datum;minuten\n");
    }

    // Neuen Eintrag speichern
    fprintf(datei, "%d;%s;%s;%d\n",
            eintrag.fach_id,
            eintrag.thema,
            eintrag.datum,
            eintrag.minuten);

    // Datei schliessen
    fclose(datei);
}


//Funktion für Lernzeit_Korrektur
static void lernzeit_nachtragen(void)
{
    Lerneinheit neu;

    printf("\n--- Lernzeit nachtragen ---\n");

    if (!faecher_vorhanden()) {
        return;
    }

    // Fach auswählen
    faecher_anzeigen(); //Funktion von faecher.c
    printf("Fach-ID eingeben: ");
    scanf("%d", &neu.fach_id);

    // Eingabepuffer leeren
    int zeichen;
    while ((zeichen = getchar()) != '\n' && zeichen != EOF) {
    }

    // Thema eingeben
    printf("Lernthema eingeben: ");
    fgets(neu.thema, sizeof(neu.thema), stdin);

    // Zeilenumbruch entfernen
    neu.thema[strcspn(neu.thema, "\n")] = '\0';

    // Datum eingeben
    printf("Datum (JJJJ-MM-TT): ");
    fgets(neu.datum, sizeof(neu.datum), stdin);

    neu.datum[strcspn(neu.datum, "\n")] = '\0';

    // Lernzeit eingeben
    printf("Lernzeit in Minuten: ");
    scanf("%d", &neu.minuten);

    // Eintrag speichern
    eintrag_anlegen(neu);

    printf("\nLernzeit wurde gespeichert!\n");
}


//Funktion für neue Messung
static void lernzeit_messen(void)
{
    Lerneinheit neu;
    time_t start, ende;
    double sekunden;

    printf("\n--- Lernzeit messen ---\n");

    if (!faecher_vorhanden()) {
        return;
    }

    // Fach-ID eingeben
    faecher_anzeigen(); //Funktion von faecher.c
    printf("Fach-ID eingeben: ");
    scanf("%d", &neu.fach_id);

    // Eingabepuffer leeren
    int zeichen;
    while ((zeichen = getchar()) != '\n' && zeichen != EOF) {
    }

    // Thema eingeben
    printf("Lernthema eingeben: ");
    fgets(neu.thema, sizeof(neu.thema), stdin);
    neu.thema[strcspn(neu.thema, "\n")] = '\0';

    printf("\nLernzeit gestartet. Druecke Enter zum Beenden.\n");

    // Startzeit speichern
    time(&start);

    // Auf Enter warten
    getchar();

    // Endzeit speichern
    time(&ende);

    // Dauer berechnen
    sekunden = difftime(ende, start);
    neu.minuten = (int)(sekunden / 60);

    // Aktuelles Datum ermitteln
    struct tm *heute = localtime(&ende);
    strftime(neu.datum, sizeof(neu.datum), "%Y-%m-%d", heute);

    // Eintrag speichern
    eintrag_anlegen(neu);

    printf("\nDu hast %d Minuten gelernt!\n", neu.minuten);
}

//Funktion für Hauptmenue
void lernzeit_menue(void)
{
    int auswahl;

    do {
        printf("\n===== LERNZEIT =====\n");
        printf("1) Lernzeit messen\n");
        printf("2) Lernzeit nachtragen\n");
        printf("3) Lernzeit-Uebersicht anzeigen\n");
        printf("0) Zurueck zum Hauptmenue\n");
        printf("Auswahl: ");

        if (scanf("%d", &auswahl) != 1) {
            printf("Ungueltige Eingabe!\n");

            int zeichen;
            while ((zeichen = getchar()) != '\n' && zeichen != EOF) {
            }

            continue;
        }

        switch (auswahl) {
            case 1:
                lernzeit_messen();
                break;

            case 2:
                lernzeit_nachtragen();
                break;

            case 3:
                lernzeit_uebersicht();
                break;

            case 0:
                printf("Zurueck zum Hauptmenue.\n");
                break;

            default:
                printf("Ungueltige Auswahl!\n");
        }

    } while (auswahl != 0);
}

//Funktion für Display von Lernzeit pro Fach
int lernzeit_minuten_fuer_fach(int fach_id)
{
    Lerneinheit eintraege[MAX_LERNZEIT];
    int anzahl;
    int summe = 0;

    // Gespeicherte Lernzeiten laden
    anzahl = lernzeit_laden(eintraege, MAX_LERNZEIT);

    // Alle Einträge des gewünschten Fachs durchgehen
    for (int i = 0; i < anzahl; i++) {

        if (eintraege[i].fach_id == fach_id) {
            summe += eintraege[i].minuten;
        }
    }

    return summe;
}

//Funktion für Lernzeit_Uebersicht
static void lernzeit_uebersicht(void)
{
    Lerneinheit eintraege[MAX_LERNZEIT];
    int anzahl;
    int bereits_angezeigt;
    Fach faecher[MAX_FAECHER];
    int anzahl_faecher;

    anzahl = lernzeit_laden(eintraege, MAX_LERNZEIT);
    anzahl_faecher = faecher_laden(faecher, MAX_FAECHER); //Funktion von faecher.c

    printf("\n===== LERNZEIT-UEBERSICHT =====\n");

    faecher_anzeigen(); //Funktion von faecher.c

    if (anzahl == 0) {
        printf("Es sind noch keine Lernzeiten vorhanden.\n");
        return;
    }

    // Lernzeit pro Fach anzeigen
    printf("\n--- Lernzeit pro Fach ---\n");

    for (int i = 1; i < anzahl; i++) {

        bereits_angezeigt = 0;

        // Prüfen, ob das Fach bereits angezeigt wurde
        for (int j = 0; j < i; j++) {
            if (eintraege[i].fach_id == eintraege[j].fach_id) {
                bereits_angezeigt = 1;
                break;
            }
        }

        if (!bereits_angezeigt) {
            printf("%s: %d Minuten\n",
                   fach_name(faecher, anzahl_faecher, eintraege[i].fach_id),
                   lernzeit_minuten_fuer_fach(eintraege[i].fach_id));
        }
    }

    // Lernzeit pro Thema anzeigen
    printf("\n--- Lernzeit pro Thema ---\n");

    for (int i = 1; i < anzahl; i++) {

        bereits_angezeigt = 0;

        // Prüfen, ob das Thema für dieses Fach bereits angezeigt wurde
        for (int j = 0; j < i; j++) {
            if (eintraege[i].fach_id == eintraege[j].fach_id &&
                strcmp(eintraege[i].thema, eintraege[j].thema) == 0) {
                bereits_angezeigt = 1;
                break;
            }
        }

        if (!bereits_angezeigt) {
            int summe = 0;

            // Alle Lernzeiten für dieses Thema addieren
            for (int j = 0; j < anzahl; j++) {
                if (eintraege[i].fach_id == eintraege[j].fach_id &&
                    strcmp(eintraege[i].thema, eintraege[j].thema) == 0) {
                    summe += eintraege[j].minuten;
                }
            }

            printf("%s, Thema %s: %d Minuten\n",
                   fach_name(faecher, anzahl_faecher, eintraege[i].fach_id),
                   eintraege[i].thema,
                   summe);
        }
    }
}
