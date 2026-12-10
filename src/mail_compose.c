
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#include "mail_compose.h"
#include "mail_attachments.h"

#define COMP_PATH "/usr/bin/mh/comp"
#define MHBUILD_PATH "/usr/bin/mh/mhbuild"
#define SEND_PATH "/usr/bin/mh/send"
#define OUTPUT_SIZE 16384
#define DRAFT_MARKER "whatnow: draft left on "

static int run_composer(char *draft_path, size_t path_size)
{
    int pipefd[2];
    pid_t pid;
    char output[OUTPUT_SIZE];
    size_t used = 0;
    ssize_t count;
    int status;

    draft_path[0] = '\0';

    if (pipe(pipefd) == -1) {
        perror("Unable to create composer pipe");
        return -1;
    }

    pid = fork();

    if (pid == -1) {
        perror("Unable to start composer");
        close(pipefd[0]);
        close(pipefd[1]);
        return -1;
    }

    if (pid == 0) {
        close(pipefd[0]);

        if (dup2(pipefd[1], STDOUT_FILENO) == -1)
            _exit(1);

        if (dup2(pipefd[1], STDERR_FILENO) == -1)
            _exit(1);

        close(pipefd[1]);
        execl(COMP_PATH, "comp", (char *)NULL);
        perror("Unable to launch nmh composer");
        _exit(127);
    }

    close(pipefd[1]);

    while ((count = read(pipefd[0], output + used,
                         sizeof(output) - used - 1)) > 0) {
        write(STDOUT_FILENO, output + used, (size_t)count);
        used += (size_t)count;

        if (used >= sizeof(output) - 1)
            break;
    }

    close(pipefd[0]);
    output[used] = '\0';

    if (waitpid(pid, &status, 0) == -1) {
        perror("Unable to wait for composer");
        return -1;
    }

    char *marker = strstr(output, DRAFT_MARKER);

    if (marker != NULL) {
        marker += strlen(DRAFT_MARKER);
        char *end = strpbrk(marker, "\r\n");

        if (end != NULL)
            *end = '\0';

        snprintf(draft_path, path_size, "%s", marker);
        return 1;
    }

    return 0;
}

static int run_program(const char *program, char *const args[])
{
    pid_t pid = fork();
    int status;

    if (pid == -1) {
        perror("Unable to start program");
        return -1;
    }

    if (pid == 0) {
        execv(program, args);
        perror(program);
        _exit(127);
    }

    if (waitpid(pid, &status, 0) == -1) {
        perror("Unable to wait for program");
        return -1;
    }

    if (!WIFEXITED(status))
        return -1;

    return WEXITSTATUS(status);
}

static int copy_file_to_fd(const char *source_path, int target_fd)
{
    int source_fd = open(source_path, O_RDONLY);

    if (source_fd == -1) {
        perror("Unable to open original draft");
        return -1;
    }

    char buffer[8192];
    ssize_t count;
    int result = 0;

    while ((count = read(source_fd, buffer, sizeof(buffer))) > 0) {
        ssize_t written = 0;

        while (written < count) {
            ssize_t n = write(target_fd, buffer + written,
                               (size_t)(count - written));

            if (n <= 0) {
                perror("Unable to copy draft");
                result = -1;
                goto done;
            }

            written += n;
        }
    }

    if (count < 0) {
        perror("Unable to read original draft");
        result = -1;
    }

done:
    close(source_fd);
    return result;
}

/*
 * Build an attachment-bearing working draft beside the original.
 * The original remains untouched during MIME construction.
 */
static int build_working_draft(
    const char *draft_path,
    char **files,
    int file_count,
    char *working_path,
    size_t working_size)
{
    struct stat st;
    char template_path[8192];

    if (stat(draft_path, &st) == -1 || !S_ISREG(st.st_mode)) {
        perror("Unable to inspect original draft");
        return -1;
    }

    if (snprintf(template_path, sizeof(template_path),
                 "%s.powertools-XXXXXX", draft_path)
        >= (int)sizeof(template_path)) {
        fprintf(stderr, "Draft pathname is too long.\n");
        return -1;
    }

    int fd = mkstemp(template_path);

    if (fd == -1) {
        perror("Unable to create working draft");
        return -1;
    }

    if (fchmod(fd, st.st_mode & 0777) == -1) {
        perror("Unable to set working draft permissions");
        close(fd);
        unlink(template_path);
        return -1;
    }

    FILE *source = fopen(draft_path, "r");
    FILE *target = fdopen(fd, "w");

    if (source == NULL || target == NULL) {
        perror("Unable to open draft files");

        if (source != NULL)
            fclose(source);

        if (target != NULL)
            fclose(target);
        else
            close(fd);

        unlink(template_path);
        return -1;
    }

    char *line = NULL;
    size_t capacity = 0;
    ssize_t length;
    int found_separator = 0;
    int result = -1;

    while ((length = getline(&line, &capacity, source)) != -1) {
        if (strcmp(line, "--------\n") == 0 ||
            strcmp(line, "--------\r\n") == 0 ||
            strcmp(line, "--------") == 0) {

            for (int i = 0; i < file_count; i++) {
                if (strchr(files[i], '\n') || strchr(files[i], '\r')) {
                    fprintf(stderr, "Invalid attachment pathname.\n");
                    goto cleanup;
                }

                if (fprintf(target, "Attach: %s\n", files[i]) < 0)
                    goto cleanup;
            }

            found_separator = 1;
        }

        if (fwrite(line, 1, (size_t)length, target) != (size_t)length)
            goto cleanup;
    }

    if (ferror(source))
        goto cleanup;

    if (!found_separator) {
        fprintf(stderr, "Draft header separator was not found.\n");
        goto cleanup;
    }

    if (fflush(target) != 0 ||
        fsync(fileno(target)) != 0)
        goto cleanup;

    result = 0;

cleanup:
    free(line);
    fclose(source);

    if (fclose(target) != 0)
        result = -1;

    if (result != 0) {
        unlink(template_path);
        return -1;
    }

    snprintf(working_path, working_size, "%s", template_path);

    printf("\nBuilding MIME message...\n\n");
    fflush(stdout);

    char *args[] = {
        (char *)"mhbuild",
        working_path,
        NULL
    };

    result = run_program(MHBUILD_PATH, args);

    if (result != 0) {
        fprintf(stderr, "\nMIME construction failed.\n");
        unlink(working_path);
        return -1;
    }

    return 0;
}

/*
 * Send the original draft without attachments.
 * nmh handles successful draft cleanup.
 */
static int send_draft(const char *draft_path)
{
    printf("\nSending message...\n\n");
    fflush(stdout);

    char *args[] = {
        (char *)"send",
        (char *)"-nodraftfolder",
        (char *)"-verbose",
        (char *)draft_path,
        NULL
    };

    int result = run_program(SEND_PATH, args);

    if (result == 0)
        printf("\nMessage sent successfully.\n");
    else
        printf("\nSending failed. Your draft should remain available.\n");

    return result;
}

/*
 * Build the MIME version, preserve a backup, and temporarily
 * put the built message at the original draft pathname.
 *
 * On successful send, nmh removes the draft and we remove
 * the backup. On failure, restore the original draft.
 */
static int send_with_attachments(
    const char *draft_path,
    char **files,
    int file_count)
{
    char working_path[8192];
    char backup_path[8192];

    if (build_working_draft(
            draft_path, files, file_count,
            working_path, sizeof(working_path)) != 0) {
        return -1;
    }

    struct stat st;

    if (stat(draft_path, &st) == -1) {
        perror("Unable to inspect original draft");
        unlink(working_path);
        return -1;
    }

    if (snprintf(backup_path, sizeof(backup_path),
                 "%s.powertools-backup-XXXXXX", draft_path)
        >= (int)sizeof(backup_path)) {
        fprintf(stderr, "Draft pathname is too long.\n");
        unlink(working_path);
        return -1;
    }

    int backup_fd = mkstemp(backup_path);

    if (backup_fd == -1) {
        perror("Unable to create draft backup");
        unlink(working_path);
        return -1;
    }

    if (fchmod(backup_fd, st.st_mode & 0777) == -1 ||
        copy_file_to_fd(draft_path, backup_fd) != 0 ||
        fsync(backup_fd) == -1) {
        perror("Unable to preserve original draft");
        close(backup_fd);
        unlink(backup_path);
        unlink(working_path);
        return -1;
    }

    close(backup_fd);

    /* Replace the original draft with the MIME-built version. */
    if (rename(working_path, draft_path) == -1) {
        perror("Unable to install MIME draft");
        unlink(backup_path);
        unlink(working_path);
        return -1;
    }

    int result = send_draft(draft_path);

    if (result == 0) {
        unlink(backup_path);
        return 0;
    }

    printf("\nRestoring original non-MIME draft...\n");

    /*
     * nmh may leave the failed MIME draft in place.
     * Remove it before restoring the protected original.
     */
    if (unlink(draft_path) == -1 && errno != ENOENT) {
        perror("Unable to remove failed MIME draft");
        fprintf(stderr, "Original backup preserved at: %s\n",
                backup_path);
        return -1;
    }

    if (rename(backup_path, draft_path) == -1) {
        perror("Unable to restore original draft");
        fprintf(stderr, "Original backup preserved at: %s\n",
                backup_path);
        return -1;
    }

    printf("Original draft restored: %s\n", draft_path);
    return -1;
}

void mail_compose(void)
{
    char draft_path[4096];

    printf("\nStarting email composer...\n\n");
    fflush(stdout);

    int result = run_composer(draft_path, sizeof(draft_path));

    if (result == -1) {
        printf("\nUnable to run email composer.\n");
        return;
    }

    if (result == 0) {
        printf("\nNo saved draft path was reported by nmh.\n");
        return;
    }

    printf("\nDraft saved: %s\n", draft_path);

    char **selected_files = NULL;
    int selected_count = 0;

    int picker_result = mail_attachments_select(
        &selected_files,
        &selected_count
    );

    if (picker_result == -1) {
        printf("\nUnable to display attachment picker.\n");
        return;
    }

    if (picker_result == 0) {
        printf("\nDraft saved for later.\n");
        return;
    }

    if (selected_count == 0) {
        printf("\nSending without attachments.\n");
        send_draft(draft_path);
    } else {
        printf("\nSelected attachments:\n");

        for (int i = 0; i < selected_count; i++)
            printf("  %s\n", selected_files[i]);

        send_with_attachments(
            draft_path,
            selected_files,
            selected_count
        );
    }

    mail_attachments_free(selected_files, selected_count);
}

void mail_compose_draft(const char *draft_path)
{
    if (draft_path == NULL || draft_path[0] == '\0') {
        printf("\nInvalid draft path.\n");
        return;
    }

    printf("\nPreparing saved draft...\n\n");

    char **selected_files = NULL;
    int selected_count = 0;

    int picker_result = mail_attachments_select(
        &selected_files,
        &selected_count
    );

    if (picker_result == -1) {
        printf("\nUnable to display attachment picker.\n");
        return;
    }

    if (picker_result == 0) {
        printf("\nDraft retained for later.\n");
        return;
    }

    if (selected_count == 0) {
        printf("\nSending without attachments.\n");
        send_draft(draft_path);
    } else {
        printf("\nSelected attachments:\n");

        for (int i = 0; i < selected_count; i++)
            printf("  %s\n", selected_files[i]);

        send_with_attachments(
            draft_path,
            selected_files,
            selected_count
        );
    }

    mail_attachments_free(selected_files, selected_count);
}
