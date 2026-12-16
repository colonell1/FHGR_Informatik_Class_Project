/* studienplaner.c
Programm: Studienplaner – Startfunktion mit Dashboard und Hauptmenü
Autor: Leo Gabathuler
Firma: FHGR
Version: 0.3
Datum: 16.12.2026
Änderungen:
0.1, 10.12.2026 Erste Version
0.2, 13.12.2026 Anpassung des Erscheinungsbild
0.3, 16.12.2026 von main.c umbenannt, main() wird zu studienplaner_starten(),
                damit das Programm in ein gemeinsames Programm aller Gruppen passt
*/

// Einbinden von Headerdateien der Programmbibliothek
#include <stdio.h>      // printf, scanf, getchar
#include <stdlib.h>     // system("pause"), system("chcp ...")

// Eigene Headerdateien der drei Teile
#include "../include/studienplaner.h"

/* ----------------- ANSI Farben Aktivieren --------------------*/
#ifdef _WIN32
#include <windows.h>

static void ansiAktivieren() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modus = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &modus)) {
        SetConsoleMode(h, modus | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}
#else
static void ansiAktivieren(void) {}
#endif

/* -----------------------------------------------------*/

// Kurze Übersicht beim Start: Lernzeit und nächste Prüfung pro Fach
static void dashboard(void) {
    Fach faecher[MAX_FAECHER];
    int n = faecher_laden(faecher, MAX_FAECHER);

    printf("\n========================================\n");
    printf("               ÜBERSICHT\n");
    printf("========================================\n");
    for (int i = 0; i < n; i++) {
        //int tage = termine_tage_bis_pruefung(faecher[i].id);
        int min  = lernzeit_minuten_fuer_fach(faecher[i].id);

        printf("%-25s  %2d h %02d min gelernt", faecher[i].name, min / 60, min % 60);
        //if (tage >= 0)
          //  printf("   Prüfung in %d Tagen", tage);
        printf("\n");
    }
}

// Startet den Studienplaner (wird von main() aufgerufen)
void studienplaner_starten(void) {

    //ANSI Farben aktivieren
    ansiAktivieren();
    
    // Umlaute zulassen
    system("chcp 65001 > nul");


    dashboard();

    int wahl;
    do {
        printf("\n\n########################################\n");
        printf("            STUDIENPLANER\n");
        printf("########################################\n");
        printf("1) Termine\n2) Lernzeit\n3) Noten\n4) Zusammenfassung\n5) Fächer\n0) Beenden\nWahl: ");
        int gelesen = scanf("%d", &wahl);
        // Rest der Zeile (inkl. '\n') immer entfernen, auch nach gültiger Zahl.
        // Sonst liest das nächste fgets (z. B. in termine_menue) eine leere Zeile.
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        if (gelesen != 1) {
            wahl = (c == EOF) ? 0 : -1;   // bei EOF beenden statt endlos zu laufen
        }
        switch (wahl) {
            case 1: termine_menue();         break;
            case 2: lernzeit_menue();        break;
            case 3: noten_menue();           break;
            case 4: noten_zusammenfassung(); break;
            case 5: faecher_menue();         break;
        }
    } while (wahl != 0);

    // Zurück zum Aufrufer (main bzw. gemeinsames Programm aller Gruppen)
}
