#include <stdio.h>
#include <string.h>

#include "ai_history.h"

int ai_history_init(AIHistory *history)
{
    if (history == NULL)
        return -1;

    history->messages = json_object_new_array();

    if (history->messages == NULL)
        return -1;

    return 0;
}

static int add_message(AIHistory *history,
                       const char *role,
                       const char *message)
{
    struct json_object *entry;
    struct json_object *role_object;
    struct json_object *content_object;

    if (history == NULL ||
        history->messages == NULL ||
        message == NULL)
        return -1;

    entry = json_object_new_object();
    role_object = json_object_new_string(role);
    content_object = json_object_new_string(message);

    if (entry == NULL ||
        role_object == NULL ||
        content_object == NULL) {
        if (entry != NULL)
            json_object_put(entry);
        if (role_object != NULL)
            json_object_put(role_object);
        if (content_object != NULL)
            json_object_put(content_object);

        return -1;
    }

    if (json_object_object_add(entry, "role",
                               role_object) != 0) {
        json_object_put(role_object);
        json_object_put(content_object);
        json_object_put(entry);
        return -1;
    }

    if (json_object_object_add(entry, "content",
                               content_object) != 0) {
        json_object_put(content_object);
        json_object_put(entry);
        return -1;
    }

    if (json_object_array_add(history->messages, entry) != 0) {
        json_object_put(entry);
        return -1;
    }

    return 0;
}

int ai_history_add_user(AIHistory *history,
                        const char *message)
{
    return add_message(history, "user", message);
}

int ai_history_add_assistant(AIHistory *history,
                             const char *message)
{
    return add_message(history, "assistant", message);
}

const struct json_object *ai_history_get(
    const AIHistory *history)
{
    if (history == NULL)
        return NULL;

    return history->messages;
}

int ai_history_clear(AIHistory *history)
{
    struct json_object *empty;

    if (history == NULL || history->messages == NULL)
        return -1;

    empty = json_object_new_array();

    if (empty == NULL)
        return -1;

    json_object_put(history->messages);
    history->messages = empty;

    return 0;
}

void ai_history_free(AIHistory *history)
{
    if (history == NULL)
        return;

    if (history->messages != NULL)
        json_object_put(history->messages);

    history->messages = NULL;
}

