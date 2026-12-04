#include <stdio.h>
#include <stdlib.h>

#include "applications.h"
#include "transfer.h"
#include "recipe_search.h"

void applications_menu(void)
{
    int choice;

    while (1) {
        printf(
            "\n"
            "+---------------------------------------+\n"
            "|           brother PowerTools          |\n"
            "|              Applications             |\n"
            "+---------------------------------------+\n"
            "|  1. Transfer                           |\n"
            "|  2. Recipes                            |\n"
            "|  3. Return to Main Menu                |\n"
            "+---------------------------------------+\n"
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

        /* Consume the newline before calling other menus. */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
            /* discard remaining input */
        }

        switch (choice) {
            case 1:
                transfer_menu();
                break;

            case 2:
                recipe_search_menu();
                break;

            case 3:
                return;

            default:
                printf("Invalid option. Please try again.\n");
                break;
        }
    }
}