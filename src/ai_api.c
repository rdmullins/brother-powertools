#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <curl/curl.h>
#include <json-c/json.h>

#include "ai_api.h"

#define API_URL "https://api.openai.com/v1/responses"
#define MODEL "gpt-4o-mini"
#define MAX_OUTPUT_TOKENS 300
#define RESPONSE_ID_SIZE 256

struct ResponseBuffer {
    char *data;
    size_t size;
};

static int curl_initialized = 0;
static char api_key_storage[512];
static const char *api_key_value = NULL;

static size_t write_callback(void *contents,
                             size_t size,
                             size_t nmemb,
                             void *userp)
{
    size_t realsize = size * nmemb;
    struct ResponseBuffer *buffer = userp;
    char *new_data;

    if (realsize == 0)
        return 0;

    new_data = realloc(buffer->data, buffer->size + realsize + 1);

    if (new_data == NULL)
        return 0;

    buffer->data = new_data;
    memcpy(buffer->data + buffer->size, contents, realsize);

    buffer->size += realsize;
    buffer->data[buffer->size] = '\0';

    return realsize;
}

int ai_api_initialize(void)
{
    const char *env_key = getenv("OPENAI_API_KEY");

    if (env_key != NULL && *env_key != '\0') {
        api_key_value = env_key;
    } else {
        const char *home = getenv("HOME");
        char key_path[1024];
        FILE *key_file;

        if (home == NULL ||
            snprintf(key_path, sizeof(key_path),
                     "%s/.config/powertools/openai.key", home)
                >= (int)sizeof(key_path)) {
            fprintf(stderr, "Could not locate API key file.\n");
            return -1;
        }

        key_file = fopen(key_path, "r");

        if (key_file == NULL) {
            fprintf(stderr, "Could not open API key file.\n");
            return -1;
        }

        if (fgets(api_key_storage, sizeof(api_key_storage),
                  key_file) == NULL) {
            fclose(key_file);
            fprintf(stderr, "Could not read API key file.\n");
            return -1;
        }

        if (strchr(api_key_storage, '\n') == NULL &&
            !feof(key_file)) {
            fclose(key_file);
            fprintf(stderr, "API key file contents are too long.\n");
            return -1;
        }

        fclose(key_file);

        api_key_storage[strcspn(api_key_storage, "\r\n")] = '\0';

        if (api_key_storage[0] == '\0') {
            fprintf(stderr, "API key file is empty.\n");
            return -1;
        }

        api_key_value = api_key_storage;
    }

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        fprintf(stderr, "Error initializing libcurl.\n");
        return -1;
    }

    curl_initialized = 1;
    return 0;
}

int ai_api_send(const char *prompt,
                const struct json_object *history,
                char **response)
{
    const char *api_key = api_key_value;
    struct json_object *request = NULL;
    struct json_object *root = NULL;
    struct json_object *output = NULL;
    struct ResponseBuffer buffer = {NULL, 0};

    CURL *curl = NULL;
    struct curl_slist *headers = NULL;
    CURLcode curl_result;
    long http_status = 0;

    int result = -1;
    int found_text = 0;

    if (!curl_initialized ||
         prompt == NULL ||
         response == NULL)
         return -1;

    *response = NULL;

    request = json_object_new_object();

    if (request == NULL)
        goto cleanup;

    json_object_object_add(request, "model",
                           json_object_new_string(MODEL));

    struct json_object *input = json_object_new_array();

if (input == NULL)
    goto cleanup;

/*
 * Copy the existing conversation history into
 * this request without modifying the caller's array.
 */
if (history != NULL) {
    if (json_object_get_type(history) != json_type_array) {
        json_object_put(input);
        goto cleanup;
    }

    for (size_t i = 0;
         i < json_object_array_length(history); i++) {

        struct json_object *item =
            json_object_array_get_idx((struct json_object *)history, i);

        struct json_object *copy =
            json_tokener_parse(json_object_to_json_string(item));

        if (copy == NULL ||
            json_object_array_add(input, copy) != 0) {
            if (copy != NULL)
                json_object_put(copy);

            json_object_put(input);
            goto cleanup;
        }
    }
}

/* Append the latest user message. */
struct json_object *user_message = json_object_new_object();

if (user_message == NULL) {
    json_object_put(input);
    goto cleanup;
}

json_object_object_add(user_message, "role",
                       json_object_new_string("user"));

json_object_object_add(user_message, "content",
                       json_object_new_string(prompt));

json_object_array_add(input, user_message);

json_object_object_add(request, "input", input);

    json_object_object_add(request, "max_output_tokens",
                           json_object_new_int(MAX_OUTPUT_TOKENS));

    json_object_object_add(request, "store",
                           json_object_new_boolean(0));

    curl = curl_easy_init();

    if (curl == NULL)
        goto cleanup;

    char auth_header[512];

    if (snprintf(auth_header, sizeof(auth_header),
                 "Authorization: Bearer %s", api_key)
        >= (int)sizeof(auth_header)) {
        fprintf(stderr, "API key is unexpectedly long.\n");
        goto cleanup;
    }

    headers = curl_slist_append(headers,
                                "Content-Type: application/json");

    headers = curl_slist_append(headers, auth_header);

    curl_easy_setopt(curl, CURLOPT_URL, API_URL);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS,
                     json_object_to_json_string(request));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buffer);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 60L);

    curl_result = curl_easy_perform(curl);

    if (curl_result != CURLE_OK) {
        fprintf(stderr, "Network error: %s\n",
                curl_easy_strerror(curl_result));
        goto cleanup;
    }

    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);

    if (http_status != 200) {
        fprintf(stderr, "API returned HTTP %ld.\n", http_status);

        if (buffer.data != NULL)
            fprintf(stderr, "%s\n", buffer.data);

        goto cleanup;
    }

    root = json_tokener_parse(buffer.data);

    if (root == NULL) {
        fprintf(stderr, "Unable to parse API response.\n");
        goto cleanup;
    }

    if (!json_object_object_get_ex(root, "output", &output))
        goto cleanup;

    for (size_t i = 0;
         i < json_object_array_length(output); i++) {

        struct json_object *item =
            json_object_array_get_idx(output, i);

        struct json_object *content;

        if (!json_object_object_get_ex(item, "content", &content))
            continue;

        for (size_t j = 0;
             j < json_object_array_length(content); j++) {

            struct json_object *part =
                json_object_array_get_idx(content, j);

            struct json_object *type;
            struct json_object *text;

            if (json_object_object_get_ex(part, "type", &type) &&
                strcmp(json_object_get_string(type),
                       "output_text") == 0 &&
                json_object_object_get_ex(part, "text", &text)) {

                const char *text_value =
                    json_object_get_string(text);

                if (text_value != NULL) {
                    *response = strdup(text_value);

                    if (*response == NULL)
                        goto cleanup;

                    found_text = 1;
                }
            }
        }
    }

    if (!found_text) {
        fprintf(stderr, "No response text found.\n");
        goto cleanup;
    }

    result = 0;

cleanup:

    if (result != 0) {
    free(*response);
    *response = NULL;
}

    if (root != NULL)
        json_object_put(root);

    if (request != NULL)
        json_object_put(request);

    free(buffer.data);

    curl_slist_free_all(headers);

    if (curl != NULL)
        curl_easy_cleanup(curl);

    return result;
}

void ai_api_cleanup(void)
{
    if (curl_initialized) {
        curl_global_cleanup();
        curl_initialized = 0;
    }
}
