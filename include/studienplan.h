/* studienplan.h
Programm: Studienplaner – Gesamte Deklarationen (Fächer, Lernzeit, Noten, Hauptprogramm)
Autoren: Leo Gabathuler, Ignacio Staubli
Firma: FHGR
Version: 1.0
Datum: 16.12.2026
*/

#ifndef STUDIENPLAN_H
#define STUDIENPLAN_H

#define MAX_FAECHER  20
#define MAX_LERNZEIT 100
#define MAX_NOTEN    100

void studienplan_func(void);

typedef struct {
    int  id;
    char name[40];
} Fach;

typedef struct {
    int  fach_id;
    char thema[32];
    char datum[11];
    int  minuten;
} Lerneinheit;

typedef struct {
    int   id;
    int   fach_id;
    char  titel[40];
    float punkte;
    float max_punkte;
    float note;
} Note;

/* Fächer */
int  faecher_laden(Fach faecher[], int max);
void faecher_anzeigen(void);
void faecher_menue(void);
int  faecher_hinzufuegen(const char *name);

/* Lernzeit */
void lernzeit_menue(void);
int  lernzeit_minuten_fuer_fach(int fach_id);

/* Noten */
void  noten_menue(void);
void  noten_zusammenfassung(void);
float noten_schnitt_fuer_fach(int fach_id);

#endif
