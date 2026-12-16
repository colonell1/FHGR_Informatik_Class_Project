/* Math Time Game
 * Autoren: Tobias Engler(human ressource), Jeremy Heggli(mangment of managers), Alexander Scheible(head of produkt managment)
 * Version: 42.69.420 (final final last version finished V2.1 (only for prototyping)
 * Datum: 16.12.2026
 */

/*
    AGB:
   Mit Spielbeginn überträgst du uns freiwillig deine gesamte finanzielle Zukunft.
   Die ersten drei Sekunden Spielzeit sind selbstverständlich kostenlos.
   Danach beginnt automatisch dein lebenslanges Premium-Abonnement.
   Die monatlichen Kosten richten sich nach deinem aktuellen Kontostand.
   Eine Kündigung ist ausschliesslich am 30. Februar möglich.
   Deine Kreditkartendaten werden selbstverständlich sicher weiterverkauft.
   Mit jeder falschen Antwort erwirbst du ein weiteres Abonnement.
   Deine persönlichen Daten teilen wir nur mit unseren 48'392 Partnerunternehmen.
   Durch das Lesen dieser Zeile hast du bereits zugestimmt.
   Die Zustimmung kann innerhalb von minus 14 Tagen widerrufen werden.
   Für jede richtige Antwort erhältst du einen wertlosen Treuepunkt.
   Ab einer Million Treuepunkten erhältst du einen weiteren Treuepunkt.
   Der Rechtsweg ist ausgeschlossen, der Zahlungsweg jedoch jederzeit offen.
   Deine Seele dient als Sicherheit bei ausstehenden Zahlungen.
   Wir behalten uns vor, deine Grossmutter als Zahlungsmittel zu akzeptieren.
   Das Schliessen des Programms gilt als kostenpflichtige Zusatzleistung.
   Wer behauptet, diese AGB nicht gelesen zu haben, zahlt eine Bearbeitungsgebühr.
   Die Ablehnung dieser Bedingungen gilt automatisch als Zustimmung.
   Gerichtsstand ist ein bislang unentdeckter Planet im Andromedanebel.
   Vielen Dank für dein Vertrauen und insbesondere für dein Geld.
*/

#include "../include/math_time_game.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <windows.h>

// Spieleinstellungen
#define TIME_LIMIT_SECONDS 20
#define BUFFERSIZE 1000

#define MAX_NUM_COUNT 20
#define MAX_ADD_LEVEL 10
#define MAX_MUL_LEVEL 3
#define MAX_OP_CODE 3

#define SCORE_PER_NUMBER 20
#define SCORE_PER_ADD_LEVEL 12
#define SCORE_PER_MUL_LEVEL 25
#define SCORE_PER_OP 4

// Eine Zahl mit dem nachfolgenden Rechenzeichen
typedef enum
{
    plus = 1,
    minus = 2,
    mal = 3,
    durch = 4,
    leer = 0
} operator_t;

typedef struct
{
    operator_t op;
    float zahl;
} formula;

// Funktionsprototypen

/** Fragt einmal pro Programmstart nach den AGB. Nur y oder Y startet das Spiel. */
static int agbAkzeptiert(void);

/** Zeigt bei erneutem Joker-Versuch einen kurzen Schreibmaschineneffekt. */
static void niceTry(void);

/** Liefert die Sekunden seit Mitternacht oder -1 bei einem Lesefehler. */
static double getTime(void);

/** Initialisiert den Zufallsgenerator einmal beim Spielstart. */
static void sformel_init(void);

/**
 * Erzeugt eine Aufgabe in aufgabe. Der Punktestand bestimmt die Schwierigkeit.
 * Negative Punktestände werden wie 0 behandelt.
 */
static void formel_gen(int score, formula aufgabe[MAX_NUM_COUNT]);

/**
 * Schreibt die Formel in text. Der Operator leer markiert die letzte Zahl.
 * @return Textlänge oder -1 bei ungültiger Formel oder zu wenig Platz.
 */
static int tostring(const formula *aufgabe, char text[BUFFERSIZE]);

/**
 * Wertet die Formel mit Punkt vor Strich aus, ohne sie zu verändern.
 * @return Ergebnis oder 0 mit Fehlermeldung bei Division durch null.
 */
static float berechne(const formula *arr);

// Spielablauf

int math_time_game(void)
{
    int score = 0;
    int jokerVerfuegbar = 1;

    if (!agbAkzeptiert())
    {
        printf("Goodbye!\n");
        return EXIT_SUCCESS;
    }

    sformel_init();

    for (;;)
    {
        system("cls");
        printf("======================================\n");
        printf("           MATH TIME GAME\n");
        printf("======================================\n");

        formula aufgabe[MAX_NUM_COUNT];
        char text[BUFFERSIZE];
        formel_gen(score, aufgabe);
        if (tostring(aufgabe, text) < 0)
        {
            fprintf(stderr, "ERROR: Cannot format problem!\n");
            return EXIT_FAILURE;
        }
        float result = berechne(aufgabe);

        printf("\nYou have %d seconds to solve the problem!\n", TIME_LIMIT_SECONDS);
        printf("Current Score: %d\n", score);

        double startTime = getTime();
        if (startTime < 0)
        {
            fprintf(stderr, "ERROR: Time measurement failed!\n");
            return EXIT_FAILURE;
        }

        printf("%s = ", text);
        fflush(stdout);
        float answer;
        int input = scanf("%f", &answer);
        double endTime = getTime();
        if (endTime < 0)
        {
            fprintf(stderr, "ERROR: Time measurement failed!\n");
            return EXIT_FAILURE;
        }

        double elapsedTime = endTime - startTime;
        if (elapsedTime < 0)
        {
            elapsedTime += 86400; // Mitternacht während der Runde
        }
        printf("Your time: %.2f seconds\n", elapsedTime);

        int rechtzeitig = input == 1 && elapsedTime <= TIME_LIMIT_SECONDS;
        int gewonnen = rechtzeitig && answer == result;
        if (rechtzeitig && !gewonnen && jokerVerfuegbar && answer == 42)
        {
            printf("42! The answer to life, the universe and everything!\n");
            jokerVerfuegbar = 0;
            gewonnen = 1;
        }
        else if (input == 1 && !jokerVerfuegbar && answer == 42 && answer != result)
        {
            niceTry();
        }

        if (gewonnen)
        {
            score++;
            printf("Your Score: %d\n", score);
        }
        else
        {
            printf("Game Over!\n");
            if (elapsedTime > TIME_LIMIT_SECONDS)
            {
                printf("Time is up!\n");
            }
            printf("Correct answer: %.0f\n", result);
        }

        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }

        char again;
        if (gewonnen)
        {
            printf("\nNext level? (y/n): ");
            fflush(stdout);
            if (scanf(" %c", &again) == 1 && (again == 'y' || again == 'Y'))
            {
                continue;
            }
        }

        printf("\n======================================\n");
        printf("Final Score: %d\n", score);
        printf("Thank you for playing!\n");
        printf("\nPlay again? (y/n): ");
        fflush(stdout);
        if (scanf(" %c", &again) != 1 || (again != 'y' && again != 'Y'))
        {
            break;
        }
        score = 0;
        jokerVerfuegbar = 1;
    }
    system("cls");
    printf("\n======================================\n");
    printf("Goodbye!\n");
    printf("======================================\n");
    return EXIT_SUCCESS;
}

static int agbAkzeptiert(void)
{
    char antwort[32];
    printf("MATH TIME GAME\n");
    printf("You can read the AGB at the top of math_time_game.c.\n");
    printf("Do you accept the AGB? (y/n): ");
    fflush(stdout);

    if (!fgets(antwort, sizeof antwort, stdin))
    {
        return 0;
    }
    antwort[strcspn(antwort, "\r\n")] = '\0';
    return strcmp(antwort, "y") == 0 || strcmp(antwort, "Y") == 0;
}

static void niceTry(void)
{
    const char text[] = "Nice try! ;)";
    for (int i = 0; text[i] != '\0'; i++)
    {
        putchar(text[i]);
        fflush(stdout);
        Sleep(65);
    }
    putchar('\n');
}

// Zeitmessung

static double getTime(void)
{
    char time[100];
    int h, m, s, hs;

    FILE *cmd = _popen("echo %TIME%", "r");

    if (cmd == NULL)
    {
        printf("ERROR\n");
        return -1;
    }

    if (fgets(time, sizeof(time), cmd) == NULL)
    {
        _pclose(cmd);
        return -1;
    }

    _pclose(cmd);

    if (sscanf(time, "%d:%d:%d%*1[,.]%d",
               &h, &m, &s, &hs) != 4)
    {
        return -1;
    }

    return h * 3600 + m * 60 + s + hs / 100.0;
}

// Aufgabengenerator

static void sformel_init(void)
{
    srand((unsigned int)time(NULL));
}

static void formel_gen(int score, formula aufgabe[MAX_NUM_COUNT])
{
    if (score < 0)
    {
        score = 0;
    }

    int numCount = score / SCORE_PER_NUMBER + 2;
    if (numCount > MAX_NUM_COUNT)
    {
        numCount = MAX_NUM_COUNT;
    }

    int addLevel = score / SCORE_PER_ADD_LEVEL;
    if (addLevel > MAX_ADD_LEVEL)
    {
        addLevel = MAX_ADD_LEVEL;
    }

    int mulLevel = score / SCORE_PER_MUL_LEVEL;
    if (mulLevel > MAX_MUL_LEVEL)
    {
        mulLevel = MAX_MUL_LEVEL;
    }

    int maxOp = score / SCORE_PER_OP + 1;
    if (maxOp > MAX_OP_CODE)
    {
        maxOp = MAX_OP_CODE;
    }

    for (int i = 0; i < numCount - 1; i++)
    {
        aufgabe[i].op = (operator_t)(rand() % maxOp + 1);
    }
    aufgabe[numCount - 1].op = leer;

    for (int i = 0; i < numCount; i++)
    {
        operator_t links = (i > 0) ? aufgabe[i - 1].op : leer;
        operator_t rechts = aufgabe[i].op;
        int punktrechnung = links == mal || links == durch || rechts == mal || rechts == durch;
        int level = punktrechnung ? mulLevel : addLevel;
        int grenze = 10;
        for (int stelle = 0; stelle < level; stelle++)
        {
            grenze *= 10;
        }
        aufgabe[i].zahl = (float)(rand() % grenze);
    }
}

// Formatierung

static int tostring(const formula *aufgabe, char text[BUFFERSIZE])
{
    const char *zeichen[] = {[leer] = "", [plus] = " + ", [minus] = " - ", [mal] = "*", [durch] = "/"};
    int laenge = 0;

    for (int i = 0; i < MAX_NUM_COUNT; i++)
    {
        operator_t op = aufgabe[i].op;
        if (op < leer || op > durch)
        {
            break;
        }

        size_t platz = BUFFERSIZE - laenge;
        int geschrieben = snprintf(text + laenge, platz, "%g%s", aufgabe[i].zahl, zeichen[op]);
        if (geschrieben < 0 || (size_t)geschrieben >= platz)
        {
            break;
        }

        laenge += geschrieben;
        if (op == leer)
        {
            return laenge;
        }
    }

    text[0] = '\0';
    return -1;
}

// Berechnung

static float berechne(const formula *arr)
{
    formula temp[MAX_NUM_COUNT];
    int anzahl = 0;

    for (int i = 0; i < MAX_NUM_COUNT; i++)
    {
        temp[i] = arr[i];
        anzahl++;
        if (arr[i].op == leer)
        {
            break;
        }
    }

    // Produkte und Quotienten jeweils zu einer Zahl zusammenfassen.
    for (int i = 0; i < anzahl - 1; i++)
    {
        if (temp[i].op == mal || temp[i].op == durch)
        {
            if (temp[i].op == mal)
            {
                temp[i].zahl = temp[i].zahl * temp[i + 1].zahl;
            }
            else
            {
                if (temp[i + 1].zahl == 0.0f)
                {
                    printf("Fehler: Division durch 0!\n");
                    return 0.0f;
                }
                temp[i].zahl = temp[i].zahl / temp[i + 1].zahl;
            }

            temp[i].op = temp[i + 1].op;

            for (int j = i + 1; j < anzahl - 1; j++)
            {
                temp[j] = temp[j + 1];
            }
            anzahl--;
            i--; // Aktuellen Index erneut prüfen, falls direkt noch eine Punktrechnung folgt
        }
    }

    // Die übrigen Zahlen von links nach rechts addieren oder subtrahieren.
    float res = temp[0].zahl;
    for (int i = 0; i < anzahl - 1; i++)
    {
        if (temp[i].op == plus)
        {
            res += temp[i + 1].zahl;
        }
        else if (temp[i].op == minus)
        {
            res -= temp[i + 1].zahl;
        }
    }

    return res;
}
