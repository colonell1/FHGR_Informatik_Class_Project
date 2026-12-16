#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include "../include/sofort_quiz.h"

static const Frage fragen[] = {
    {"Welches ist ein wichtiges Zahlensystem beim Programmieren?", "Oktal", "Binaer", "Beide", 'c'},
    {"Welches ist eine Hexadezimalzahl?", "143B4AF25G28", "01428C82D9F8R89", "010110001011101", 'a'},
    {"Aus wie vielen Ziffern besteht Binaer?", "1", "0", "2", 'c'},
    {"Easteregg: Was hat der Gion-Pol studiert?", "Informatiker", "Prozess und Anlagetechnik", "Mikrorobotik", 'b'},
    {"Warum CPU?", "Central Processing Unit", "Central Programming Use", "Central Programming Unit", 'a'},
    {"Warum EVA?", "Extern Valuable Attachment", "Eingabe Verarbeitung Ausgabe", "Externe Verarbeitungsanwendung", 'b'},
    {"Welche Prozessoren beinhalten die meisten CPU?", "CISC", "RISC", "DISC", 'a'},
    {"Welches ist die Dezimalzahl von E3?", "17", "18", "227", 'c'},
    {"Welches ist Maschinencode?", "0110010010", "E24F32", "189321023", 'a'},
    {"Meist verbreitete Programmiersprache?", "Python", "C", "C++", 'a'},

    {"Was ist ein Algorithmus?", "Vorschrift zur schrittweisen Loesung eines Problems", "Rezept zum Bausteinaufbau eines Problems", "Hilfe zur Verzweigung eines Problems", 'a'},
    {"Was ist kein Algorithmus Baustein?", "Parallelitaet", "Bedingung", "Inspektion", 'a'},
    {"Was ist gemeint? Ein Objekt zur Speicherung und Organisation von Daten.", "Algorithmus", "Datenstruktur", "Operator", 'b'},
    {"Was ist keine Datenstruktur?", "Stapelspeicher", "Operator", "Array", 'b'},
    {"Was kann von Nichtprogrammierer gelesen werden?", "Pseudocode", "Synonymcode", "Sequenzcode", 'a'},
    {"Wie kann ein Programm grafisch dargestellt werden?", "Flowchart", "Unterprogramm", "Sequenz", 'a'},
    {"Was ist eine Verzweigung im Flussdiagramm?", "NOR", "NAND", "OR", 'c'},
    {"Gibt es den Ruecksprung in einem Flussdiagramm?", "Ja", "Nein", "Nur als Ausnahme", 'a'},
    {"Was gibt es neben dem Flussdiagramm noch?", "Bausteindiagramm", "Struktogramm", "Sequenz", 'b'},
    {"Welches ist auch das Nassi-Shneiderman Diagramm?", "Flussdiagramm", "Struktogramm", "Algorithmus", 'b'},

    {"Was ist kein wichtiger Block beim Workflow?", "Editor", "Bibliothek", "Assembler", 'b'},
    {"Wo wird .s verwendet?", "Praeprozessor", "Compiler", "Linker", 'b'},
    {"Welches ist die richtige Reihenfolge?", "Editor - Praeprozessor - Prozessor - Compiler - Linker", "Editor - Compiler - Praeprozessor - Linker - Assembler", "Editor - Praeprozessor - Compiler - Assembler - Linker", 'c'},
    {"Als was wird der Editor gespeichert?", ".h", ".c", ".s", 'b'},
    {"Was macht der Praeprozessor?", "Ersetzt Kommentare durch Leerzeichen", "Uebersetzt in Maschinencode", "Wird mit .exe gespeichert", 'a'},
    {"Was macht der Compiler nicht?", "Quellcode wird optimiert", "Uebersetzung des Quellcodes in die Zielsprache", "Uebergabe von Quellcode an die CPU", 'c'},
    {"Was macht der Assembler?", "Uebersetzt den Assemblercode in Maschinensprache", "Uebersetzt Maschinensprache in den Assemblercode", "Keines von beiden", 'a'},
    {"Wofuer wird der Linker verwendet?", "Fuegt mehrere Programmmodule zu einem ausfuehrbaren Programm zusammen", "Stellt Programmbibliotheken zur Verfuegung", "Implementiert Programmbibliotheken", 'a'},
    {"Was ist keine Programmbibliothek?", "Stdio.h", "Time.h", "Sympy.h", 'c'},
    {"Wo wird korrekt kompiliert?", "Gcc Test.u -o Test", "Gcc Test.c -o Test.exe", "Keines", 'b'},

    {"Was ist keine Escape-Sequenz?", "\\\\()", "\\a", "\\b", 'a'},
    {"Was ist ein Datentyp?", "AND", "gcc", "Keines", 'c'},
    {"Was ist kein Datentyp?", "Float", "Short", "Keines", 'c'},
    {"Was ist ein Basic Data Type?", "Pointer", "Character", "Enum", 'b'},
    {"Welchen Datentyp gibt es nicht?", "Long double", "Short short int", "Unsigned char", 'b'},

    /* ---------- Verzweigungen & Schleifen (aus Word) ---------- */
    {"Will man je nach Bedingung verschiedene Codeabschnitte ausfuehren, verwendet man?", "For-Schleife", "While-Schleife", "If-Verzweigung", 'c'},
    {"Wann wird der else-Block ausgefuehrt?", "Wenn die if-Bedingung falsch ist.", "Wenn die if-Bedingung wahr ist.", "Bei jedem Schleifendurchlauf", 'a'},
    {"Wofuer wird switch-case verwendet?", "Um verschiedene moegliche Werte einer Variable zu ueberpruefen", "Um eine Schleife unendlich oft auszufuehren", "Um Variablen zu deklarieren", 'a'},
    {"Was bewirkt break innerhalb einer Schleife?", "Es startet die Schleife erneut.", "Es beendet die Schleife sofort.", "Es ueberspringt nur einen Durchlauf.", 'b'},
    {"Wie oft wird folgender Code ausgefuehrt?\nfor (int i = 0; i < 4; i++) {\n    printf(\"Hallo\\n\");\n}", "3-mal", "4-mal", "5-mal", 'b'},
    {"Wann wird eine while-Schleife verwendet?", "Solange die Bedingung wahr ist.", "Nur einmal.", "Solange die Bedingung falsch ist.", 'a'},
    {"Was ist das Besondere an einer do-while-Schleife?", "Sie wird nie ausgefuehrt, wenn die Bedingung falsch ist.", "Sie wird mindestens einmal ausgefuehrt.", "Sie kann keine Bedingung enthalten.", 'b'},
    {"Was passiert bei folgendem Code?\nwhile (1) {\n    printf(\"Hallo\\n\");\n}", "Die Schleife wird einmal ausgefuehrt.", "Die Schleife wird gar nicht ausgefuehrt.", "Die Schleife laeuft endlos.", 'c'},
    {"Was gibt dieser Code aus?\nfor (int i = 0; i < 5; i++) {\n    if (i > 2) {\n        printf(\"%d\\n\", i);\n    }\n}", "2, 3, 4", "3, 4", "1, 2, 3, 4", 'b'},
    {"Was gibt dieser Code aus?\nint i = 0;\nwhile (i < 5) {\n    i++;\n    if (i == 3) {\n        continue;\n    }\n    printf(\"%d \", i);\n}", "1 2 3 4 5", "1 2 4 5", "0 1 2 4", 'b'},

    /* ---------- Funktionen (aus Word) ---------- */
    {"Welche Aussage ueber den Rueckgabetyp void ist richtig?", "Die Funktion gibt immer den Wert 0 zurueck.", "Die Funktion hat keinen Rueckgabewert.", "Die Funktion darf keine Parameter haben.", 'b'},
    {"Welche Aussage ueber Funktionsparameter in C ist richtig?", "Alle Parameter muessen denselben Datentyp haben.", "Bei der Wertuebergabe erhaelt die Funktion eine Kopie des Arguments.", "Jede Funktion muss mindestens einen Parameter besitzen.", 'b'},
    {"Eine Funktion kann eine lokale Variable einer anderen Funktion direkt ueber ihren Namen veraendern, wenn beide Funktionen in derselben Datei stehen.", "Richtig", "Falsch", "Weder noch", 'b'},
    {"Was ist bei dieser Funktionsdefinition problematisch?\nint calculate(int a, int b) {\n    int result = a + b;\n}", "Die Funktion hat zu viele Parameter.", "Die Funktion gibt keinen int-Wert zurueck.", "Die Variable result darf nicht lokal sein.", 'b'},
    {"Welche Aussage ueber globale und lokale Variablen in C ist richtig?", "Eine globale Variable kann nur innerhalb von main() verwendet werden.", "Eine lokale Variable ist grundsaetzlich nur innerhalb ihres Gueltigkeitsbereichs sichtbar.", "Eine lokale Variable behaelt ihren Wert automatisch zwischen Funktionsaufrufen.", 'b'},
    {"Was gibt dieses Programm aus?\nvoid counter(void) {\n    static int x = 0;\n    x++;\n    printf(\"%d \", x);\n}\nint main(void) {\n    counter();\n    counter();\n    counter();\n    return 0;\n}", "1 1 1", "1 2 3", "0 1 2", 'b'},
    {"Welche Ausgabe erzeugt der Code?\nvoid increase(int *p) {\n    (*p)++;\n}\nint main(void) {\n    int x = 10;\n    increase(&x);\n    printf(\"%d\", x);\n    return 0;\n}", "10", "11", "1", 'b'},
    {"Was versteht man unter einer Funktion in C?", "Einen wiederverwendbaren Programmblock, der eine bestimmte Aufgabe erfuellt.", "Eine Variable, die Zahlen speichert.", "Einen Befehl, der das Programm beendet.", 'a'},
    {"Wie wird eine Funktion in C aufgerufen?", "Mit start funktion;", "Mit dem Funktionsnamen und runden Klammern, z.B. calculate();", "Mit #include calculate;", 'b'},
    {"Was bedeutet return 5; in einer Funktion mit Rueckgabetyp int?", "Die Funktion wird fuenfmal ausgefuehrt.", "Die Funktion gibt den Wert 5 zurueck.", "Die Funktion wartet fuenf Sekunden.", 'b'},

    /* ---------- Strings (neu) ---------- */
    {"Womit endet jeder String in C?", "Mit '\\0' (Nullterminator)", "Mit '\\n' (Zeilenumbruch)", "Mit ' ' (Leerzeichen)", 'a'},
    {"Wie viele Bytes belegt char text[] = \"Hallo\"; im Speicher?", "5 Bytes", "6 Bytes", "4 Bytes", 'b'},
    {"Wie vergleicht man den Inhalt zweier Strings in C korrekt?", "s1 == s2", "strcmp(s1, s2) == 0", "s1 = s2", 'b'},

    /* ---------- Arrays (neu) ---------- */
    {"Welchen Index hat das erste Element eines Arrays in C?", "1", "0", "-1", 'b'},
    {"Gegeben ist int zahlen[5]; Welcher Zugriff liegt ausserhalb des Arrays?", "zahlen[0]", "zahlen[4]", "zahlen[5]", 'c'},
    {"Was gibt dieser Code aus?\nint a[] = {2, 4, 6, 8};\nprintf(\"%d\", a[1] + a[3]);", "12", "10", "6", 'a'},

    /* ---------- Pointer (neu) ---------- */
    {"Was speichert ein Pointer?", "Einen Wert ohne Datentyp", "Die Speicheradresse einer anderen Variable", "Den Namen einer Variable", 'b'},
    {"Was gibt dieser Code aus?\nint x = 5;\nint *p = &x;\nprintf(\"%d\", *p);", "5", "Die Adresse von x", "Einen Fehler", 'a'},
    {"Welcher Ausdruck ist bei einem Array a gleichbedeutend mit *(a + 1)?", "a[0]", "a[2]", "a[1]", 'c'}
};

static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
        /* Verwirft alle verbleibenden Zeichen bis zum Zeilenumbruch */
    }
}

static int stelle_frage(const Frage *f)
{
    char eingabeUser;

    printf("\n%s\n", f->text);
    printf("a) %s\nb) %s\nc) %s\n", f->a, f->b, f->c);

    while (1) {
        printf("Deine Antwort (a/b/c oder q zum Abbrechen): ");

        if (scanf(" %c", &eingabeUser) != 1) {
            clearerr(stdin);
            return -1;
        }

        clear_input_buffer();
        eingabeUser = tolower((unsigned char)eingabeUser);

        if (eingabeUser == 'q') {
            return -1;
        }
        if (eingabeUser == 'a' || eingabeUser == 'b' || eingabeUser == 'c') {
            return eingabeUser == f->richtig;   // 1 = richtig, 0 = falsch
        }

        printf("Ungueltige Eingabe. Bitte nur a, b, c oder q eingeben.\n");
    }
}

void infomartik_ubungTest(void)
{
    int anzahl = sizeof(fragen) / sizeof(fragen[0]);
    int benutzt[sizeof(fragen) / sizeof(fragen[0])] = {0};
    int punkte = 0;

    srand((unsigned int)time(NULL));

    for (int runde = 0; runde < 10; runde++) {
        int i;
        do {
            i = rand() % anzahl;
        } while (benutzt[i]);
        benutzt[i] = 1;

        printf("\nFrage %d:", runde + 1);

        int ergebnis = stelle_frage(&fragen[i]);
        if (ergebnis == -1) {
            printf("\nQuiz abgebrochen.\n");
            return;
        } else if (ergebnis == 1) {
            printf("Richtig!\n");
            punkte++;                 // nur bei richtig erhoehen
        } else {
            printf("Falsch!\n");      // bei falsch passiert am Zaehler nichts
        }
    }

    printf("\nDu hast %d von 10 Punkten.\n", punkte);
}
