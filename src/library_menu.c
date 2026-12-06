#include <stdio.h>

#include "library_menu.h"
#include "catalog_menu.h"
#include "notes.h"
#include "bibliography.h"

void library_menu(void)
{
    int choice;

    do {
        printf("\n");
        printf("====================================\n");
        printf("         brother PowerTools         \n");
        printf("             Library Menu           \n");
        printf("====================================\n");
        printf("  1. Catalog\n");
        printf("  2. Bibliography\n");
        printf("  3. Research Notes\n");
        printf("  4. Back\n");
        printf("\n");
        printf("Select: ");

        if (scanf("%d", &choice) != 1) {
            int character;

            while ((character = getchar()) != '\n' &&
                   character != EOF) {
                /* discard invalid input */
            }

            choice = 0;
        } else {
            int character;

            while ((character = getchar()) != '\n' &&
                   character != EOF) {
                /* discard trailing input */
            }
        }

        switch (choice) {
        case 1:
            catalog_menu();
            break;

        case 2:
            bibliography_menu();
            break;

        case 3:
            notes_menu();
            break;

        case 4:
            break;

        default:
            printf("\nInvalid selection.\n");
            break;
        }

    } while (choice != 4);
}