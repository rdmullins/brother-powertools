#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <strings.h>
#include <unistd.h>
#include <sys/wait.h>

#include "mail_drafts.h"
#include "mail_compose.h"
#include "viewer.h"

#define PATH_BUFFER_SIZE 4096
#define MAX_DRAFTS 1000
#define HEADER_SIZE 256

typedef struct {
    int number;
    char recipient[HEADER_SIZE];
    char subject[HEADER_SIZE];
    time_t modified;
} DraftRecord;

static int compare_drafts(const void *a, const void *b)
{
    const DraftRecord *da = a;
    const DraftRecord *db = b;

    if (da->modified < db->modified) return 1;
    if (da->modified > db->modified) return -1;
    return 0;
}

static int is_numeric_filename(const char *name)
{
    if (!name || !*name) return 0;

    for (const char *p = name; *p; p++) {
        if (!isdigit((unsigned char)*p)) return 0;
    }

    return 1;
}

static void clean_header_value(char *value)
{
    char *start = value;

    while (*start && isspace((unsigned char)*start))
        start++;

    if (start != value)
        memmove(value, start, strlen(start) + 1);

    value[strcspn(value, "\r\n")] = '\0';

    size_t len = strlen(value);
    while (len > 0 && isspace((unsigned char)value[len - 1]))
        value[--len] = '\0';
}

static void read_draft_headers(const char *path, DraftRecord *draft)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return;

    char line[1024];

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "--------", 8) == 0)
            break;

        if (strncasecmp(line, "To:", 3) == 0) {
            snprintf(draft->recipient, sizeof(draft->recipient),
                     "%s", line + 3);
            clean_header_value(draft->recipient);
        } else if (strncasecmp(line, "Subject:", 8) == 0) {
            snprintf(draft->subject, sizeof(draft->subject),
                     "%s", line + 8);
            clean_header_value(draft->subject);
        }
    }

    fclose(fp);

    if (!draft->recipient[0])
        snprintf(draft->recipient, sizeof(draft->recipient), "(no recipient)");

    if (!draft->subject[0])
        snprintf(draft->subject, sizeof(draft->subject), "(no subject)");
}

static int load_drafts(DraftRecord drafts[])
{
    const char *home = getenv("HOME");
    if (!home) return 0;

    char folder[PATH_BUFFER_SIZE];
    if (snprintf(folder, sizeof(folder), "%s/Mail/drafts", home)
        >= (int)sizeof(folder))
        return 0;

    DIR *dir = opendir(folder);
    if (!dir) return 0;

    int count = 0;
    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL && count < MAX_DRAFTS) {
        if (!is_numeric_filename(entry->d_name))
            continue;

        char path[PATH_BUFFER_SIZE];
        if (snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name)
            >= (int)sizeof(path))
            continue;

        struct stat st;
        if (stat(path, &st) != 0 || !S_ISREG(st.st_mode))
            continue;

        DraftRecord *draft = &drafts[count];
        memset(draft, 0, sizeof(*draft));

        draft->number = atoi(entry->d_name);
        draft->modified = st.st_mtime;

        read_draft_headers(path, draft);
        count++;
    }

    closedir(dir);
    qsort(drafts, count, sizeof(DraftRecord), compare_drafts);

    return count;
}

static void display_drafts(const DraftRecord drafts[], int count)
{
    printf("\n========================================\n");
    printf("          brother PowerTools\n");
    printf("                Drafts\n");
    printf("========================================\n\n");

    if (count == 0) {
        printf("  No drafts found.\n");
    }

    for (int i = 0; i < count; i++) {
        char date[32];
        struct tm *tm_info = localtime(&drafts[i].modified);

        if (tm_info)
            strftime(date, sizeof(date), "%b %d %H:%M", tm_info);
        else
            snprintf(date, sizeof(date), "Unknown date");

        printf(" %2d. [%s] Draft #%d\n",
               i + 1, date, drafts[i].number);
        printf("     To: %.32s\n", drafts[i].recipient);
        printf("     Subject: %.32s\n\n", drafts[i].subject);
    }

    printf("----------------------------------------\n");
    printf(" R = Refresh     Q = Back\n");
    printf("========================================\n");
}

static int resume_draft(int draft_number)
{
    char number[16];
    snprintf(number, sizeof(number), "%d", draft_number);

    printf("\nOpening draft #%d in nmh composer...\n\n", draft_number);
    fflush(stdout);

    pid_t pid = fork();

    if (pid == -1) {
        perror("Unable to start composer");
        return -1;
    }

    if (pid == 0) {
        execl("/usr/bin/mh/comp",
              "comp",
              "-use",
              "-draftfolder", "+drafts",
              "-draftmessage", number,
              (char *)NULL);

        perror("Unable to launch nmh composer");
        _exit(127);
    }

    int status;

    if (waitpid(pid, &status, 0) == -1) {
        perror("Unable to wait for composer");
        return -1;
    }

    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void discard_draft(const char *draft_path, int draft_number)
{
    char answer[16];

    printf("\nAre you sure you want to discard draft #%d? (Y/N): ",
           draft_number);

    if (!fgets(answer, sizeof(answer), stdin))
        return;

    if (toupper((unsigned char)answer[0]) != 'Y') {
        printf("\nDraft retained.\n");
        return;
    }

    if (unlink(draft_path) == 0) {
        printf("\nDraft #%d discarded.\n", draft_number);
    } else {
        perror("\nUnable to discard draft");
    }

    printf("Press Enter to continue...");
    fgets(answer, sizeof(answer), stdin);
}

void mail_drafts_menu(void)
{
    DraftRecord drafts[MAX_DRAFTS];
    char input[32];

    /* Clear any newline left by the calling menu's scanf(). */
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
        ;

    for (;;) {
        int count = load_drafts(drafts);
        display_drafts(drafts, count);

        printf("\nSelect draft number, R to refresh, or Q to return: ");

        if (!fgets(input, sizeof(input), stdin))
            return;

        char *end;
        long selection = strtol(input, &end, 10);

        while (*end == ' ' || *end == '\t')
            end++;

        if (toupper((unsigned char)input[0]) == 'Q')
            return;

        if (toupper((unsigned char)input[0]) == 'R')
            continue;

        if (end == input || (*end != '\n' && *end != '\0') ||
            selection < 1 || selection > count) {
            printf("\nInvalid selection.\n");
            printf("Press Enter to continue...");
            fgets(input, sizeof(input), stdin);
            continue;
        }

        DraftRecord *draft = &drafts[selection - 1];

        const char *home = getenv("HOME");
        if (!home) {
            printf("\nUnable to determine home directory.\n");
            continue;
        }

        char draft_path[PATH_BUFFER_SIZE];

        if (snprintf(draft_path, sizeof(draft_path),
                     "%s/Mail/drafts/%d", home, draft->number)
            >= (int)sizeof(draft_path)) {
            printf("\nDraft path is too long.\n");
            continue;
        }

                for (;;) {
            printf("\nDraft #%d\n", draft->number);
            printf(" V = View\n");
            printf(" O = Open / Resume (New Text Prepends to Existing Draft)\n");
            printf(" S = Send (You Will Have the Opportunity to Select an Attachment)\n");
            printf(" D = Discard\n");
            printf(" Q = Cancel\n");
            printf("\nAction: ");

            if (!fgets(input, sizeof(input), stdin))
                return;

            char action = (char)toupper((unsigned char)input[0]);

            switch (action) {
                case 'V':
                    view_text_file(draft_path);
                    continue;

                case 'O':
                    resume_draft(draft->number);
                    break;

                case 'S':
                    mail_compose_draft(draft_path);
                    break;

                case 'D':
                    discard_draft(draft_path, draft->number);
                    break;

                case 'Q':
                    break;

                default:
                    printf("\nInvalid action.\n");
                    printf("Press Enter to continue...");
                    fgets(input, sizeof(input), stdin);
                    continue;
            }

            break;
        }
    }
}

