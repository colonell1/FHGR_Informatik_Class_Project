#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <windows.h>

#include "../include/norg_gui.h"

static void print_menu(void)
{
    puts("\n=== Elektronik-Aufgaben ===");
    puts("1. Grundlagen und Widerstaende");
    puts("2. Ladung und Kondensatoren");
    puts("3. Dioden und Schaltungen");
    puts("0. Programm beenden");
    printf("Themenbereich auswaehlen: ");
}

int eQuiz(void)
{
    char input[32];

    for (;;) {
        char *end;
        long selection;

        print_menu();
        if (fgets(input, sizeof(input), stdin) == NULL) {
            return 0;
        }

        selection = strtol(input, &end, 10);
        while (*end != '\0' && isspace((unsigned char)*end)) {
            ++end;
        }
        if (end == input || *end != '\0') {
            puts("Bitte eine Zahl aus dem Menue eingeben.");
            continue;
        }
        if (selection == 0) {
            return 0;
        }
        if (selection < 1 || selection > 3) {
            puts("Ungueltige Auswahl. Bitte 0 bis 3 eingeben.");
            continue;
        }

        if (!show_task_gui((int)selection - 1)) {
            puts("Das Aufgabenfenster konnte nicht geoeffnet werden.");
        }
    }
}
