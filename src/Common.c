#include <ctype.h>
#include <windows.h>
#include "../include/common.h"

int ausstieg_angefordert = 0;

// =========================================================
// WINDOWS-NATIVE FARBVERWALTUNG
// =========================================================
void farbe(int code) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (code == 1)
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_INTENSITY);
    else
        SetConsoleTextAttribute(h, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

// =========================================================
// QUIT + SICHERE STRING-EINGABE
// =========================================================
int ist_quit(const char *s) {
    return (strcmp(s, "quit") == 0 || strcmp(s, "QUIT") == 0 || strcmp(s, "Quit") == 0);
}

void lese_string_sicher(char *buffer) {
    scanf("%s", buffer);
    if (ist_quit(buffer)) ausstieg_angefordert = 1;
}

// =========================================================
// DOMAENE (N/Z/Q/R/I)
// =========================================================
void lese_domaene_sicher(char *buffer) {
    int gueltig = 0;
    while (!gueltig) {
        lese_string_sicher(buffer);
        if (ausstieg_angefordert) return;
        for (int i = 0; buffer[i]; i++) buffer[i] = toupper(buffer[i]);
        if (strcmp(buffer,"N")==0 || strcmp(buffer,"Z")==0 ||
            strcmp(buffer,"Q")==0 || strcmp(buffer,"R")==0 ||
            strcmp(buffer,"I")==0) gueltig = 1;
        else {
            printf("Fehler: Ungueltige Domaene. Gib N, Z, Q, R oder I ein (oder ");
            farbe(1); printf("quit"); farbe(0); printf("): ");
        }
    }
}

// =========================================================
// GANZZAHL SICHER
// =========================================================
int lese_ganzzahl_sicher(int min, int max) {
    char buffer[50];
    while (1) {
        lese_string_sicher(buffer);
        if (ausstieg_angefordert) return 0;
        char *endptr;
        long val = strtol(buffer, &endptr, 10);
        if (*endptr == '\0' && val >= min && val <= max) return (int)val;
        printf("Fehler: Gib eine ganze Zahl zwischen %d und %d ein (oder ", min, max);
        farbe(1); printf("quit"); farbe(0); printf("): ");
    }
}

// =========================================================
// ARRAY SICHER (N Zahlen, Leerzeichen-getrennt)
// =========================================================
int lese_array_sicher(double arr[], int n) {
    char line[256];
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
    if (fgets(line, sizeof(line), stdin) == NULL) return 0;
    line[strcspn(line, "\n")] = 0;

    if (ist_quit(line)) { ausstieg_angefordert = 1; return 0; }

    char *token = strtok(line, " \t");
    int count = 0;
    while (token != NULL) {
        if (ist_quit(token)) { ausstieg_angefordert = 1; return 0; }
        if (count >= n) {
            printf("\nFEHLER: Du hast MEHR als %d Zahlen eingegeben.\n", n);
            return 0;
        }
        char *endptr;
        for (int i = 0; token[i]; i++) if (token[i] == ',') token[i] = '.';
        double val = strtod(token, &endptr);
        if (*endptr != '\0') {
            printf("\nFEHLER: '%s' ist keine gueltige Zahl.\n", token);
            return 0;
        }
        arr[count++] = val;
        token = strtok(NULL, " \t");
    }
    if (count < n) {
        printf("\nFEHLER: Du hast %d Elemente angegeben, aber nur %d eingegeben.\n", n, count);
        return 0;
    }
    return 1;
}

// =========================================================
// MENGEN-UTILITIES
// =========================================================
int enthaelt(double arr[], int n, double val) {
    for (int i = 0; i < n; i++)
        if (fabs(arr[i] - val) < 0.00001) return 1;
    return 0;
}

void drucke_menge(double arr[], int n) {
    if (n == 0) { printf("∅"); return; }
    printf("{ ");
    for (int i = 0; i < n; i++) printf("%.4g ", arr[i]);
    printf("}");
}