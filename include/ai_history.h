#ifndef AI_HISTORY_H
#define AI_HISTORY_H

#include <json-c/json.h>

typedef struct {
    struct json_object *messages;
} AIHistory;

int ai_history_init(AIHistory *history);

int ai_history_add_user(AIHistory *history,
                        const char *message);

int ai_history_add_assistant(AIHistory *history,
                             const char *message);

const struct json_object *ai_history_get(
    const AIHistory *history);

int ai_history_clear(AIHistory *history);

void ai_history_free(AIHistory *history);

#endif
