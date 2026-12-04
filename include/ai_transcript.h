#ifndef AI_TRANSCRIPT_H
#define AI_TRANSCRIPT_H

#include <stdio.h>

typedef struct {
    FILE *file;
    char filename[512];
    int active;
} AITranscript;

/* Create a new temporary transcript. */
int ai_transcript_start(AITranscript *transcript);

/* Record a user message. */
int ai_transcript_add_user(AITranscript *transcript,
                           const char *message);

/* Record an AI response. */
int ai_transcript_add_assistant(AITranscript *transcript,
                                const char *message);

/* Flush and close the transcript. */
int ai_transcript_finalize(AITranscript *transcript);

/* Retrieve the transcript filename. */
const char *ai_transcript_filename(
    const AITranscript *transcript);

/* Delete the transcript. */
int ai_transcript_discard(AITranscript *transcript);

#endif
