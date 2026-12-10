#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <errno.h>
#include <limits.h>
#include <termios.h>
#include <fcntl.h>
#include <poll.h>

#include "send_attachment.h"

#define FILENAME_SIZE 128

struct termios original_termios;
struct termios receiver_termios;

static int valid_filename(const char *name)
{
    size_t i;

    if (name[0] == '\0' ||
        strcmp(name, ".") == 0 ||
        strcmp(name, "..") == 0 ||
        name[0] == '.') {
        return 0;
    }

    for (i = 0; name[i] != '\0'; i++) {
        unsigned char c = (unsigned char)name[i];

        if (!isalnum(c) && c != '.' && c != '-' && c != '_') {
            return 0;
        }
    }

    return 1;
}

static void wait_for_enter(void)
{
    printf("\nPress Enter to return to Email...");
    fflush(stdout);

    while (getchar() != '\n' && !feof(stdin)) {
        /* Discard input. */
    }
}

static int write_all(int fd, const char *buffer, size_t length)
{
    size_t written = 0;

    while (written < length) {
        ssize_t n = write(fd, buffer + written, length - written);

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }

        if (n == 0) {
            return -1;
        }

        written += (size_t)n;
    }

    return 0;
}

void send_attachment(void)
{
    const char *home;
    char directory[PATH_MAX];
    char final_path[PATH_MAX];
    char staging_dir[PATH_MAX];
    char receive_path[PATH_MAX];
    char filename[FILENAME_SIZE];

    struct stat st;
    int receive_fd;
    int transfer_ok = 0;

    /*
     * Clear the newline left by the Email menu's scanf().
     */
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard remaining input. */
    }

    home = getenv("HOME");

    if (home == NULL) {
        printf("\nUnable to determine home directory.\n");
        wait_for_enter();
        return;
    }

    if (snprintf(
        directory,
        sizeof(directory),
        "%s/Mail/attachments",
        home
    ) >= (int)sizeof(directory)) {
    printf("\nAttachment directory path is too long.\n");
    wait_for_enter();
    return;
    }

    /*
     * Create the attachment directory if necessary.
     */
    if (stat(directory, &st) != 0) {
        if (errno != ENOENT || mkdir(directory, 0700) != 0) {
            perror("Unable to create attachment directory");
            wait_for_enter();
            return;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        printf("\nAttachment path is not a directory.\n");
        wait_for_enter();
        return;
    }

    printf(
        "\n"
        "========================================\n"
        "             Send Attachment            \n"
        "========================================\n"
        "\n"
        "Enter the filename to use on Linux.\n"
        "Do not include a directory path.\n"
        "\n"
        "Filename: "
    );

    fflush(stdout);

    /*
     * The Brother sends Backspace as Ctrl-H (0x08).
     * Temporarily configure the terminal to recognize it.
     */
    struct termios saved_input_termios;
    struct termios filename_termios;
    int erase_changed = 0;

    if (tcgetattr(STDIN_FILENO, &saved_input_termios) == 0) {
        filename_termios = saved_input_termios;
        filename_termios.c_cc[VERASE] = '\b';

        if (tcsetattr(
            STDIN_FILENO,
            TCSANOW,
            &filename_termios
        ) == 0) {
            erase_changed = 1;
        }
    }

    char *filename_result = fgets(filename, sizeof(filename), stdin);

    /*
     * Restore the original terminal settings.
     */
    if (erase_changed) {
        tcsetattr(
            STDIN_FILENO,
            TCSANOW,
            &saved_input_termios
        );
    }

    if (filename_result == NULL) {
        return;
    }
    
    filename[strcspn(filename, "\r\n")] = '\0';

    if (!valid_filename(filename)) {
        printf("\nInvalid filename.\n");
        wait_for_enter();
        return;
    }

    if (snprintf(
        final_path,
        sizeof(final_path),
        "%s/%s",
        directory,
        filename
    ) >= (int)sizeof(final_path)) {
    printf("\nAttachment filename is too long.\n");
    wait_for_enter();
    return;
    }

    /*
     * Refuse to overwrite an existing file.
     */
    if (lstat(final_path, &st) == 0) {
        printf("\nThat filename already exists.\n");
        wait_for_enter();
        return;
    }

    if (errno != ENOENT) {
        perror("\nUnable to check destination filename");
        wait_for_enter();
        return;
    }

    /*
     * Create a temporary staging directory.
     * The final attachment won't appear until the transfer succeeds.
     */
    if (snprintf(
        staging_dir,
        sizeof(staging_dir),
        "%s/.incoming-XXXXXX",
        directory
    ) >= (int)sizeof(staging_dir)) {
    printf("\nTemporary directory path is too long.\n");
    wait_for_enter();
    return;
    }

    if (mkdtemp(staging_dir) == NULL) {
        perror("\nUnable to create temporary directory");
        wait_for_enter();
        return;
    }

    if (snprintf(
        receive_path,
        sizeof(receive_path),
        "%s/payload.txt",
        staging_dir
    ) >= (int)sizeof(receive_path)) {
    printf("\nTemporary file path is too long.\n");
    rmdir(staging_dir);
    wait_for_enter();
    return;
    }

    printf(
        "\n"
        "========================================\n"
        "             Send Attachment            \n"
        "========================================\n"
        "\n"
        "1. Press ENTER below.\n"
        "2. Switch to Communications.\n"
        "3. Select Send ASCII (No Protocol).\n"
        "4. Select your document and send it.\n"
        "\n"
        "Start the Brother transfer after\n"
        "the Linux receiver is ready.\n"
        "\n"
        "Press ENTER to start receiver..."
    );

    fflush(stdout);
    getchar();

    /*
     * Save the current terminal configuration.
     */
    if (tcgetattr(STDIN_FILENO, &original_termios) != 0) {
        perror("\nUnable to read terminal settings");
        unlink(receive_path);
        rmdir(staging_dir);
        wait_for_enter();
        return;
    }

    /*
     * Configure the terminal for raw ASCII reception.
     */
    receiver_termios = original_termios;

    receiver_termios.c_iflag &= ~(
        IGNBRK | BRKINT | PARMRK | ISTRIP |
        INLCR | IGNCR | ICRNL | IXON | IXOFF | IXANY
    );

    receiver_termios.c_oflag &= ~OPOST;

    receiver_termios.c_lflag &= ~(
        ECHO | ECHONL | ICANON | ISIG | IEXTEN
    );

    receiver_termios.c_cc[VMIN] = 1;
    receiver_termios.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSANOW, &receiver_termios) != 0) {
        perror("\nUnable to configure terminal for reception");
        unlink(receive_path);
        rmdir(staging_dir);
        wait_for_enter();
        return;
    }

    /*
     * Create the incoming file exclusively.
     */
    receive_fd = open(
        receive_path,
        O_WRONLY | O_CREAT | O_EXCL,
        0600
    );

    if (receive_fd < 0) {
        perror("\nUnable to create incoming file");
        tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
        unlink(receive_path);
        rmdir(staging_dir);
        wait_for_enter();
        return;
    }

    printf("\nReceiver ready. Send the document now.\n");
    fflush(stdout);

    struct pollfd pfd = {
        .fd = STDIN_FILENO,
        .events = POLLIN
    };

    char buffer[256];
    ssize_t bytes_read;
    int poll_result;
    int first_byte_received = 0;
    int receive_error = 0;
    int previous_was_cr = 0;

    /*
     * Wait up to 60 seconds for the first byte.
     */
    poll_result = poll(&pfd, 1, 60000);

    if (poll_result <= 0) {
        if (poll_result == 0) {
            printf("\nTimed out waiting for the Brother.\n");
        } else {
            perror("\nError waiting for incoming data");
        }
        receive_error = 1;
    }

    /*
     * Receive data until the line has been quiet for 3 seconds.
     */
    while (!receive_error && poll_result > 0) {
        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            printf("\nSerial connection reported an error.\n");
            receive_error = 1;
            break;
        }

        if (pfd.revents & POLLIN) {
            bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));

            if (bytes_read < 0) {
                if (errno == EINTR) {
                    continue;
                }

                perror("\nError reading incoming data");
                receive_error = 1;
                break;
            }

            if (bytes_read == 0) {
                printf("\nSerial connection closed.\n");
                receive_error = 1;
                break;
            }

    first_byte_received = 1;

    char converted[sizeof(buffer)];
    size_t converted_length = 0;
    int end_of_file = 0;

    for (ssize_t i = 0; i < bytes_read; i++) {
        unsigned char c = (unsigned char)buffer[i];

        if (c == 0x1A) {
            end_of_file = 1;
            break;
        }

        /*
        * Suppress LF if it follows a CR,
        * even when the characters arrive in separate reads.
        */
        if (c == '\n' && previous_was_cr) {
            previous_was_cr = 0;
            continue;
        }

        if (c == '\r') {
            converted[converted_length++] = '\n';
            previous_was_cr = 1;
        } else {
            converted[converted_length++] = (char)c;
            previous_was_cr = 0;
        }
    }

    if (converted_length > 0 &&
        write_all(receive_fd, converted, converted_length) != 0) {
        perror("\nError writing attachment");
        receive_error = 1;
        break;
    }

    if (end_of_file) {
        break;
    }
        }

        poll_result = poll(&pfd, 1, 3000);

        if (poll_result < 0 && errno != EINTR) {
            perror("\nError waiting for incoming data");
            receive_error = 1;
            break;
        }
    }

    /*
     * Make sure the received data reaches disk.
     */
    if (fsync(receive_fd) != 0) {
        perror("\nUnable to flush incoming file");
        receive_error = 1;
    }

    close(receive_fd);

    /*
     * Restore the original terminal configuration.
     */
    if (tcsetattr(STDIN_FILENO, TCSANOW, &original_termios) != 0) {
        perror("\nUnable to restore terminal settings");
        receive_error = 1;
    }

    if (first_byte_received && !receive_error) {
        transfer_ok = 1;
    }

    /*
     * Publish the attachment only after successful receipt.
     * link() fails rather than overwriting an existing destination.
     */
    if (transfer_ok && stat(receive_path, &st) == 0) {

        if (link(receive_path, final_path) == 0) {
            chmod(final_path, 0600);
            unlink(receive_path);
            rmdir(staging_dir);

            printf(
                "\n\nAttachment received successfully!\n"
                "\nSaved as:\n%s\n",
                final_path
            );
        } else {
            perror("\nUnable to save attachment");
            unlink(receive_path);
            rmdir(staging_dir);
        }

    } else {
        printf(
            "\n\nTransfer was unsuccessful or cancelled.\n"
            "No attachment was saved.\n"
        );

        unlink(receive_path);
        rmdir(staging_dir);
    }

    wait_for_enter();
}