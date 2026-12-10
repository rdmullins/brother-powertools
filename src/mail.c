#include <stdio.h>
#include <stdlib.h>

#include "mail_browser.h"
#include "mail.h"
#include "send_attachment.h"
#include "mail_compose.h"
#include "mail_drafts.h"

void mail_menu(void)
{
    int choice;

    while (1) {
        printf(
            "\n"
            "========================================\n"
            "          brother PowerTools            \n"
            "                 Email                  \n"
            "========================================\n"
            "  1. Check Email                        \n"
            "  2. Compose Email                      \n"
            "  3. Send Attachment                    \n"
            "  4. Drafts                             \n"
            "  5. Exit                               \n"
            "========================================\n"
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
                system(
                    "/usr/bin/mh/inc "
                    "-host pop.gmail.com "
                    "-user rogermullins.writer@gmail.com "
                    "-port pop3s "
                    "-initialtls "
                    "-sasl "
                    "-saslmech xoauth2 "
                    "-authservice gmail"
                );
                mail_browser();
                break;

            case 2:
                mail_compose();
                break;

            case 3:
                send_attachment();
                break;

            case 4:
                mail_drafts_menu();
                break;

            case 5:
                return;

            default:
                printf("Invalid option. Please try again.\n");
                break;
        }
    }
}
