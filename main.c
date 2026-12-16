#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <windows.h>
#include <shellapi.h>

#include "include/oiia_cat.h"
#include "include/norg_eQuiz.h"
#include "include/norg_gui.h"
#include "include/R_FARBDECODIERER.h"
#include "include/sofort_quiz.h"
#include "include/zahlenumwandler.h"
#include "include/team_elektronik.h"
#include "include/formelsammlung.h"
#include "include/cap1.h"
#include "include/math_time_game.h"
#include "include/Unit_Converter.h"
#include "include/studienplaner.h"

static void clear_input_buffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
        /* Verwirft alle verbleibenden Zeichen bis zum Zeilenumbruch */
    }
}

void melanie_dog(void)
{
    printf(" / \\__\n");
    printf("(    @\\___\n");
    printf(" /         O\n");
    printf("/   (_____/\n");
    printf("/_____/   U\n");
    printf("\n");
    printf("   Hechel hechel! :)\n");
}

void melanie_cube(void)
{

    printf("        ////////////////\n");
    printf("      //  . .. .     ///\n");
    printf("    //     . .     // //\n");
    printf("  //      .      //   //\n");
    printf("///////////////// ..  //\n");
    printf("//    :::     // :  : //\n");
    printf("//  ::   ::   //   :  //\n");
    printf("//  ::  ::    //   :  //\n");
    printf("//     ::     //   .  //\n");
    printf("//     ::     //    //\n");
    printf("//            //  //\n");
    printf("//     ::     ////\n");
    printf("////////////////\n");

    return 0;
}

int main(void)
{
    bool programm_works = true;
    int input_var = 0;

    while (programm_works)
    {
        printf("--------------------------------------------\n");
        printf("Welcome to the School Supercomputer F H G R\n");
        printf("--------------------------------------------\n");

        printf("Was fuer ein Programm willst du:\n");
        printf("1: Elektrizitaetsquiz (NORG)\n");
        printf("2: Farbdecodierer (Die Gefaehrten des Rings)\n");
        printf("3: Informatik Quiz (Sofort)\n");
        printf("4: Zahlenumwandler (Zahlenumwandler)\n");
        printf("5: Formelsammlung (FBK)\n");
        printf("6: Formeln loesen Elektronik (Giftzwerge, Valeria, Maelle, Lea, Dennise)\n");
        printf("7: Mengen (GIR)\n");
        printf("8: Mathe Game (TJA)\n");
        printf("9: Unit Converter (Cyril)\n");
        printf("10: Studienplan (Leo, Ignazio, Simon)\n");
        printf("11: Exit\n");
        printf("--------------------------------------------\n");
        printf("Input: ");

        int scan_result = scanf_s("%d", &input_var);

        if (scan_result == EOF)
        {
            clearerr(stdin);
            printf("\nEingabe abgebrochen.\n");
            continue;
        }

        clear_input_buffer();

        if (scan_result != 1)
        {
            printf("Fehler: Bitte eine gueltige Zahl eingeben.\n");
            continue;
        }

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
            zahlenumwandler_menu();
            break;

        case 5:
            formelsammlung();
            break;

        case 6:
            team_elektronik_start();
            break;

        case 7:
            giona_func();
            break;

        case 8:
            math_time_game();
            break;

        case 9:
            unit_converter();
            break;

        case 10:
            studienplaner_starten();
            break;

        case 11:
            printf("Exit: Goodbye\n");
            programm_works = false;
            break;

        case 12:
            oiia_cat_run();
            break;

        case 22:
            melanie_dog();
            Sleep(2000);
            break;

        case 111:
            melanie_cube();
            Sleep(2000);
            break;

        case 661:
            ShellExecuteA(NULL, "open", "https://youtu.be/dQw4w9WgXcQ?si=sWSJRfaBOcQ0P6ch", NULL, NULL, SW_SHOWNORMAL);
            break;

        default:
            printf("Fehler\n");
            break;
        }
    }

    system("pause");
    return 0;
}
