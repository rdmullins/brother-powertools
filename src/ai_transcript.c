
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "ai_transcript.h"

#define TRANSCRIPT_PREFIX "/tmp/powertools-ai-"

static int write_separator(FILE *file)
{
    return fprintf(file,
        "\n"
        "----------------------------------------\n\n") < 0
        ? -1 : 0;
}

int ai_transcript_start(AITranscript *transcript)
{
    time_t now;
    struct tm *local_time;
    char timestamp[32];

    if (transcript == NULL)
        return -1;

    memset(transcript, 0, sizeof(*transcript));

    now = time(NULL);
    local_time = localtime(&now);

    if (local_time == NULL ||
        strftime(timestamp, sizeof(timestamp),
                 "%Y%m%d-%H%M%S", local_time) == 0)
        return -1;

    if (snprintf(transcript->filename,
                 sizeof(transcript->filename),
                 "%s%s-%ld.txt",
                 TRANSCRIPT_PREFIX,
                 timestamp,
                 (long)getpid()) >= (int)sizeof(transcript->filename))
        return -1;

    transcript->file = fopen(transcript->filename, "wx");

    if (transcript->file == NULL) {
        perror("Unable to create AI transcript");
        return -1;
    }

    transcript->active = 1;

    if (fprintf(transcript->file,
                "POWERTOOLS AI CHAT\n"
                "Date: %s\n\n",
                timestamp) < 0 ||
        fflush(transcript->file) != 0) {
        ai_transcript_discard(transcript);
        return -1;
    }

    return 0;
}

static int add_message(AITranscript *transcript,
                       const char *speaker,
                       const char *message)
{
    if (transcript == NULL ||
        !transcript->active ||
        transcript->file == NULL ||
        message == NULL)
        return -1;

    if (fprintf(transcript->file, "%s:\n%s\n",
                speaker, message) < 0 ||
        write_separator(transcript->file) != 0 ||
        fflush(transcript->file) != 0) {
        return -1;
    }

    return 0;
}

int ai_transcript_add_user(AITranscript *transcript,
                           const char *message)
{
    return add_message(transcript, "YOU", message);
}

int ai_transcript_add_assistant(AITranscript *transcript,
                                const char *message)
{
    return add_message(transcript, "AI", message);
}

int ai_transcript_finalize(AITranscript *transcript)
{
    if (transcript == NULL ||
        !transcript->active ||
        transcript->file == NULL)
        return -1;

    if (fflush(transcript->file) != 0)
        return -1;

    if (fclose(transcript->file) != 0) {
        transcript->file = NULL;
        transcript->active = 0;
        return -1;
    }

    transcript->file = NULL;
    transcript->active = 0;

    return 0;
}

const char *ai_transcript_filename(
    const AITranscript *transcript)
{
    if (transcript == NULL || transcript->filename[0] == '\0')
        return NULL;

    return transcript->filename;
}

int ai_transcript_discard(AITranscript *transcript)
{
    int result = 0;

    if (transcript == NULL)
        return -1;

    if (transcript->file != NULL) {
        if (fclose(transcript->file) != 0)
            result = -1;

        transcript->file = NULL;
    }

    if (transcript->filename[0] != '\0' &&
        unlink(transcript->filename) != 0)
        result = -1;

    transcript->filename[0] = '\0';
    transcript->active = 0;

    return result;
}
