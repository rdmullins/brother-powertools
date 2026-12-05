#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

#include "games.h"
#include "quiz_menu.h"
#include "game_2048.h"
#include "menu.h"

    void star_trek_pause(void) {
        fd_set input;
        struct timeval timeout;
        int c;

        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);

        timeout.tv_sec=0;
        timeout.tv_usec=0;

        if (select(STDIN_FILENO + 1, &input, NULL, NULL, &timeout) > 0) {
            while ((c = getchar()) != '\n' && c != EOF) {
                // Consume the input until newline or EOF
            }                
        }
        getchar();
        }

void game_menu(void)
{
    int choice;

    while (1) {
        printf(
            "\n"
            "==========================================\n"
            "            brother PowerTools             \n"
            "                  Games\n"
            "==========================================\n"
            "  1. Adventure\n"
            "  2. Star Trek\n"
            "  3. Hunt the Wumpus\n"
            "  4. Oregon Trail\n"
            "  5. Zork\n"
            "  6. Quiz\n"
            "  7. Textle\n"
            "  8. Dopewars\n"
            "  9. 2048\n"
            " 10. Return to Main Menu\n"
            "==========================================\n"
            "\n"
            "Enter your choice: "
        );

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input.\n");

            int c;
            while ((c = getchar()) != '\n' && c != EOF) {
                /* discard invalid input */
            }

            continue;
        }

        switch (choice) {
            case 1:
                printf("-   -_,  |\\                      ,                    \n");
                printf("( ~/||    \\\\  ;                 ||\n");                       
                printf("( / ||   / \\\\ \\\\/\\  _-_  \\\\/\\\\ =||= \\\\ \\\\ ,._-_  _-_  \n");
                printf("\\/==||  || || || | || \\\\ || ||  ||  || ||  ||   || \\\\ \n"); 
                printf("/_ _||  || || || | ||/   || ||  ||  || ||  ||   ||/   \n");
                printf("(  - \\\\,  \\\\/  \\\\/  \\\\,/  \\\\ \\\\  \\\\, \\\\/\\\\  \\\\,  \\\\,/\n");  
                system("adventure");
                break;

            case 2:
                printf ("  __________________          __\n");
                printf ("  \\_____NCC-1701___|)____.---'--'---.____\n");
                printf ("               ||    \\----.________.----/\n");
                printf ("               ||     / /    '--'\n");
                printf ("               ||    / /\n");
                printf ("             __||___/ /_\n");
                printf ("            |___         \\\(>\n");
                printf ("                '--------'\n");
                printf ("\n");
                printf("  .dBBBBP dBBBBBBP dBBBBBb   dBBBBBb        dBBBBBBP dBBBBBb    dBBBP  dBP dBP\n");
                printf("  BP                    BB       dBP                     dBP          d8P.dBP \n");
                printf("  `BBBBb   dBP      dBP BB   dBBBBK          dBP     dBBBBK   dBBP   dBBBBP   \n");
                printf("     dBP  dBP      dBP  BB  dBP  BB         dBP     dBP  BB  dBP    dBP BB    \n");
                printf("dBBBBP'  dBP      dBBBBBBB dBP  dB'        dBP     dBP  dB' dBBBBP dBP dBP\n");
                
                int c;

                /* Clear the leftover newline from scanf */
                while ((c = getchar()) != '\n' && c != EOF) {
                    /* discard */
                }

                printf("\nPress ENTER to launch Star Trek...");
                fflush(stdout);

                /* Wait for the user's Enter */
                getchar();

                /* Launch the game */
                system("$HOME/.local/bin/trek"); 
                break;

            case 3:
                printf("  _  _          _     _   _         __      __                       \n");
                printf(" | || |_  _ _ _| |_  | |_| |_  ___  \\ \\    / /  _ _ __  _ __ _  _ ___\n");
                printf(" | __ | || | ' \\  _| |  _| ' \\/ -_)  \\ \\/\\/ / || | '  \\| '_ \\ || (_-<\n");
                printf(" |_||_|\\_,_|_||_\\__|  \\__|_||_\\___|   \\_/\\_/ \\_,_|_|_|_| .__/\\_,_/__/\n");
                printf("                                                       |_|           \n");
            
                system("wump");
                break;

            case 4:

                printf(" _____  ____  ____  ___  _____  _  _    ____  ____    __    ____  __   \n");
                printf("(  _  )(  _ \\( ___)/ __)(  _  )( \\( )  (_  _)(  _ \\  /__\\  (_  _)(  )  \n");
                printf(" )(_)(  )   / )__)( (_-. )(_)(  )  (     )(   )   / /(__)\\  _)(_  )(__ \n");
                printf("(_____)(_)\\_)(____)\\___/(_____)(_)\\_)   (__) (_)\\_)(__)(__)(____)(____)\n");

                system("$HOME/.local/bin/oregon-local");
                break;

            case 5:
                printf("     /\\  \\         /\\  \\         /\\  \\         /\\__\\\n");    
                printf("     \\:\\  \\       /::\\  \\       /::\\  \\       /:/  /\n");    
                printf("      \\:\\  \\     /:/\\:\\  \\     /:/\\:\\  \\     /:/__/\n");     
                printf("       \\:\\  \\   /:/  \\:\\  \\   /::\\~\\:\\  \\   /::\\__\\____ \n");
                printf(" _______\\:\\__\\ /:/__/ \\:\\__\\ /:/\\:\\ \\:\\__\\ /:/\\:::::\\__\\\n");
                printf("\\:::::::::/__/ \\:\\  \\ /:/  / \\/_|::\\/:/  / \\/_|:|~~|~   \n");
                printf("  \\:\\~~\\~~      \\:\\  /:/  /     |:|::/  /     |:|  |    \n");
                printf("   \\:\\  \\        \\:\\/:/  /      |:|\\/__/      |:|  |    \n");
                printf("    \\:\\__\\        \\::/  /       |:|  |        |:|  |    \n");
                printf("     \\/__/         \\/__/         \\|__|         \\|__|    \n");

                int d;

                /* Clear the leftover newline from scanf */
                while ((d = getchar()) != '\n' && d != EOF) {
                    /* discard */
                }

                printf("\nPress ENTER to launch Zork...");
                fflush(stdout);

                /* Wait for the user's Enter */
                getchar();

                /* Launch the game */
                system("/usr/games/dfrotz $HOME/Zork/Zork1.dat");
                break;

            case 6:
                printf("    ,o888888o.     8 8888      88  8 8888  8888888888',8888' \n");
                printf(" . 8888     `88.   8 8888      88  8 8888         ,8',8888'  \n");
                printf(",8 8888       `8b  8 8888      88  8 8888        ,8',8888'   \n");
                printf("88 8888        `8b 8 8888      88  8 8888       ,8',8888'    \n");
                printf("88 8888         88 8 8888      88  8 8888      ,8',8888'     \n");
                printf("88 8888     `8. 88 8 8888      88  8 8888     ,8',8888'      \n");
                printf("88 8888      `8,8P 8 8888      88  8 8888    ,8',8888'       \n");
                printf("`8 8888       ;8P  ` 8888     ,8P  8 8888   ,8',8888'        \n");
                printf(" ` 8888     ,88'8.   8888   ,d8P   8 8888  ,8',8888'         \n");
                printf("    `8888888P'  `8.   `Y88888P'    8 8888 ,8',8888888888888  \n");
                
                int q;

                /* Clear the leftover newline from scanf */
                while ((q = getchar()) != '\n' && q != EOF) {
                    /* discard */
                }

                printf("\nPress ENTER to launch Quiz...");
                fflush(stdout);

                /* Wait for the user's Enter */
                getchar();

                /* Launch the game */

                quiz_menu();
                break;

            case 7:
                printf(" ___ ___ ___ ___ ___ ___\n\n");
                printf(" _T_ ___ ___ _T_ ___ ___\n\n");
                printf(" _T_ ___ _X_ _T_ ___ ___\n\n");
                printf(" _T_ ___ _X_ _T_ _L_ ___\n\n");
                printf(" _T_ _E_ _X_ _T_ _L_ _E_\n\n");

                int t;

                /* Clear the leftover newline from scanf */
                while ((t = getchar()) != '\n' && t != EOF) {
                    /* discard */
                }

                printf("\nPress ENTER to launch Textle...");
                fflush(stdout);

                /* Wait for the user's Enter */
                getchar();

                /* Launch the game */

                system("cd /home/roger/textle && ./textle");
                break;

            case 8:
                printf("________                       __      __                      \n");
                printf("\\______ \\   ____ ______   ____/  \\    /  \\_____ _______  ______\n");
                printf("|     |  \\ /  _ \\\\____ \\_/ __ \\   \\/\\/   /\\__  \\\\_  __ \\/  ___/\n");
                printf("|     `   (  <_> )  |_> >  ___/\\        /  / __ \\|  | \\/\\___ \\ \n");
                printf("/_______  /\\____/|   __/ \\___  >\\__/\\  /  (____  /__|  /____  >\n");
                printf("        \\/       |__|        \\/      \\/        \\/           \\/\n"); 
                system("cd /home/roger/src/dopewars && ./src/dopewars -T -f /tmp/dopewars.sco");
                break;

            case 9:
                printf(" .----------------.  .----------------.  .----------------.  .---------------. \n");
                printf("| .--------------. || .--------------. || .--------------. || .-------------. |\n");
                printf("| |    _____     | || |     ____     | || |   _    _     | || |     ____     ||\n");
                printf("| |   / ___ `.   | || |   .'    '.   | || |  | |  | |    | || |   .' __ '.   ||\n");
                printf("| |  |_/___) |   | || |  |  .--.  |  | || |  | |__| |_   | || |   | (__) |   ||\n");
                printf("| |   .'____.'   | || |  | |    | |  | || |  |____   _|  | || |   .`____'.   ||\n");
                printf("| |  / /____     | || |  |  `--'  |  | || |      _| |_   | || |  | (____) |  ||\n");
                printf("| |  |_______|   | || |   '.____.'   | || |     |_____|  | || |  `.______.'  ||\n");
                printf("| |              | || |              | || |              | || |              ||\n");
                printf("| '--------------' || '--------------' || '--------------' || '--------------'|\n");
                printf(" '----------------'  '----------------'  '----------------'  '---------------' \n");

                int x;

                /* Clear the leftover newline from scanf */
                while ((x = getchar()) != '\n' && x != EOF) {
                    /* discard */
                }

                printf("\nPress ENTER to launch 2048...");
                fflush(stdout);

                /* Wait for the user's Enter */
                getchar();

                /* Launch the game */

                game_2048();
                break;

            case 10:
                return;

            default:
                printf("Invalid option. Please try again.\n");
                break;
        }
    }
}
