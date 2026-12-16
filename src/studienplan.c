/* studienplan.c
Programm: Studienplaner – Gesamtes Programm (Fächer, Lernzeit, Noten, Dashboard & Hauptmenü)
Autoren: Leo Gabathuler, Ignacio Staubli
Firma: FHGR
Version: 1.0
Datum: 16.12.2026
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/studienplan.h"

#ifdef _WIN32
#include <windows.h>

static void ansiAktivieren(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modus = 0;
    if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &modus)) {
        SetConsoleMode(h, modus | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
}
#else
static void ansiAktivieren(void) {}
#endif

#define FAECHER_DATEI  "faecher.csv"
#define LERNZEIT_DATEI "lernzeit.csv"
#define NOTEN_DATEI    "noten.csv"


/* =========================================================================
   1. FÄCHERVERWALTUNG
   ========================================================================= */

static void faecher_speichern(Fach faecher[], int anzahl) {
    FILE *datei = fopen(FAECHER_DATEI, "w");
    if (datei == NULL) {
        printf("Fehler: %s konnte nicht gespeichert werden.\n", FAECHER_DATEI);
        return;
    }

    fprintf(datei, "id;name\n");
    for (int i = 0; i < anzahl; i++) {
        fprintf(datei, "%d;%s\n", faecher[i].id, faecher[i].name);
    }
    fclose(datei);
}

int faecher_laden(Fach faecher[], int max) {
    FILE *datei = fopen(FAECHER_DATEI, "r");
    if (datei == NULL) {
        faecher_speichern(faecher, 0);
        return 0;
    }

    char zeile[100];
    int anzahl = 0;

    while (anzahl < max && fgets(zeile, sizeof(zeile), datei) != NULL) {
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
    if (strlen(name) == 0 || strlen(name) > 39 || strchr(name, ';') != NULL) {
        return -1;
    }

    Fach faecher[MAX_FAECHER];
    int anzahl = faecher_laden(faecher, MAX_FAECHER);
    if (anzahl >= MAX_FAECHER) {
        return -1;
    }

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
        while (getchar() != '\n');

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


/* =========================================================================
   2. LERNZEITVERWALTUNG
   ========================================================================= */

static const char *fach_name(const Fach faecher[], int anzahl, int fach_id) {
    for (int i = 0; i < anzahl; i++) {
        if (faecher[i].id == fach_id) {
            return faecher[i].name;
        }
    }
    return "Unbekanntes Fach";
}

static int lernzeit_laden(Lerneinheit eintraege[], int max) {
    FILE *datei = fopen(LERNZEIT_DATEI, "r");
    char zeile[128];
    int anzahl = 0;

    if (datei == NULL) {
        return 0;
    }

    if (fgets(zeile, sizeof(zeile), datei) == NULL) {
        fclose(datei);
        return 0;
    }

    while (anzahl < max && fgets(zeile, sizeof(zeile), datei) != NULL) {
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

static void eintrag_anlegen(Lerneinheit eintrag) {
    FILE *datei = fopen(LERNZEIT_DATEI, "a+");

    if (datei == NULL) {
        printf("Fehler beim Oeffnen der Datei!\n");
        return;
    }

    fseek(datei, 0, SEEK_END);

    if (ftell(datei) == 0) {
        fprintf(datei, "fach_id;thema;datum;minuten\n");
    }

    fprintf(datei, "%d;%s;%s;%d\n",
            eintrag.fach_id,
            eintrag.thema,
            eintrag.datum,
            eintrag.minuten);

    fclose(datei);
}

static void lernzeit_nachtragen(void) {
    Lerneinheit neu;

    printf("\n--- Lernzeit nachtragen ---\n");

    faecher_anzeigen();
    printf("Fach-ID eingeben: ");
    scanf("%d", &neu.fach_id);

    int zeichen;
    while ((zeichen = getchar()) != '\n' && zeichen != EOF) {
    }

    printf("Lernthema eingeben: ");
    fgets(neu.thema, sizeof(neu.thema), stdin);
    neu.thema[strcspn(neu.thema, "\n")] = '\0';

    printf("Datum (JJJJ-MM-TT): ");
    fgets(neu.datum, sizeof(neu.datum), stdin);
    neu.datum[strcspn(neu.datum, "\n")] = '\0';

    printf("Lernzeit in Minuten: ");
    scanf("%d", &neu.minuten);

    eintrag_anlegen(neu);

    printf("\nLernzeit wurde gespeichert!\n");
}

static void lernzeit_messen(void) {
    Lerneinheit neu;
    time_t start, ende;
    double sekunden;

    printf("\n--- Lernzeit messen ---\n");

    faecher_anzeigen();
    printf("Fach-ID eingeben: ");
    scanf("%d", &neu.fach_id);

    int zeichen;
    while ((zeichen = getchar()) != '\n' && zeichen != EOF) {
    }

    printf("Lernthema eingeben: ");
    fgets(neu.thema, sizeof(neu.thema), stdin);
    neu.thema[strcspn(neu.thema, "\n")] = '\0';

    printf("\nLernzeit gestartet. Druecke Enter zum Beenden.\n");

    time(&start);
    getchar();
    time(&ende);

    sekunden = difftime(ende, start);
    neu.minuten = (int)(sekunden / 60);

    struct tm *heute = localtime(&ende);
    strftime(neu.datum, sizeof(neu.datum), "%Y-%m-%d", heute);

    eintrag_anlegen(neu);

    printf("\nDu hast %d Minuten gelernt!\n", neu.minuten);
}

int lernzeit_minuten_fuer_fach(int fach_id) {
    Lerneinheit eintraege[MAX_LERNZEIT];
    int anzahl;
    int summe = 0;

    anzahl = lernzeit_laden(eintraege, MAX_LERNZEIT);

    for (int i = 0; i < anzahl; i++) {
        if (eintraege[i].fach_id == fach_id) {
            summe += eintraege[i].minuten;
        }
    }

    return summe;
}

static void lernzeit_uebersicht(void) {
    Lerneinheit eintraege[MAX_LERNZEIT];
    int anzahl;
    int bereits_angezeigt;
    Fach faecher[MAX_FAECHER];
    int anzahl_faecher;

    anzahl = lernzeit_laden(eintraege, MAX_LERNZEIT);
    anzahl_faecher = faecher_laden(faecher, MAX_FAECHER);

    printf("\n===== LERNZEIT-UEBERSICHT =====\n");

    faecher_anzeigen();

    if (anzahl == 0) {
        printf("Es sind noch keine Lernzeiten vorhanden.\n");
        return;
    }

    printf("\n--- Lernzeit pro Fach ---\n");

    for (int i = 0; i < anzahl; i++) {
        bereits_angezeigt = 0;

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

    printf("\n--- Lernzeit pro Thema ---\n");

    for (int i = 0; i < anzahl; i++) {
        bereits_angezeigt = 0;

        for (int j = 0; j < i; j++) {
            if (eintraege[i].fach_id == eintraege[j].fach_id &&
                strcmp(eintraege[i].thema, eintraege[j].thema) == 0) {
                bereits_angezeigt = 1;
                break;
            }
        }

        if (!bereits_angezeigt) {
            int summe = 0;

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

void lernzeit_menue(void) {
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


/* =========================================================================
   3. NOTENVERWALTUNG & ZUSAMMENFASSUNG
   ========================================================================= */

static int noten_laden(Note n[], int max) {
    FILE *datei = fopen(NOTEN_DATEI, "r");
    if (datei == NULL) {
        return 0;
    }

    char zeile[200];
    int anzahl = 0;

    while (anzahl < max && fgets(zeile, sizeof(zeile), datei) != NULL) {
        int gelesen = sscanf(zeile, "%d;%d;%39[^;];%f;%f;%f",
                             &n[anzahl].id, &n[anzahl].fach_id, n[anzahl].titel,
                             &n[anzahl].punkte, &n[anzahl].max_punkte, &n[anzahl].note);
        if (gelesen == 6) {
            anzahl++;
        }
    }

    fclose(datei);
    return anzahl;
}

static void noten_speichern(Note n[], int anzahl) {
    FILE *datei = fopen(NOTEN_DATEI, "w");
    if (datei == NULL) {
        printf("Fehler: %s konnte nicht gespeichert werden.\n", NOTEN_DATEI);
        return;
    }

    fprintf(datei, "id;fach_id;titel;punkte;max_punkte;note\n");
    for (int i = 0; i < anzahl; i++) {
        fprintf(datei, "%d;%d;%s;%.2f;%.2f;%.2f\n",
                n[i].id, n[i].fach_id, n[i].titel,
                n[i].punkte, n[i].max_punkte, n[i].note);
    }

    fclose(datei);
}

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
        return 0.0;
    }
    return summe / anzahl_fach;
}

static void note_eintragen(void) {
    printf("\n\n------------ Note eintragen ------------\n");

    Note noten[MAX_NOTEN];
    int anzahl = noten_laden(noten, MAX_NOTEN);
    if (anzahl >= MAX_NOTEN) {
        printf("Es sind schon %d Noten gespeichert, mehr geht nicht.\n", MAX_NOTEN);
        return;
    }

    Note neu;

    faecher_anzeigen();
    printf("Fach wählen: ");
    neu.fach_id = -1;
    scanf("%d", &neu.fach_id);
    while (getchar() != '\n');

    Fach faecher[MAX_FAECHER];
    int anzahl_faecher = faecher_laden(faecher, MAX_FAECHER);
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

    char text[100];
    printf("Titel: ");
    fgets(text, sizeof(text), stdin);
    text[strcspn(text, "\n")] = '\0';

    if (strlen(text) == 0 || strlen(text) > 39 || strchr(text, ';') != NULL) {
        printf("Titel ungültig (leer, länger als 39 Zeichen oder mit ';').\n");
        return;
    }
    strcpy(neu.titel, text);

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

    if (neu.max_punkte <= 0 || neu.punkte < 0 || neu.punkte > neu.max_punkte) {
        printf("Punkte ungültig. Note wurde nicht gespeichert.\n");
        return;
    }
    if (neu.note < 1.0 || neu.note > 6.0) {
        printf("Note muss zwischen 1.0 und 6.0 liegen. Note wurde nicht gespeichert.\n");
        return;
    }

    int max_id = 0;
    for (int i = 0; i < anzahl; i++) {
        if (noten[i].id > max_id) {
            max_id = noten[i].id;
        }
    }
    neu.id = max_id + 1;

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

    for (int i = 0; i < anzahl; i++) {
        printf("  Nr. %-3d %-25s Note %.2f\n", noten[i].id, noten[i].titel, noten[i].note);
    }

    int id = -1;
    printf("Welche Nr. löschen? ");
    scanf("%d", &id);
    while (getchar() != '\n');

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

    for (int i = pos; i < anzahl - 1; i++) {
        noten[i] = noten[i + 1];
    }
    anzahl--;
    noten_speichern(noten, anzahl);

    printf("Note gelöscht.\n");
}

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

    printf("%-25s %-9s %-13s\n", "Fach", "Schnitt", "Lernzeit");

    for (int i = 0; i < anzahl_faecher; i++) {
        int id = faecher[i].id;
        float schnitt = noten_schnitt_fuer_fach(id);
        int minuten   = lernzeit_minuten_fuer_fach(id);

        printf("%-25s ", faecher[i].name);

        if (schnitt > 0) {
            printf("%-9.2f ", schnitt);
        } else {
            printf("%-9s ", "-");
        }

        printf("%2d h %02d min\n", minuten / 60, minuten % 60);
    }
}


/* =========================================================================
   4. DASHBOARD & HAUPTPROGRAMM
   ========================================================================= */

static void dashboard(void) {
    Fach faecher[MAX_FAECHER];
    int n = faecher_laden(faecher, MAX_FAECHER);

    printf("\n========================================\n");
    printf("               ÜBERSICHT\n");
    printf("========================================\n");
    for (int i = 0; i < n; i++) {
        int min = lernzeit_minuten_fuer_fach(faecher[i].id);
        printf("%-25s  %2d h %02d min gelernt\n", faecher[i].name, min / 60, min % 60);
    }
}

void studienplan_func(void) {
    ansiAktivieren();

    #ifdef _WIN32
    system("chcp 65001 > nul");
    #endif

    dashboard();

    int wahl;
    do {
        printf("\n\n########################################\n");
        printf("            STUDIENPLANER\n");
        printf("########################################\n");
        printf("1) Lernzeit\n2) Noten\n3) Zusammenfassung\n4) Fächer\n0) Beenden\nWahl: ");
        int gelesen = scanf("%d", &wahl);
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        if (gelesen != 1) {
            wahl = (c == EOF) ? 0 : -1;
        }
        switch (wahl) {
            case 1: lernzeit_menue();        break;
            case 2: noten_menue();           break;
            case 3: noten_zusammenfassung(); break;
            case 4: faecher_menue();         break;
        }
    } while (wahl != 0);

    #ifndef __linux__
    system("pause");
    #endif

    return 0;
}
