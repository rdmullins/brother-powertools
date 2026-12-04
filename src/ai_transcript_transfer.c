#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ai_transcript_transfer.h"
#include "transfer.h"

#define PREFIX_BUFFER_SIZE 512
#define INPUT_BUFFER_SIZE 64

static int get_max_size(size_t *max_size)
{
    char input[INPUT_BUFFER_SIZE];
    char *end;
    unsigned long value;

    printf("\nHow much free PowerNote memory is available? ");

    if (fgets(input, sizeof(input), stdin) == NULL)
        return -1;

    value = strtoul(input, &end, 10);

    if (end == input || value == 0)
        return -1;

    while (*end == ' ' || *end == '\t')
        end++;

    if (*end != '\n' && *end != '\0')
        return -1;

    *max_size = (size_t)value;
    return 0;
}

int ai_transcript_transfer(const char *filename)
{
    char prefix[PREFIX_BUFFER_SIZE];
    char part_filename[PREFIX_BUFFER_SIZE + 32];
    const char *extension;
    size_t max_size;
    int parts;
    int current_part;
    int result = -1;

    if (filename == NULL || filename[0] == '\0')
        return -1;

    if (get_max_size(&max_size) != 0) {
        printf("Invalid memory size.\n");
        return -1;
    }

    if (snprintf(prefix, sizeof(prefix), "%s", filename)
        >= (int)sizeof(prefix)) {
        printf("Transcript filename is too long.\n");
        return -1;
    }

    extension = strrchr(prefix, '.');

    if (extension != NULL && strcmp(extension, ".txt") == 0)
        ((char *)extension)[0] = '\0';

    if (strlen(prefix) + 6 >= sizeof(prefix)) {
        printf("Transcript filename is too long.\n");
        return -1;
    }

    strcat(prefix, "-part");

    parts = split_file(filename, prefix, max_size);

    if (parts <= 0) {
        printf("Unable to split transcript for transfer.\n");
        return -1;
    }

    printf("\nTranscript divided into %d part(s).\n", parts);

    for (current_part = 1; current_part <= parts; current_part++) {
        int written = snprintf(part_filename, sizeof(part_filename),
                               "%s_%02d.txt", prefix, current_part);

        if (written < 0 || written >= (int)sizeof(part_filename)) {
            printf("Unable to construct transfer filename.\n");
            return -1;
        }

        printf("\nPreparing part %d of %d.\n",
               current_part, parts);

        if (send_transfer_part(part_filename,
                               current_part, parts) != 0) {
            printf("\nTransfer stopped. Transcript and parts retained.\n");
            return -1;
        }
    }

    for (current_part = 1; current_part <= parts; current_part++) {
        snprintf(part_filename, sizeof(part_filename),
                 "%s_%02d.txt", prefix, current_part);
        unlink(part_filename);
    }

    result = 0;

    printf("\nAll transcript parts transferred successfully.\n");
    printf("Original transcript retained at:\n%s\n", filename);

    return result;
}
