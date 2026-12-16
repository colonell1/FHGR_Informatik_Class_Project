#include <stdio.h>
#include <stdbool.h>

#include "include/oiia_cat.h"
#include "include/norg_eQuiz.h"
#include "include/norg_gui.h"
#include "include/R_FARBDECODIERER.h"
#include "include/sofort_quiz.h"

void melanie_dog()
{

    printf(" / \\__\n");
    printf("(    @\\___\n");
    printf(" /         O\n");
    printf("/   (_____/\n");
    printf("/_____/   U\n");
    printf("\n");
    printf("   Hechel hechel! :)\n");

}

int main(void)
{
    bool programm_works = true;
    int input_var = 0;
    while (programm_works)
    {
        printf("--------------------------------------------\n");
        printf("Welcome the the School Supercomputer F H G R\n");
        printf("--------------------------------------------\n");

        printf("Was fuer eine Programm willst du:\n");
        printf("1: Elektizitaetsquiz (NORG)\n");
        printf("2: Farbdecodierer (Die Gefaehrten des Rings)\n");
        printf("3: (Sofort)\n");
        printf("4: Programm 4\n");
        printf("5: Programm 5\n");
        printf("6: Programm 6\n");
        printf("7: Programm 7\n");
        printf("8: Programm 8\n");
        printf("9: Programm 9\n");
        printf("10: Exit\n");
        printf("Input: ");
        scanf_s("%d", &input_var);

        getchar();

        switch (input_var)
        {
        case 1:
            eQuiz();
            break;

        case 2:
            rf_starten();
            break;

        case 3:
            infomartik_ubungTest();
            break;

        case 4:
            printf("Programm 4\n");
            break;

        case 5:
            printf("Programm 5\n");
            break;

        case 6:
            printf("Programm 6\n");
            break;

        case 7:
            printf("Programm 7\n");
            break;

        case 8:
            printf("Programm 8\n");
            break;

        case 9:
            printf("Programm 9\n");
            break;

        case 11:
            oiia_cat_run();
            break;

        case 10:
            printf("Exit: Goodbye\n");
            programm_works = false;
            break;

        case 22:
            melanie_dog();
            Sleep(2000);
            break;

        case 0:
            printf("Fehler\n");
            break;

        default:
            printf("Fehler\n");
            break;
        }
    }
    system("pause");
}
