#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ai_api.h"
#include "ai_history.h"
#include "ai_transcript.h"
#include "ai_transcript_transfer.h"
#include "text_wrap.h"

#define INPUT_SIZE 1024

static void show_help(void)
{
    printf("\nPowerTools AI Chat - Help\n");
    printf("----------------------------------------\n");
    printf("/help      Show this help screen\n");
    printf("/clear     Clear conversation context\n");
    printf("/transfer  Send transcript to Brother\n");
    printf("/quit      End conversation\n");
    printf("\n");
    printf("Your transcript is saved automatically.\n");
    printf("/clear does not erase the transcript.\n");
}


static int read_confirmation(void)
{
    int answer;
    int ch;

    printf("\nSend transcript to Brother? (y/n): ");
    fflush(stdout);

    answer = getchar();

    if (answer == EOF)
        return 0;

    if (answer != '\n' && answer != '\r') {
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }

    return answer == 'y' || answer == 'Y';
}


int ai_chat_run(void)
{
    AIHistory history = {0};
    AITranscript transcript = {0};

    char input[INPUT_SIZE];
    char *response = NULL;

    if (ai_api_initialize() != 0) {
        fprintf(stderr, "Could not initialize AI API.\n");
        return 1;
    }

    if (ai_history_init(&history) != 0) {
        fprintf(stderr, "Could not initialize conversation history.\n");
        ai_api_cleanup();
        return 1;
    }

    if (ai_transcript_start(&transcript) != 0) {
        fprintf(stderr, "Could not create conversation transcript.\n");
        ai_history_free(&history);
        ai_api_cleanup();
        return 1;
    }

    printf("\n");
    printf("========================================\n");
    printf("          PowerTools AI Chat\n");
    printf("========================================\n");
    show_help();

    while (1) {
        printf("\nYou: ");
        fflush(stdout);

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        input[strcspn(input, "\r\n")] = '\0';

        if (input[0] == '\0')
            continue;

        if (strcmp(input, "/quit") == 0)
            break;

        if (strcmp(input, "/help") == 0) {
            show_help();
            continue;
        }
        if (strcmp(input, "/clear") == 0) {
            if (ai_history_clear(&history) != 0) {
                fprintf(stderr, "Could not clear conversation history.\n");
                continue;
            }

            printf("\nConversation history cleared.\n");
            continue;
        }

        if (strcmp(input, "/transfer") == 0) {
            const char *filename =
                ai_transcript_filename(&transcript);

            if (filename == NULL) {
                fprintf(stderr, "Transcript filename unavailable.\n");
                continue;
            }

            if (!read_confirmation()) {
                printf("\nTransfer cancelled.\n");
                continue;
            }

            if (ai_transcript_transfer(filename) != 0) {
                printf("\nTranscript transfer was not completed.\n");
            } else {
                printf("\nTranscript transfer completed.\n");
            }

            continue;
        }

        printf("\nThinking...\n");

        if (ai_api_send(input,
                        ai_history_get(&history),
                        &response) != 0) {
            fprintf(stderr, "AI request failed. Please try again.\n");
            free(response);
            response = NULL;
            continue;
        }

        printf("\nAI:\n");
        if (text_wrap(stdout, response, 79) != 0)
        {
            fprintf(stderr, "Could not display AI response.\n");
            free(response);
            response = NULL;
            break;
        }
        printf("\n");

        if (ai_history_add_user(&history, input) != 0 ||
            ai_history_add_assistant(&history, response) != 0) {
            fprintf(stderr, "Could not update conversation history.\n");
            free(response);
            response = NULL;
            break;
        }

        if (ai_transcript_add_user(&transcript, input) != 0 ||
            ai_transcript_add_assistant(&transcript, response) != 0) {
            fprintf(stderr, "Could not update conversation transcript.\n");
            free(response);
            response = NULL;
            break;
        }

        free(response);
        response = NULL;
    }

    if (ai_transcript_finalize(&transcript) != 0) {
        fprintf(stderr,
                "Warning: Transcript could not be finalized cleanly.\n");
    } else {
        printf("\nConversation ended.\n");
        printf("Transcript saved at:\n%s\n",
               ai_transcript_filename(&transcript));

        if (read_confirmation()) {

            if (ai_transcript_transfer(
                    ai_transcript_filename(&transcript)) != 0) {
                printf("\nTranscript transfer was not completed.\n");
            } else {
                printf("\nTranscript transfer completed.\n");
            }
        } else {
            printf("\nTranscript retained for later use.\n");
        }
    }

    ai_history_free(&history);
    ai_api_cleanup();

    return 0;
}
