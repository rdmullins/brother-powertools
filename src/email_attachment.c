#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#include "email_attachment.h"

#define EMAIL_ATTACHMENT_DIR "/Mail/attachments"
#define EMAIL_ATTACHMENT_NAME_MAX 24
#define EMAIL_ATTACHMENT_EXTENSION ".txt"

static void drain_input_line(void)
{
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}

static int read_line(const char *prompt, char *buffer, size_t size)
{
    size_t length;

    printf("%s", prompt);
    fflush(stdout);

    if (fgets(buffer, (int)size, stdin) == NULL)
        return 0;

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
        if (length > 0 && buffer[length - 1] == '\r')
            buffer[--length] = '\0';
    } else if (!feof(stdin)) {
        drain_input_line();
        return -1;
    }

    return 1;
}

static int valid_prefix(const char *prefix)
{
    const unsigned char *p = (const unsigned char *)prefix;

    if (p == NULL || *p == '\0' ||
        strlen(prefix) > EMAIL_ATTACHMENT_NAME_MAX - 6)
        return 0;

    while (*p != '\0') {
        if (!isalnum(*p) && *p != '-')
            return 0;
        p++;
    }

    return 1;
}

static void make_suggested_filename(const char *prefix,
                                    const char *title,
                                    char filename[EMAIL_ATTACHMENT_NAME_MAX + 1])
{
    char slug[EMAIL_ATTACHMENT_NAME_MAX + 1];
    size_t prefix_length = strlen(prefix);
    size_t title_limit = EMAIL_ATTACHMENT_NAME_MAX
                       - prefix_length - 1
                       - strlen(EMAIL_ATTACHMENT_EXTENSION);
    size_t used = 0;
    int pending_hyphen = 0;
    const unsigned char *p = (const unsigned char *)title;

    while (*p != '\0' && used < title_limit) {
        if (isalnum(*p)) {
            if (pending_hyphen && used > 0 && used < title_limit)
                slug[used++] = '-';
            pending_hyphen = 0;
            if (used < title_limit)
                slug[used++] = (char)tolower(*p);
        } else {
            pending_hyphen = used > 0;
        }
        p++;
    }

    /* Avoid leaving a dangling hyphen when the title was truncated. */
    while (used > 0 && slug[used - 1] == '-')
        used--;

    if (used == 0) {
        const char fallback[] = "item";
        size_t fallback_length = sizeof(fallback) - 1;
        if (fallback_length > title_limit)
            fallback_length = title_limit;
        memcpy(slug, fallback, fallback_length);
        used = fallback_length;
    }

    slug[used] = '\0';

    /* The title limit above guarantees this concatenation fits exactly. */
    used = 0;
    memcpy(filename + used, prefix, prefix_length);
    used += prefix_length;
    filename[used++] = '-';
    memcpy(filename + used, slug, strlen(slug));
    used += strlen(slug);
    memcpy(filename + used, EMAIL_ATTACHMENT_EXTENSION,
           strlen(EMAIL_ATTACHMENT_EXTENSION) + 1);
}

static int valid_filename(const char *filename)
{
    size_t length;
    size_t i;

    if (filename == NULL)
        return 0;

    length = strlen(filename);
    if (length == 0 || length > EMAIL_ATTACHMENT_NAME_MAX)
        return 0;

    if (length <= strlen(EMAIL_ATTACHMENT_EXTENSION) ||
        strcasecmp(filename + length - strlen(EMAIL_ATTACHMENT_EXTENSION),
                   EMAIL_ATTACHMENT_EXTENSION) != 0)
        return 0;

    if (filename[0] == '.' ||
        strcmp(filename, ".") == 0 || strcmp(filename, "..") == 0)
        return 0;

    for (i = 0; i < length; i++) {
        unsigned char ch = (unsigned char)filename[i];
        if (!isalnum(ch) && ch != '-' && ch != '_' && ch != '.')
            return 0;
    }

    return 1;
}

static int get_attachment_directory(char *directory, size_t size)
{
    const char *home = getenv("HOME");
    struct stat st;
    int written;

    if (home == NULL || home[0] == '\0') {
        fprintf(stderr, "HOME is not set; cannot locate attachments.\n");
        return -1;
    }

    written = snprintf(directory, size, "%s%s", home,
                       EMAIL_ATTACHMENT_DIR);
    if (written < 0 || (size_t)written >= size) {
        fprintf(stderr, "Attachment directory path is too long.\n");
        return -1;
    }

    if (mkdir(directory, 0700) != 0 && errno != EEXIST) {
        perror("Unable to create attachment directory");
        return -1;
    }

    if (stat(directory, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Attachment path is not a directory.\n");
        return -1;
    }

    return 0;
}

static int write_attachment(const char *path, const char *content)
{
    int fd;
    size_t remaining = strlen(content);
    const char *position = content;

    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
        return -1;

    while (remaining > 0) {
        ssize_t written = write(fd, position, remaining);

        if (written < 0) {
            if (errno == EINTR)
                continue;
            {
                int saved_errno = errno;
                close(fd);
                unlink(path);
                errno = saved_errno;
            }
            return -1;
        }

        if (written == 0) {
            close(fd);
            unlink(path);
            errno = EIO;
            return -1;
        }

        position += written;
        remaining -= (size_t)written;
    }

    if (close(fd) != 0) {
        perror("Unable to close attachment");
        unlink(path);
        return -1;
    }

    return 0;
}

int save_email_attachment(const char *prefix,
                          const char *title,
                          const char *content)
{
    char filename[EMAIL_ATTACHMENT_NAME_MAX + 1];
    char edited[128];
    char directory[PATH_MAX];
    char path[PATH_MAX];

    if (!valid_prefix(prefix) || title == NULL || content == NULL) {
        fprintf(stderr, "Invalid email attachment information.\n");
        return -1;
    }

    if (get_attachment_directory(directory, sizeof(directory)) != 0)
        return -1;

    make_suggested_filename(prefix, title, filename);

    for (;;) {
        char choice[16];
        int result;

        printf("\nSuggested filename: %s\n", filename);
        printf("Enter = Accept  E = Edit  Q = Cancel\n");
        result = read_line("> ", choice, sizeof(choice));
        if (result == 0)
            return 0;
        if (result < 0) {
            printf("Please enter E, Q, or press Enter.\n");
            continue;
        }

        if (choice[0] == '\0') {
            if (snprintf(path, sizeof(path), "%s/%s", directory,
                         filename) >= (int)sizeof(path)) {
                fprintf(stderr, "Attachment filename path is too long.\n");
                return -1;
            }

            if (write_attachment(path, content) == 0) {
                printf("\nAttachment saved: %s\n", filename);
                return 1;
            }

            if (errno == EEXIST) {
                printf("\nThat filename already exists; nothing was overwritten.\n");
                printf("Choose E to enter another name, or Q to cancel.\n");
                continue;
            }

            perror("Unable to save attachment");
            return -1;
        }

        if (choice[1] == '\0' &&
            (choice[0] == 'q' || choice[0] == 'Q'))
            return 0;

        if (choice[1] == '\0' &&
            (choice[0] == 'e' || choice[0] == 'E')) {
            for (;;) {
                result = read_line(
                    "New filename (max 24 characters, .txt required): ",
                    edited, sizeof(edited));
                if (result == 0)
                    return 0;
                if (result < 0) {
                    printf("Filename is too long. Try again.\n");
                    continue;
                }
                if (!valid_filename(edited)) {
                    printf("Invalid filename. Use 1-24 letters, numbers, dots, underscores, or hyphens, and end with .txt.\n");
                    continue;
                }
                memcpy(filename, edited, strlen(edited) + 1);
                break;
            }
            continue;
        }

        printf("Please enter E, Q, or press Enter.\n");
    }
}
