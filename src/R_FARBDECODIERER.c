/*------------------------------------------------------------------------------
R_FARBDECODIERER.c
Program to calculate the resistance or colorrings of resistors.
Autoren: Gian-Luca Lüthi, Tobias Horvath, Nicola Blaser
Company: FHGR
Version: 0.3
Date: 09.12.2026
Changelog:
0.1 09.12.2026 First Version
0.2 09.12.2026 Vereinfacht: nur 4-Ring-Widerstaende, 3 Funktionen
0.3 09.12.2026 Easter Eggs
------------------------------------------------------------------------------*/

//------------------------------------------------------------------------------
// Includes of Headerfiles
//------------------------------------------------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/R_FARBDECODIERER.h"

//------------------------------------------------------------------------------
// Farbtabelle: Index = Ziffer (0..9)
//------------------------------------------------------------------------------

static const char *FARBEN[10] = {
    "schwarz", "braun", "rot", "orange", "gelb",
    "gruen", "blau", "violett", "grau", "weiss"
};

// Farbname -> Zahl: 0..9 fuer Ziffern, gold = -1, silber = -2, unbekannt = -99
static int farbe_zu_zahl(const char *name)
{
    for (int i = 0; i < 10; i++) {
        if (strcmp(name, FARBEN[i]) == 0) return i;
    }
    if (strcmp(name, "gold") == 0) return -1;
    if (strcmp(name, "silber") == 0) return -2;
    return -99;
}

//------------------------------------------------------------------------------
// Farben -> Ohm
//------------------------------------------------------------------------------

double rf_farben_zu_ohm(const char *farben)
{
    char ring1[20], ring2[20], ring3[20];

    if (sscanf(farben, "%19s %19s %19s", ring1, ring2, ring3) != 3) return -1;

    int ziffer1 = farbe_zu_zahl(ring1);
    int ziffer2 = farbe_zu_zahl(ring2);
    int exponent = farbe_zu_zahl(ring3);

    // 1. Ring 1..9, 2. Ring 0..9, 3. Ring Ziffernfarbe oder gold/silber
    if (ziffer1 < 1 || ziffer2 < 0 || exponent < -2) return -1;

    double ohm = ziffer1 * 10 + ziffer2;
    for (; exponent > 0; exponent--) ohm *= 10;
    for (; exponent < 0; exponent++) ohm /= 10;
    return ohm;
}

//------------------------------------------------------------------------------
// Ohm -> Farben
//------------------------------------------------------------------------------

const char *rf_ohm_zu_farben(double ohm)
{
    static char text[64];
    int exponent = 0;

    if (ohm < 0.1 || ohm > 99e9) return NULL;

    // Wert auf zwei Stellen (10..99) bringen und Zehnerpotenz mitzaehlen
    while (ohm >= 99.5) { ohm /= 10; exponent++; }
    while (ohm < 9.95)  { ohm *= 10; exponent--; }
    int zahl = (int)(ohm + 0.5);

    const char *multiplikator = (exponent == -1) ? "gold"
                              : (exponent == -2) ? "silber"
                              : FARBEN[exponent];

    snprintf(text, sizeof text, "%s %s %s gold",
             FARBEN[zahl / 10], FARBEN[zahl % 10], multiplikator);
    return text;
}

//------------------------------------------------------------------------------
// Interaktiver Teil
//------------------------------------------------------------------------------

void rf_starten(void)
{
    char eingabe[100];

    printf("\n--- Widerstands-Farbcode (4 Ringe) ---\n");
    printf("Farben eingeben (z.B. gelb violett rot gold)\n");
    printf("oder Wert in Ohm (z.B. 4700). Mit 'ende' zurueck.\n");

    while (printf("> "), fgets(eingabe, sizeof eingabe, stdin) != NULL) {
        eingabe[strcspn(eingabe, "\r\n")] = '\0';    // Zeilenumbruch entfernen

        if (eingabe[0] == '\0') continue;            // leere Zeile ignorieren
        if (strcmp(eingabe, "ende") == 0) return;

        if (strstr(eingabe, "rosa rosa") != NULL) {  // ;)
#ifdef _WIN32
            system("color DF");
#else
            printf("\x1b[48;5;205m\x1b[97m\x1b[2J\x1b[H");
#endif
            printf("Das ist kein Widerstand. Das ist ein Lebensstil.\n");
            continue;
        }

        double ohm;
        if (eingabe[0] >= '0' && eingabe[0] <= '9') {   // Zahl -> Farben
            ohm = atof(eingabe);
            const char *farben = rf_ohm_zu_farben(ohm);
            if (ohm == 404) printf("Widerstand not found!\n");
            else if (farben != NULL) printf("Farben: %s\n", farben);
            else printf("Wert muss zwischen 0.1 und 99000000000 Ohm liegen.\n");
        } else {                                         // Farben -> Zahl
            ohm = rf_farben_zu_ohm(eingabe);
            if (ohm < 0) printf("Ungueltige Farben. Erlaubt: schwarz braun rot orange "
                                "gelb gruen blau violett grau weiss gold silber\n");
            else if (ohm >= 1e6) printf("Widerstand: %g MOhm\n", ohm / 1e6);
            else if (ohm >= 1e3) printf("Widerstand: %g kOhm\n", ohm / 1e3);
            else printf("Widerstand: %g Ohm\n", ohm);
        }
        if (ohm == 42) printf("Die Antwort auf alles, aber was war nochmal die Frage?\n");
    }
}
