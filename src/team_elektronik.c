/*
 * team_elektronik.c
 * Formelrechner Elektronik - alle Formeln unseres Teams in einer Datei.
 *
 * Oeffentlich ist nur team_elektronik_start() (siehe team_elektronik.h).
 * Alle anderen Funktionen sind "static", also nur in dieser Datei sichtbar.
 * So gibt es beim Zusammenfuehren keine Namenskonflikte mit anderen Teams.
 *
 * Kompilieren mit der Mathe-Bibliothek: gcc ... -lm
 */

#include <stdio.h>
#include <math.h>
#include "../include/team_elektronik.h"

/* Physikalische Konstanten */
#define PI   3.14159265358979323846
#define EPS0 8.854e-12          /* elektrische Feldkonstante in F/m */
#define MU0  (4.0 * PI * 1e-7)  /* magnetische Feldkonstante in H/m */


/* ======================================================================
 * Gemeinsame Eingabefunktionen (aus Teil 4)
 * ====================================================================== */

/*
 * hilfe.c
 * Hilfsfunktionen fuer die Eingabe, die alle Formeln benutzen.
 */

/* Loescht den Rest der Eingabezeile (z.B. falsch eingegebene Buchstaben). */
static void puffer_leeren(void)
{
    int c;
    /* Zeichen lesen, bis Zeilenende oder Dateiende erreicht ist */
    while ((c = getchar()) != '\n' && c != EOF) {
        /* nichts tun, Zeichen wird einfach verworfen */
    }
}

static double eingabe(const char *text)
{
    double wert;

    while (1) {
        printf("%s", text);
        /* scanf gibt die Anzahl erfolgreich gelesener Werte zurueck */
        if (scanf("%lf", &wert) == 1) {
            puffer_leeren();      /* Rest der Zeile wegwerfen */
            return wert;
        }
        printf("Ungueltige Eingabe! Bitte eine Zahl eingeben (z.B. 4.7e3).\n");
        puffer_leeren();          /* falsche Eingabe wegwerfen */
    }
}

static double eingabe_positiv(const char *text)
{
    double wert;

    while (1) {
        wert = eingabe(text);
        if (wert > 0) {
            return wert;
        }
        printf("Der Wert muss groesser als 0 sein!\n");
    }
}

static int eingabe_ganzzahl(const char *text)
{
    int wert;

    while (1) {
        printf("%s", text);
        if (scanf("%d", &wert) == 1) {
            puffer_leeren();
            return wert;
        }
        printf("Ungueltige Eingabe! Bitte eine ganze Zahl eingeben.\n");
        puffer_leeren();
    }
}

static int ist_null(double x)
{
    /* Bei Kommazahlen nie mit == 0 vergleichen, sondern mit kleiner Toleranz */
    return fabs(x) < 1e-15;
}


/* ======================================================================
 * Teil 3: Formeln Parallelschaltung, Spannungsteiler, Vorwiderstand Diode/LED
 * ====================================================================== */

//
// Created by schmi on 14.12.2026.
//

//Parallelschaltung
//Gesamtwiderstand
static double parallel_Rges(double R1, double R2) {
    return (R1 * R2) / (R1 + R2);
}
//R1 berechnen
static double parallel_R1(double Rges, double R2) {
    return (Rges * R2) / (R2 - Rges);
}
//R2 berechnen
static double parallel_R2(double Rges, double R1) {
    return (Rges * R1) / (R1 - Rges);
}
//Spannungsteiler
//Ausgangsspannung
static double spannungsteiler_Uaus (double Uein, double R1, double R2) {
    return Uein * R2 / (R1 + R2);
}
//Eingangsspannung
static double spannungsteiler_Uein (double Uaus, double R1, double R2) {
    return Uaus * (R1 + R2) / R2;
}
//R1 berechnen
static double spannungsteiler_R1 (double Uaus, double Uein, double R2) {
    return R2 * (Uein - Uaus) / Uaus;
}
//R2 berechnen
static double spannungsteiler_R2 (double Uaus, double Uein, double R1) {
    return Uaus * R1 / (Uein - Uaus);
}
//Vorwiderstand Diode/LED
//Vorwiderstand
static double diode_Rv(double U, double Uf, double If) {
    return (U - Uf) / If;
}
//Versorgungsspannung
static double diode_U(double Rv, double Uf, double If) {
    return Rv * If + Uf;
}
//Durchlassspannung
static double diode_Uf(double U, double Rv, double If) {
    return U - Rv * If;
}
//Durchlassstrom
static double diode_If(double U, double Uf, double Rv) {
    return (U - Uf) / Rv;
}


/* ======================================================================
 * Teil 3: Menue Widerstaende
 * ====================================================================== */

/* Vorher main(), jetzt eine Funktion, damit sie ins Gesamtprogramm passt */
static void widerstand_menue(void) {
    int formel, variable;
    double R1, R2, Rges;
    double Uein, Uaus;
    double U, Uf, If, Rv;
    double ergebnis;
// Menue
    do {
        printf("Formelrechner\n");
        printf("1. Parallelschaltung\n");
        printf("2. Spannungsteiler\n");
        printf("3. Vorwiderstand Diode / LED\n");

        printf("Mit welcher Formel soll gerechnet werden? (Zahl eingeben)\n");
        formel = eingabe_ganzzahl("");
    }while (formel < 1 || formel > 3);
//Formel 1: Parallelschaltung
    if (formel == 1) {
        printf("1. Rges\n");
        printf("2. R1\n");
        printf("3. R2\n");
        printf("Welche Variable wollen Sie berechnen? (Zahl eingeben)\n");
        variable = eingabe_ganzzahl("");

        if (variable == 1) {
            printf("R1 in Ohm: ");
            scanf("%lf", &R1);
            printf("R2 in Ohm: ");
            scanf("%lf", &R2);

            ergebnis = parallel_Rges(R1, R2);
            printf("Rges=%.2f Ohm\n", ergebnis);
        }
        else if (variable == 2) {
            printf("Rges in Ohm: ");
            scanf("%lf", &Rges);
            printf("R2 in Ohm: ");
            scanf("%lf", &R2);

            ergebnis = parallel_R1(Rges, R2);
            printf("R1=%.2f Ohm\n", ergebnis);
        }
        else if (variable == 3) {
            printf("Rges in Ohm: ");
            scanf("%lf", &Rges);
            printf("R1 in Ohm: ");
            scanf("%lf", &R1);

            ergebnis = parallel_R2(Rges, R1);
            printf("R2=%.2f Ohm\n", ergebnis);
        }
        else
            printf("Ungueltige Auswahl fuer gesuchte Variable!\n");
    }
//Formel 2: Spannungsteiler
    else if (formel == 2) {
        printf("1. Uaus\n");
        printf("2. Uein\n");
        printf("3. R1\n");
        printf("4. R2\n");
        printf("Welche Variable wollen Sie berechnen? (Zahl eingeben)\n");
        variable = eingabe_ganzzahl("");

        if (variable == 1) {
            printf("Uein in Volt: ");
            scanf("%lf", &Uein);
            printf("R1 in Ohm: ");
            scanf("%lf", &R1);
            printf("R2 in Ohm: ");
            scanf("%lf", &R2);

            ergebnis = spannungsteiler_Uaus(Uein, R1, R2);
            printf("Uaus=%.2f V\n", ergebnis);
        }
        else if (variable == 2) {
            printf("Uaus in Volt: ");
            scanf("%lf", &Uaus);
            printf("R1 in Ohm: ");
            scanf("%lf", &R1);
            printf("R2 in Ohm: ");
            scanf("%lf", &R2);

            ergebnis = spannungsteiler_Uein(Uaus, R1, R2);
            printf("Uein=%.2f V\n", ergebnis);
        }
        else if (variable == 3) {
            printf("Uaus in Volt: ");
            scanf("%lf", &Uaus);
            printf("Uein in Volt: ");
            scanf("%lf", &Uein);
            printf("R2 in Ohm: ");
            scanf("%lf", &R2);

            ergebnis = spannungsteiler_R1(Uaus, Uein, R2);
            printf("R1=%.2f Ohm\n", ergebnis);
        }
        else if (variable == 4) {
            printf("Uaus in Volt: ");
            scanf("%lf", &Uaus);
            printf("Uein in Volt: ");
            scanf("%lf", &Uein);
            printf("R1 in Ohm: ");
            scanf("%lf", &R1);

            ergebnis = spannungsteiler_R2(Uaus, Uein, R1);
            printf("R2=%.2f Ohm\n", ergebnis);
        }
        else
            printf("Ungueltige Auswahl fuer gesuchte Variable!\n");
    }
    //Formel 3
    else if (formel == 3) {
            printf("1. Rv\n");
            printf("2. U\n");
            printf("3. Uf\n");
            printf("4. If\n");
            printf("Welche Variable wollen Sie berechnen? (Zahl eingeben)\n");
            variable = eingabe_ganzzahl("");

            if (variable == 1) {
                printf("U in Volt: ");
                scanf("%lf", &U);
                printf("Uf in Volt: ");
                scanf("%lf", &Uf);
                printf("If in Ampere: ");
                scanf("%lf", &If);

                ergebnis = diode_Rv(U, Uf, If);
                printf("Rv=%.2f Ohm\n", ergebnis);
            }
            else if (variable == 2) {
                printf("Rv in Ohm: ");
                scanf("%lf", &Rv);
                printf("Uf in Volt: ");
                scanf("%lf", &Uf);
                printf("If in Ampere: ");
                scanf("%lf", &If);

                ergebnis = diode_U(Rv, Uf, If);
                printf("U=%.2f V\n", ergebnis);
            }
            else if (variable == 3) {
                printf("Rv in Ohm: ");
                scanf("%lf", &Rv);
                printf("U in Volt: ");
                scanf("%lf", &U);
                printf("If in Ampere: ");
                scanf("%lf", &If);

                ergebnis = diode_Uf(U, Rv, If);
                printf("Uf=%.2f V\n", ergebnis);
            }
            else if (variable == 4) {
                printf("Rv in Ohm: ");
                scanf("%lf", &Rv);
                printf("U in Volt: ");
                scanf("%lf", &U);
                printf("Uf in Volt: ");
                scanf("%lf", &Uf);

                ergebnis = diode_If(U, Uf, Rv);
                printf("If=%.2f A\n", ergebnis);
            }
            else
                printf("Ungueltige Auswahl fuer gesuchte Variable!\n");
    }
    else
        printf("Ungueltige Auswahl fuer Formel!\n");
}


/* ======================================================================
 * Teil 2: Leiterwiderstand, Plattenkondensator, Spule
 * ====================================================================== */

/*
 * bauteile.c (Person 2)
 * Formeln 4-6: Leiterwiderstand, Plattenkondensator, Spule
 */

/* Kleine Hilfsfunktion spart Hunderte Zeilen Wiederholung */
static double frage(const char *text) {
    return eingabe_positiv(text);
}

/* ---------------------------------------------------------------
 * Formel 4: Leiterwiderstand  R = rho * l / A
 * --------------------------------------------------------------- */
static void leiterwiderstand(void) {
    printf("\n--- Leiterwiderstand: R = rho * l / A ---\n");
    printf("(Kupfer: rho = 0.0178, Aluminium: rho = 0.0278)\n");
    printf("Gesucht: 1 = R | 2 = rho | 3 = Laenge l | 4 = Querschnitt A\n");

    int wahl = eingabe_ganzzahl("Auswahl: ");

    switch (wahl) {
        case 1:
            printf("R = %.4g Ohm\n", frage("rho [Ohm*mm^2/m]: ") * frage("l [m]: ") / frage("A [mm^2]: "));
            break;
        case 2:
            printf("rho = %.4g Ohm*mm^2/m\n", frage("R [Ohm]: ") * frage("A [mm^2]: ") / frage("l [m]: "));
            break;
        case 3:
            printf("l = %.4g m\n", frage("R [Ohm]: ") * frage("A [mm^2]: ") / frage("rho [Ohm*mm^2/m]: "));
            break;
        case 4:
            printf("A = %.4g mm^2\n", frage("rho [Ohm*mm^2/m]: ") * frage("l [m]: ") / frage("R [Ohm]: "));
            break;
        default:
            printf("Ungueltige Auswahl.\n");
    }
}

/* ---------------------------------------------------------------
 * Formel 5: Plattenkondensator  C = eps0 * epsr * A / s
 * --------------------------------------------------------------- */
static void plattenkondensator(void) {
    printf("\n--- Plattenkondensator: C = eps0 * epsr * A / s ---\n");
    printf("Gesucht: 1 = C | 2 = epsr | 3 = Flaeche A | 4 = Abstand s\n");

    int wahl = eingabe_ganzzahl("Auswahl: ");

    switch (wahl) {
        case 1:
            printf("C = %.4g F\n", EPS0 * frage("epsr (Luft = 1): ") * frage("A [m^2]: ") / frage("s [m]: "));
            break;
        case 2:
            printf("epsr = %.4g\n", frage("C [F]: ") * frage("s [m]: ") / (EPS0 * frage("A [m^2]: ")));
            break;
        case 3:
            printf("A = %.4g m^2\n", frage("C [F]: ") * frage("s [m]: ") / (EPS0 * frage("epsr: ")));
            break;
        case 4:
            printf("s = %.4g m\n", EPS0 * frage("epsr: ") * frage("A [m^2]: ") / frage("C [F]: "));
            break;
        default:
            printf("Ungueltige Auswahl.\n");
    }
}

/* ---------------------------------------------------------------
 * Formel 6: Spule  L = N^2 * mu0 * mur * A / l
 * --------------------------------------------------------------- */
static void spule(void) {
    printf("\n--- Spule: L = N^2 * mu0 * mur * A / l ---\n");
    printf("Gesucht: 1 = L | 2 = N | 3 = mur | 4 = Querschnitt A | 5 = Laenge l\n");

    int wahl = eingabe_ganzzahl("Auswahl: ");
    double n;

    switch (wahl) {
        case 1:
            n = frage("Windungen N: ");
            printf("L = %.4g H\n", n * n * MU0 * frage("mur (Luft = 1): ") * frage("A [m^2]: ") / frage("l [m]: "));
            break;
        case 2:
            printf("N = %.4g Windungen\n", sqrt(frage("L [H]: ") * frage("l [m]: ") / (MU0 * frage("mur: ") * frage("A [m^2]: "))));
            break;
        case 3:
            n = frage("Windungen N: ");
            printf("mur = %.4g\n", frage("L [H]: ") * frage("l [m]: ") / (n * n * MU0 * frage("A [m^2]: ")));
            break;
        case 4:
            n = frage("Windungen N: ");
            printf("A = %.4g m^2\n", frage("L [H]: ") * frage("l [m]: ") / (n * n * MU0 * frage("mur: ")));
            break;
        case 5:
            n = frage("Windungen N: ");
            printf("l = %.4g m\n", n * n * MU0 * frage("mur: ") * frage("A [m^2]: ") / frage("L [H]: "));
            break;
        default:
            printf("Ungueltige Auswahl.\n");
    }
}


/* ======================================================================
 * Teil 4: RC-Glied laden, entladen, Zeit bis Spannung
 * ====================================================================== */

/*
 * rc.c   (Person 3)
 * Formeln 7-9: RC-Glied laden, entladen, Zeit bis Spannung beim Laden
 * Zeitkonstante: tau = R * C
 * Benutzt die gemeinsamen Eingabefunktionen aus hilfe.h
 * und die Deklarationen aus formeln.h.
 */

/* Formel 7: RC laden  U(t) = U0 * (1 - e^(-t/tau)) */
static void rc_laden(void)
{
    double r, c, u0, t, tau, ut;

    printf("\n--- RC laden: U(t) = U0 * (1 - e^(-t/tau)), tau = R*C ---\n");
    r  = eingabe_positiv("R in Ohm: ");
    c  = eingabe_positiv("C in F: ");
    u0 = eingabe("U0 in V: ");
    t  = eingabe_positiv("t in s: ");

    tau = r * c;
    ut = u0 * (1 - exp(-t / tau));

    printf("tau = %g s\n", tau);
    printf("U(t) = %.4g V\n", ut);
}

/* Formel 8: RC entladen  U(t) = U0 * e^(-t/tau) */
static void rc_entladen(void)
{
    double r, c, u0, t, tau, ut;

    printf("\n--- RC entladen: U(t) = U0 * e^(-t/tau), tau = R*C ---\n");
    r  = eingabe_positiv("R in Ohm: ");
    c  = eingabe_positiv("C in F: ");
    u0 = eingabe("U0 in V: ");
    t  = eingabe_positiv("t in s: ");

    tau = r * c;
    ut = u0 * exp(-t / tau);

    printf("tau = %g s\n", tau);
    printf("U(t) = %.4g V\n", ut);
}

/* Formel 9: Zeit bis Spannung beim Laden  t = -tau * ln(1 - U/U0) */
static void rc_zeit_laden(void)
{
    double r, c, u0, u, tau, t;

    printf("\n--- RC Zeit bis Spannung: t = -tau * ln(1 - U/U0), tau = R*C ---\n");
    r  = eingabe_positiv("R in Ohm: ");
    c  = eingabe_positiv("C in F: ");
    u0 = eingabe("U0 in V: ");
    u  = eingabe("Zielspannung U in V: ");

    /* ln ist nur fuer Zahlen > 0 definiert, U0 = 0 waere Division durch 0 */
    if (ist_null(u0) || 1 - u / u0 <= 0) {
        printf("Diese Spannung wird beim Laden nie erreicht "
               "(U muss zwischen 0 und U0 liegen).\n");
        return;
    }

    tau = r * c;
    t = -tau * log(1 - u / u0);

    printf("tau = %g s\n", tau);
    printf("t = %.4g s\n", t);
}


/* ======================================================================
 * RL-Kreis: Schalter schliessen und Schalter oeffnen
 * ====================================================================== */

/*
 * paar4.c
 * Formelrechner - Paar 4: RL-Kreis, Schalter schliessen und Schalter oeffnen
 *
 * Man waehlt die gesuchte Groesse, gibt die anderen Werte ein,
 * und die Formel wird nach der gesuchten Groesse umgeformt.
 *
 * Einheiten: Strom in A, Spannung in V, Widerstand in Ohm, Induktivitaet in H, Zeit in s
 */

/* Fragt so lange nach, bis eine Zahl von 1 bis 4 eingegeben wird. */
static int p4_auswahl_lesen(void)
{
    int auswahl = 0;

    while (auswahl < 1 || auswahl > 4) {
        printf("Auswahl (1-4): ");
        if (scanf("%d", &auswahl) != 1 || auswahl < 1 || auswahl > 4) {
            printf("Ungueltige Auswahl, bitte nochmals.\n");
            auswahl = 0;
            while (getchar() != '\n');   /* falsche Eingabe verwerfen */
        }
    }
    return auswahl;
}

/* ---------- Formel 1: Schalter schliessen  I = U0/R * (1 - e^(-t/tau)) ---------- */

static void p4_rl_schalter_schliessen(void)
{
    double strom, spannung, widerstand, induktivitaet, zeit, tau;

    printf("\n=== RL-Kreis, Schalter schliessen (Strom steigt an) ===\n");
    printf("Formel: I = U0/R * (1 - e^(-t/tau)), tau = L/R\n");
    printf("Was ist gesucht?  1) Strom I   2) Spannung U0   3) Zeit t   4) Induktivitaet L\n");

    switch (p4_auswahl_lesen()) {
    case 1:
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        tau = induktivitaet / widerstand;
        strom = spannung / widerstand * (1 - exp(-zeit / tau));
        printf("Strom I = U0/R * (1 - e^(-t/tau)) = %g A\n", strom);
        break;

    case 2:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        tau = induktivitaet / widerstand;
        spannung = strom * widerstand / (1 - exp(-zeit / tau));
        printf("Spannung U0 = I * R / (1 - e^(-t/tau)) = %g V\n", spannung);
        break;

    case 3:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        tau = induktivitaet / widerstand;
        zeit = -tau * log(1 - strom * widerstand / spannung);
        printf("Zeit t = -tau * ln(1 - I*R/U0) = %g s\n", zeit);
        break;

    case 4:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        induktivitaet = -zeit * widerstand / log(1 - strom * widerstand / spannung);
        tau = induktivitaet / widerstand;
        printf("Induktivitaet L = -t * R / ln(1 - I*R/U0) = %g H\n", induktivitaet);
        break;
    }

    printf("Zeitkonstante tau = %g s, nach 5*tau = %g s ist der Vorgang abgeschlossen.\n",
           tau, 5 * tau);
}

/* ---------- Formel 2: Schalter oeffnen  I = U0/R * e^(-t/tau) ---------- */

static void p4_rl_schalter_oeffnen(void)
{
    double strom, spannung, widerstand, induktivitaet, zeit, tau;

    printf("\n=== RL-Kreis, Schalter oeffnen (Strom klingt ab) ===\n");
    printf("Formel: I = U0/R * e^(-t/tau), tau = L/R\n");
    printf("Was ist gesucht?  1) Strom I   2) Spannung U0   3) Zeit t   4) Induktivitaet L\n");

    switch (p4_auswahl_lesen()) {
    case 1:
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        tau = induktivitaet / widerstand;
        strom = spannung / widerstand * exp(-zeit / tau);
        printf("Strom I = U0/R * e^(-t/tau) = %g A\n", strom);
        break;

    case 2:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        tau = induktivitaet / widerstand;
        spannung = strom * widerstand * exp(zeit / tau);
        printf("Spannung U0 = I * R * e^(t/tau) = %g V\n", spannung);
        break;

    case 3:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Induktivitaet L in H: ");  scanf("%lf", &induktivitaet);
        tau = induktivitaet / widerstand;
        zeit = -tau * log(strom * widerstand / spannung);
        printf("Zeit t = -tau * ln(I*R/U0) = %g s\n", zeit);
        break;

    case 4:
        printf("Strom I in A: ");          scanf("%lf", &strom);
        printf("Spannung U0 in V: ");      scanf("%lf", &spannung);
        printf("Widerstand R in Ohm: ");   scanf("%lf", &widerstand);
        printf("Zeit t in s: ");           scanf("%lf", &zeit);
        induktivitaet = -zeit * widerstand / log(strom * widerstand / spannung);
        tau = induktivitaet / widerstand;
        printf("Induktivitaet L = -t * R / ln(I*R/U0) = %g H\n", induktivitaet);
        break;
    }

    printf("Zeitkonstante tau = %g s, nach 5*tau = %g s ist der Vorgang abgeschlossen.\n",
           tau, 5 * tau);
}


/* ======================================================================
 * Menue des ganzen Teams (einzige oeffentliche Funktion)
 * ====================================================================== */

/*
 * team_elektronik.c
 * Menue unseres Teams: ruft die Formeln der einzelnen Teammitglieder auf.
 * Jede Formel liegt weiterhin in ihrer eigenen Datei.
 */

void team_elektronik_start(void)
{
    int auswahl;

    do {
        printf("\n===== Formelrechner Elektronik =====\n");
        printf(" 1  Widerstaende (Parallelschaltung, Spannungsteiler, LED-Vorwiderstand)\n");
        printf(" 2  Leiterwiderstand\n");
        printf(" 3  Plattenkondensator\n");
        printf(" 4  Spule\n");
        printf(" 5  RC-Glied laden\n");
        printf(" 6  RC-Glied entladen\n");
        printf(" 7  RC-Glied: Zeit bis Spannung beim Laden\n");
        printf(" 8  RL-Kreis: Schalter schliessen\n");
        printf(" 9  RL-Kreis: Schalter oeffnen\n");
        printf(" 0  Zurueck\n");

        auswahl = eingabe_ganzzahl("Auswahl: ");

        switch (auswahl) {
            case 1: widerstand_menue();          break;
            case 2: leiterwiderstand();          break;
            case 3: plattenkondensator();        break;
            case 4: spule();                     break;
            case 5: rc_laden();                  break;
            case 6: rc_entladen();               break;
            case 7: rc_zeit_laden();             break;
            case 8: p4_rl_schalter_schliessen(); break;
            case 9: p4_rl_schalter_oeffnen();    break;
            case 0:                              break;
            default: printf("Ungueltige Auswahl, bitte nochmals.\n"); break;
        }
    } while (auswahl != 0);
}
