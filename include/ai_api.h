#ifndef AI_API_H
#define AI_API_H

#include <json-c/json.h>

int ai_api_initialize(void);

int ai_api_send(const char *prompt,
                const struct json_object *history,
                char **response);

void ai_api_cleanup(void);

#endif
