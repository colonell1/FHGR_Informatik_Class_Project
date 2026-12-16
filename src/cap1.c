#include "../include/common.h"
#include "../include/cap1.h"

int giona_func(void) {
    int wahl;
    do {
        printf("\n=== TEST KAPITEL 1 ===\n");
        printf("1. Mengenrechner ausfuehren\n");
        printf("0. Beenden\n");
        printf("Wahl: ");
        if (scanf("%d", &wahl) != 1) {
            while (getchar() != '\n');
            wahl = -1;
        }
        while (getchar() != '\n');

        if (wahl == 1) kapitel1_mengen();
        else if (wahl != 0) printf("Ungueltige Wahl.\n");
    } while (wahl != 0);

    return 0;
}

void kapitel1_mengen(void) {
    char domA[10], domB[10];
    int nA = 0, nB = 0;
    double A[20], B[20];
    int bestaetigung = 0;

    do {
        ausstieg_angefordert = 0;
        printf("\n--- EINGABE DER MENGENDATEN ---\n");
        printf("(Schreibe ");
        farbe(1); printf("quit"); farbe(0);
        printf(" jederzeit, um zum Menue zurueckzukehren)\n");

        // --- MENGE A ---
        printf("\nMenge A:\n");
        printf("Zu welcher Domaene gehoert sie? (N, Z, Q, R, I): ");
        lese_domaene_sicher(domA);
        if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }

        while (1) {
            printf("Wie viele Elemente hat sie? (max 20): ");
            nA = lese_ganzzahl_sicher(1, 20);
            if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }
            printf("Gib die %d Zahlen ein (durch Leerzeichen getrennt): ", nA);
            if (lese_array_sicher(A, nA)) break;
            if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }
            printf("Versuchen wir die Eingabe fuer Menge A erneut.\n\n");
        }

        // --- MENGE B ---
        printf("\nMenge B:\n");
        printf("Zu welcher Domaene gehoert sie? (N, Z, Q, R, I): ");
        lese_domaene_sicher(domB);
        if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }

        while (1) {
            printf("Wie viele Elemente hat sie? (max 20): ");
            nB = lese_ganzzahl_sicher(1, 20);
            if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }
            printf("Gib die %d Zahlen ein (durch Leerzeichen getrennt): ", nB);
            if (lese_array_sicher(B, nB)) break;
            if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }
            printf("Versuchen wir die Eingabe fuer Menge B erneut.\n\n");
        }

        // --- BESTAETIGUNG ---
        printf("\n=========================================\n");
        printf("EINGABE BESTAETIGEN:\n");
        printf("A (Domaene %s) = ", domA); drucke_menge(A, nA); printf("\n");
        printf("B (Domaene %s) = ", domB); drucke_menge(B, nB); printf("\n");
        printf("\nSind die Daten korrekt? (1 = Ja, 0 = Nein, ");
        farbe(1); printf("quit"); farbe(0);
        printf(" = Beenden): ");

        char wahl_best[10];
        lese_string_sicher(wahl_best);
        if (ausstieg_angefordert) { printf("\n>> Ausstieg angefordert. Rueckkehr zum Menue.\n"); return; }

        if (strcmp(wahl_best, "1") == 0) bestaetigung = 1;
        else if (strcmp(wahl_best, "0") == 0) bestaetigung = 0;
        else { printf("\nUngueltige Eingabe. Versuchen wir es erneut.\n"); bestaetigung = 0; }

        if (bestaetigung == 0) printf("\nVersuchen wir die Eingabe von Anfang an erneut...\n");
        printf("=========================================\n");
    } while (bestaetigung != 1);

    // --- ERGEBNISSE ---
    printf("\n>> ANALYSE UND ERGEBNISSE:\n");
    printf("1.3 ZAHLEN-MENGEN\n");
    printf("A = "); drucke_menge(A, nA); printf(" (Domaene %s)\n", domA);
    printf("B = "); drucke_menge(B, nB); printf(" (Domaene %s)\n", domB);
    printf("--------------------------------------------------\n");

    printf("1.1 TEILMENGE\n");
    int a_in_b = 1, b_in_a = 1;
    for (int i = 0; i < nA; i++) if (!enthaelt(B, nB, A[i])) a_in_b = 0;
    for (int i = 0; i < nB; i++) if (!enthaelt(A, nA, B[i])) b_in_a = 0;
    if (a_in_b && b_in_a) printf("A ⊆ B und B ⊆ A => A = B (Gleich)\n");
    else if (a_in_b) printf("A ⊂ B (Echte Teilmenge)\n");
    else if (b_in_a) printf("B ⊂ A (Echte Teilmenge)\n");
    else printf("Keine ist Teilmenge der anderen.\n");
    printf("--------------------------------------------------\n");

    printf("1.2 OPERATIONEN\n");
    double U[40]; int nU = 0;
    double I[20]; int nI = 0;
    double D[20]; int nD = 0;
    double DS[40]; int nDS = 0;
    for (int i = 0; i < nA; i++) U[nU++] = A[i];
    for (int i = 0; i < nB; i++) if (!enthaelt(A, nA, B[i])) U[nU++] = B[i];
    for (int i = 0; i < nA; i++) if (enthaelt(B, nB, A[i])) I[nI++] = A[i];
    for (int i = 0; i < nA; i++) if (!enthaelt(B, nB, A[i])) D[nD++] = A[i];
    for (int i = 0; i < nA; i++) if (!enthaelt(B, nB, A[i])) DS[nDS++] = A[i];
    for (int i = 0; i < nB; i++) if (!enthaelt(A, nA, B[i])) DS[nDS++] = B[i];

    printf("Vereinigung (A ∪ B): "); drucke_menge(U, nU); printf("\n");
    printf("Schnitt (A ∩ B): "); drucke_menge(I, nI); printf("\n");
    printf("Differenz (A \\ B): "); drucke_menge(D, nD); printf("\n");
    printf("Symmetrische Differenz (A Δ B): "); drucke_menge(DS, nDS); printf("\n");
    printf("--------------------------------------------------\n");

    printf("1.1.4 LEERE MENGE\n");
    if (nI == 0) printf("- A ∩ B = ∅ (Disjunkte Mengen)\n");
    if (nD == 0) printf("- A \\ B = ∅ (A ist Teilmenge von B)\n");
    if (nI > 0 && nD > 0) printf("- Kein fundamentales Ergebnis ist leer.\n");

    printf("\n1.1.2 ELEMENT-BEZIEHUNG\n");
    if (nA > 0) {
        printf("- Elemente von A: ");
        for (int i = 0; i < nA; i++) printf("%.4g ∈ A, ", A[i]);
        printf("\n");
    }
    printf("--------------------------------------------------\n");

    printf("1.4 KARTESISCHES PRODUKT (A × B)\n");
    printf("A × B = { ");
    if (nA == 0 || nB == 0) printf("∅");
    else for (int i = 0; i < nA; i++)
        for (int j = 0; j < nB; j++)
            printf("(%.4g, %.4g) ", A[i], B[j]);
    printf("}\n");
    printf("==================================================\n");
}