#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "text_wrap.h"

/*
 * Write text with word wrapping.
 *
 * Words are never split. A word longer than the requested width
 * is allowed to extend beyond the margin.
 */
int text_wrap(FILE *output, const char *text, size_t width)
{
    size_t column = 0;
    const char *p;

    if (output == NULL || text == NULL || width == 0)
        return -1;

    p = text;

    while (*p != '\0')
    {
        /* Preserve paragraph breaks and explicit newlines. */
        if (*p == '\n')
        {
            if (fputc('\n', output) == EOF)
                return -1;

            column = 0;
            p++;
            continue;
        }

        /* Skip spaces and tabs at the beginning of a line. */
        if (column == 0)
        {
            while (*p == ' ' || *p == '\t')
                p++;

            if (*p == '\0')
                break;

            if (*p == '\n')
                continue;
        }

        /* Find the next word. */
        {
            const char *word_start = p;
            size_t word_length;

            while (*p != '\0' &&
                   *p != '\n' &&
                   !isspace((unsigned char)*p))
                p++;

            word_length = (size_t)(p - word_start);

            if (word_length == 0)
            {
                p++;
                continue;
            }

            /* Wrap before the word if it will not fit. */
            if (column > 0 &&
                column + 1 + word_length > width)
            {
                if (fputc('\n', output) == EOF)
                    return -1;

                column = 0;
            }

            /* Separate words with one space. */
            if (column > 0)
            {
                if (fputc(' ', output) == EOF)
                    return -1;

                column++;
            }

            if (fwrite(word_start, 1, word_length, output) != word_length)
                return -1;

            column += word_length;
        }
    }

    return ferror(output) ? -1 : 0;
}
