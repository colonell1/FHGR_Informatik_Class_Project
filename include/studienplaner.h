/* studienplaner.h
Programm: Studienplaner – gemeinsamer Header für alle Teile
Firma: FHGR
Version: 1.0
Datum: 16.12.2026
Änderungen:
1.0, 16.12.2026 faecher.h, termine.h, lernzeit.h und noten.h zu einer Datei zusammengefasst

Enthält nur die öffentlichen Funktionen, über die die Teile miteinander reden.
Interne structs (Termin, Lerneinheit, Note) und Hilfsfunktionen bleiben
in der jeweiligen .c-Datei (static).
*/

#ifndef STUDIENPLANER_H
#define STUDIENPLANER_H


/* ---------- Start (studienplaner.c) ---------- */

void studienplaner_starten(void);               // Dashboard + Hauptmenü, für main()


/* ---------- Fächer (faecher.c, gemeinsam) ---------- */

#define MAX_FAECHER 20

typedef struct {
    int  id;
    char name[40];
} Fach;

int  faecher_laden(Fach faecher[], int max);   // Anzahl, 0 wenn Datei fehlt (legt dann leere Datei an)
void faecher_anzeigen(void);                    // "1) Grundlagen Informatik" ...
void faecher_menue(void);                       // für main.c, Menüpunkt 5
int  faecher_hinzufuegen(const char *name);     // neue id, -1 bei Fehler


/* ---------- Termine (termine.c, Person 1) ---------- */

void termine_menue(void);                       // für main.c, Menüpunkt 1
/*int termine_tage_bis_pruefung(int fach_id);   // nächste Prüfung, -1 wenn keine (noch nicht umgesetzt)*/


/* ---------- Lernzeit (lernzeit.c, Person 2) ---------- */

void lernzeit_menue(void);                      // für main.c, Menüpunkt 2
int  lernzeit_minuten_fuer_fach(int fach_id);   // 0 wenn keine


/* ---------- Noten (noten.c, Person 3) ---------- */

void  noten_menue(void);                        // für main.c, Menüpunkt 3
void  noten_zusammenfassung(void);              // für main.c, Menüpunkt 4
float noten_schnitt_fuer_fach(int fach_id);     // 0.0 wenn keine Noten


#endif
