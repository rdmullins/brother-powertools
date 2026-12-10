#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>
#include <limits.h>
#include <errno.h>

#include "mail_attachments.h"

#define ATTACHMENT_DIR "/Mail/attachments"
#define FILES_PER_PAGE 10

typedef struct {
    char *name;
    char *path;
    time_t modified;
    off_t size;
    int selected;
} AttachmentFile;

static int compare_files(const void *a, const void *b)
{
    const AttachmentFile *fa = a;
    const AttachmentFile *fb = b;

    if (fa->modified > fb->modified) return -1;
    if (fa->modified < fb->modified) return 1;

    return strcasecmp(fa->name, fb->name);
}

static void free_file_list(AttachmentFile *files, int count)
{
    for (int i = 0; i < count; i++) {
        free(files[i].name);
        free(files[i].path);
    }

    free(files);
}

static int load_attachments(
    AttachmentFile **result,
    int *result_count
)
{
    const char *home = getenv("HOME");
    char directory[PATH_MAX];
    DIR *dir;
    struct dirent *entry;
    AttachmentFile *files = NULL;
    int count = 0;

    *result = NULL;
    *result_count = 0;

    if (home == NULL ||
        snprintf(directory, sizeof(directory),
                 "%s%s", home, ATTACHMENT_DIR) >=
                 (int)sizeof(directory)) {
        fprintf(stderr, "Invalid attachment directory.\n");
        return -1;
    }

    dir = opendir(directory);

    if (dir == NULL) {
        perror("Unable to open attachment directory");
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        char path[PATH_MAX];
        struct stat st;
        AttachmentFile *grown;

        if (entry->d_name[0] == '.')
            continue;

        if (snprintf(path, sizeof(path), "%s/%s",
                     directory, entry->d_name) >=
                     (int)sizeof(path)) {
            continue;
        }

        if (lstat(path, &st) != 0 || !S_ISREG(st.st_mode))
            continue;

        grown = realloc(files, (size_t)(count + 1) * sizeof(*files));

        if (grown == NULL) {
            free_file_list(files, count);
            closedir(dir);
            perror("Unable to allocate attachment list");
            return -1;
        }

        files = grown;
        files[count].name = strdup(entry->d_name);
        files[count].path = strdup(path);

        if (files[count].name == NULL || files[count].path == NULL) {
            free(files[count].name);
            free(files[count].path);
            free_file_list(files, count);
            closedir(dir);
            perror("Unable to allocate attachment filename");
            return -1;
        }

        files[count].modified = st.st_mtime;
        files[count].size = st.st_size;
        files[count].selected = 0;
        count++;
    }

    closedir(dir);

    qsort(files, (size_t)count, sizeof(*files), compare_files);

    *result = files;
    *result_count = count;

    return 0;
}

void mail_attachments_free(char **selected_files, int selected_count)
{
    if (selected_files == NULL)
        return;

    for (int i = 0; i < selected_count; i++)
        free(selected_files[i]);

    free(selected_files);
}

int mail_attachments_select(char ***selected_files, int *selected_count)
{
    AttachmentFile *files = NULL;
    int file_count = 0;
    int page = 0;
    char input[32];

    if (selected_files == NULL || selected_count == NULL)
        return -1;

    *selected_files = NULL;
    *selected_count = 0;

    if (load_attachments(&files, &file_count) != 0)
        return -1;

    if (file_count == 0) {
        printf("\nNo attachments found.\n");
        free(files);
        return 1;
    }

    while (1) {
        int start = page * FILES_PER_PAGE;
        int end = start + FILES_PER_PAGE;
        int selection_count = 0;

        if (end > file_count)
            end = file_count;

        for (int i = 0; i < file_count; i++) {
            if (files[i].selected)
                selection_count++;
        }

        printf("\n");
        printf("========================================\n");
        printf("          Email Attachments\n");
        printf("========================================\n\n");

        for (int i = start; i < end; i++) {
            char date[20];
            struct tm *tm_info = localtime(&files[i].modified);

            if (tm_info != NULL)
                strftime(date, sizeof(date), "%m-%d %H:%M", tm_info);
            else
                snprintf(date, sizeof(date), "unknown");

            printf("%2d. [%c] %-24.24s %7ld %s\n",
                   i - start + 1,
                   files[i].selected ? '*' : ' ',
                   files[i].name,
                   (long)files[i].size,
                   date);
        }

        printf("\nCount of Files Selected: %d\n\n", selection_count);

        if (file_count > FILES_PER_PAGE)
            printf("N=Next  P=Previous\n");

        printf(" # = Toggle\n");
        printf(" A = Attach and Send\n");
        printf(" S = Send w/o Attachment(s)\n");
        printf(" Q = Save draft\n");
        printf("> ");

        if (fgets(input, sizeof(input), stdin) == NULL) {
            free_file_list(files, file_count);
            return 0;
        }

        input[strcspn(input, "\r\n")] = '\0';

        if (input[0] == '\0') {

            if (fgets(input, sizeof(input), stdin) == NULL) {
                free_file_list(files, file_count);
                return 0;
            }

            input[strcspn(input, "\r\n")] = '\0';

            if (input[0] == '\0')
                continue;
        }

        if (input[1] == '\0' &&
            (input[0] == 'n' || input[0] == 'N')) {
            if (end < file_count)
                page++;
            else
                printf("\nAlready on the last page.\n");
            continue;
        }

        if (input[1] == '\0' &&
            (input[0] == 'p' || input[0] == 'P')) {
            if (page > 0)
                page--;
            else
                printf("\nAlready on the first page.\n");
            continue;
        }

        if (input[1] == '\0' &&
            (input[0] == 'q' || input[0] == 'Q')) {
            free_file_list(files, file_count);
            return 0;
        }

        if (input[1] == '\0' &&
            (input[0] == 's' || input[0] == 'S')) {
            free_file_list(files, file_count);
            return 1;
        }

        if (input[1] == '\0' &&
            (input[0] == 'a' || input[0] == 'A')) {
            if (selection_count == 0) {
                printf("\nSelect at least one file, or choose S.\n");
                continue;
            }

            char **paths = calloc((size_t)selection_count, sizeof(*paths));

            if (paths == NULL) {
                free_file_list(files, file_count);
                return -1;
            }

            int out = 0;

            for (int i = 0; i < file_count; i++) {
                if (files[i].selected) {
                    paths[out] = strdup(files[i].path);

                    if (paths[out] == NULL) {
                        mail_attachments_free(paths, out);
                        free_file_list(files, file_count);
                        return -1;
                    }

                    out++;
                }
            }

            *selected_files = paths;
            *selected_count = selection_count;

            free_file_list(files, file_count);
            return 1;
        }

        char *endptr;
        errno = 0;
        long choice = strtol(input, &endptr, 10);

        if (errno == 0 && *endptr == '\0' &&
            choice >= 1 && choice <= end - start) {
            int index = start + (int)choice - 1;
            files[index].selected = !files[index].selected;
        } else {
            printf("\nInvalid selection.\n");
        }
    }
}
