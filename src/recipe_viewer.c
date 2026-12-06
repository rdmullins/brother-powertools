#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <termios.h>
#include <unistd.h>

#include "recipes.h"
#include "recipe_viewer.h"

#define RECIPE_WIDTH 79
#define COLUMN_WIDTH 38
#define INGREDIENT_LIMIT 256
#define SECTION_LIMIT 128
#define RECIPE_PAGE_LINES 17
#define RECIPE_RENDER_MAX_LINES 4096

typedef struct {
    char lines[RECIPE_RENDER_MAX_LINES][RECIPE_WIDTH + 1];
    int count;
} RecipeDisplay;

/*
 * Format an ingredient quantity.
 *
 * Examples:
 *   2 c
 *   1 1/2 c
 *   1/4 ts
 *   (no quantity)
 */
static void format_quantity(const RecipeIngredient *item,
                            char *buffer,
                            size_t buffer_size)
{
    char quantity[32] = "";

    if (item->amount_int > 0)
    {
        snprintf(quantity, sizeof(quantity), "%d",
                 item->amount_int);
    }

    if (item->amount_num > 0 && item->amount_denom > 0)
    {
        char fraction[24];

        snprintf(fraction, sizeof(fraction), "%s%d/%d",
                 quantity[0] ? " " : "",
                 item->amount_num,
                 item->amount_denom);

        strncat(quantity, fraction,
                sizeof(quantity) - strlen(quantity) - 1);
    }

char unit[RECIPE_UNIT_MAX];

snprintf(unit, sizeof(unit), "%s", item->unit);

/* Remove trailing whitespace from the unit. */
size_t len = strlen(unit);

while (len > 0 && unit[len - 1] == ' ')
{
    unit[--len] = '\0';
}

if (quantity[0] && unit[0])
{
    snprintf(buffer, buffer_size, "%s %s",
             quantity, unit);
}
else if (quantity[0])
{
    snprintf(buffer, buffer_size, "%s", quantity);
}
else
{
    buffer[0] = '\0';
}
}

static int wrap_instruction_text(const char *text,
                                 char lines[][RECIPE_WIDTH + 1],
                                 int max_lines)
{
    int count = 0;
    const char *p = text;

    if (*p == '\0') {
        lines[count][0] = '\0';
        return 1;
    }

    while (*p && count < max_lines) {
        int used = 0;

        while (*p && isspace((unsigned char)*p))
            p++;

        if (*p == '\0')
            break;

        while (*p && used < RECIPE_WIDTH) {
            int word_length = 0;

            while (p[word_length] &&
                   !isspace((unsigned char)p[word_length]))
                word_length++;

            if (used > 0 && used + 1 + word_length > RECIPE_WIDTH)
                break;

            if (used > 0)
                lines[count][used++] = ' ';

            if (word_length > RECIPE_WIDTH - used)
                word_length = RECIPE_WIDTH - used;

            memcpy(&lines[count][used], p, word_length);
            used += word_length;
            p += word_length;

            if (*p && !isspace((unsigned char)*p))
                break;

            while (*p && isspace((unsigned char)*p))
                p++;
        }

        lines[count][used] = '\0';
        count++;
    }

    return count;
}

static int render_instructions(RecipeInstruction *items,
                               int count,
                               RecipeSection *sections,
                               int section_count,
                               RecipeDisplay *display)
{
    display->count = 0;
    int section_index = 0;

    for (int i = 0; i < count; i++) {
        /* Insert section headings before their corresponding lines. */
        while (section_index < section_count &&
               sections[section_index].line <= items[i].line) {
            if (display->count >= RECIPE_RENDER_MAX_LINES)
                return -1;

            snprintf(display->lines[display->count],
                     RECIPE_WIDTH + 1,
                     "%.79s",
                     sections[section_index].title);

            display->count++;
            section_index++;
        }

        /* Preserve blank instruction lines and wrap nonblank ones. */
        int remaining = RECIPE_RENDER_MAX_LINES - display->count;

        if (remaining <= 0)
            return -1;

        int wrapped = wrap_instruction_text(
            items[i].text,
            &display->lines[display->count],
            remaining);

        if (wrapped < 0)
            return -1;

        display->count += wrapped;
    }

    /* Include any remaining section headings. */
    while (section_index < section_count) {
        if (display->count >= RECIPE_RENDER_MAX_LINES)
            return -1;

        snprintf(display->lines[display->count],
                 RECIPE_WIDTH + 1,
                 "%.79s",
                 sections[section_index].title);

        display->count++;
        section_index++;
    }

    return 0;
}

/*
 * Build a printable ingredient line.
 */
static void format_ingredient(const RecipeIngredient *item,
                              char *buffer,
                              size_t buffer_size)
{
    char quantity[32];

    format_quantity(item, quantity, sizeof(quantity));

    if (quantity[0])
    {
        snprintf(buffer, buffer_size, "%s %s",
                 quantity, item->name);
    }
    else
    {
        snprintf(buffer, buffer_size, "%s", item->name);
    }
}

#define INGREDIENT_WRAP_LINES 16

static int wrap_text(const char *text,
                     char lines[][COLUMN_WIDTH + 1],
                     int max_lines)
{
    const char *p = text;
    int count = 0;

    while (*p && count < max_lines)
    {
        size_t length = 0;
        size_t last_space = 0;

        while (*p == ' ' || *p == '\t')
            p++;

        if (*p == '\0')
            break;

        while (p[length] != '\0' &&
               p[length] != '\n' &&
               length < COLUMN_WIDTH)
        {
            if (p[length] == ' ' || p[length] == '\t')
                last_space = length;

            length++;
        }

        if (p[length] != '\0' &&
            p[length] != '\n' &&
            last_space > 0)
        {
            length = last_space;
        }

        memcpy(lines[count], p, length);
        lines[count][length] = '\0';

        count++;
        p += length;
    }

    if (count == 0)
    {
        lines[0][0] = '\0';
        count = 1;
    }

    return count;
}

/*
 * Display ingredients in two columns.
 *
 * This first version is intended to establish the layout.
 * Long entries are not yet wrapped; pagination comes next.
 */
static int render_ingredients(RecipeIngredient *items,
                             int count,
                             RecipeSection *sections,
                             int section_count,
                             RecipeDisplay *display)
{
    int midpoint = (count + 1) / 2;
    int left_index = 0;
    int right_index = midpoint;
    int left_section = 0;
    int right_section = 0;

    display->count = 0;

    while (left_index < midpoint || right_index < count)
    {
        char left_text[RECIPE_INGREDIENT_MAX + 48] = "";
        char right_text[RECIPE_INGREDIENT_MAX + 48] = "";

        char left_lines[INGREDIENT_WRAP_LINES][COLUMN_WIDTH + 1];
        char right_lines[INGREDIENT_WRAP_LINES][COLUMN_WIDTH + 1];

        int left_count = 0;
        int right_count = 0;
        int rows;
        int row;
        int left_heading = 0;
        int right_heading = 0;

        if (left_index < midpoint)
        {
            while (left_section < section_count &&
                   sections[left_section].line <=
                   items[left_index].line)
            {
                if (sections[left_section].line ==
                    items[left_index].line)
                    left_heading = 1;

                left_section++;
            }

            format_ingredient(&items[left_index],
                              left_text, sizeof(left_text));

            left_count = wrap_text(left_text,
                                   left_lines,
                                   INGREDIENT_WRAP_LINES);
        }

        if (right_index < count)
        {
            while (right_section < section_count &&
                   sections[right_section].line <=
                   items[right_index].line)
            {
                if (sections[right_section].line ==
                    items[right_index].line)
                    right_heading = 1;

                right_section++;
            }

            format_ingredient(&items[right_index],
                              right_text, sizeof(right_text));

            right_count = wrap_text(right_text,
                                    right_lines,
                                    INGREDIENT_WRAP_LINES);
        }

        rows = left_count + left_heading;

        if (right_count + right_heading > rows)
            rows = right_count + right_heading;

        for (row = 0; row < rows; row++)
        {
            const char *left = "";
            const char *right = "";

            if (left_heading && row == 0)
                left = sections[left_section - 1].title;
            else if (row >= left_heading &&
                     row - left_heading < left_count)
                left = left_lines[row - left_heading];

            if (right_heading && row == 0)
                right = sections[right_section - 1].title;
            else if (row >= right_heading &&
                     row - right_heading < right_count)
                right = right_lines[row - right_heading];

            if (display->count >= RECIPE_RENDER_MAX_LINES)
                return -1;

            snprintf(display->lines[display->count],
                     RECIPE_WIDTH + 1,
                     "%-38.38s   %.38s",
                     left, right);

            display->count++;
        }

        if (left_index < midpoint)
            left_index++;

        if (right_index < count)
            right_index++;
    }

    return 0;
}

static struct termios recipe_original_terminal;
static int recipe_terminal_changed = 0;

static int recipe_enable_raw_mode(void)
{
    struct termios raw;

    if (!isatty(STDIN_FILENO))
        return -1;

    if (tcgetattr(STDIN_FILENO, &recipe_original_terminal) != 0)
        return -1;

    raw = recipe_original_terminal;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0)
        return -1;

    recipe_terminal_changed = 1;
    return 0;
}

static void recipe_disable_raw_mode(void)
{
    if (recipe_terminal_changed)
    {
        tcsetattr(STDIN_FILENO,
                  TCSAFLUSH,
                  &recipe_original_terminal);

        recipe_terminal_changed = 0;
    }
}

static int recipe_read_key(void)
{
    unsigned char key;

    if (read(STDIN_FILENO, &key, 1) != 1)
        return EOF;

    return key;
}

static int display_recipe_pages(const RecipeSummary *recipe,
                                const RecipeDisplay *ingredients,
                                const RecipeDisplay *instructions)
{
    const RecipeDisplay *display = ingredients;
    const char *section_title = "INGREDIENTS";

    int page = 0;
    int key;

    if (recipe_enable_raw_mode() != 0)
    {
        printf("Unable to configure terminal.\n");
        return -1;
    }

    while (1)
    {
        int total_pages =
            (display->count + RECIPE_PAGE_LINES - 1) /
            RECIPE_PAGE_LINES;

        int start;
        int end;

        if (total_pages == 0)
            total_pages = 1;

        if (page >= total_pages)
            page = total_pages - 1;

        start = page * RECIPE_PAGE_LINES;
        end = start + RECIPE_PAGE_LINES;

        if (end > display->count)
            end = display->count;

        printf("\n%s\n", recipe->title);
        printf("%d %s\n\n",
               recipe->servings,
               recipe->servings_unit);

        printf("%s\n", section_title);
        printf("----------------------------------------"
               "---------------------------------------\n");

        for (int i = start; i < end; i++)
            printf("%s\n", display->lines[i]);

        printf("\nPAGE %d OF %d  "
               "SPACE=Next P=Previous G=Ingredients "
               "I=Instructions B=Back\n",
               page + 1, total_pages);

        fflush(stdout);

        key = recipe_read_key();

        if (key == EOF || tolower((unsigned char)key) == 'b')
            break;

        if (key == ' ' && page + 1 < total_pages)
            page++;

        if (tolower((unsigned char)key) == 'p' && page > 0)
            page--;

        if (tolower((unsigned char)key) == 'g')
        {
            display = ingredients;
            section_title = "INGREDIENTS";
            page = 0;
        }

        if (tolower((unsigned char)key) == 'i')
        {
            display = instructions;
            section_title = "INSTRUCTIONS";
            page = 0;
        }
    }

    recipe_disable_raw_mode();
    return 0;
}

/*
 * Display a recipe's ingredients and instructions.
 */
int recipe_viewer_show(int recipe_id)
{
    RecipeSummary recipe;
    RecipeIngredient ingredients[INGREDIENT_LIMIT];
    RecipeSection sections[SECTION_LIMIT];
    RecipeInstruction instructions[256];
    RecipeSection instruction_sections[SECTION_LIMIT];

    RecipeDisplay ingredient_display;
    RecipeDisplay instruction_display;

    int count;
    int section_count;
    int instruction_count;
    int instruction_section_count;

    if (recipes_get_by_id(recipe_id, &recipe) != 0)
    {
        printf("Unable to retrieve recipe.\n");
        return -1;
    }

    count = recipes_get_ingredients(
        recipe_id, ingredients, INGREDIENT_LIMIT);

    if (count < 0)
    {
        printf("Unable to retrieve ingredients.\n");
        return -1;
    }

    section_count = recipes_get_ingredient_sections(
        recipe_id, sections, SECTION_LIMIT);

    if (section_count < 0)
    {
        printf("Unable to retrieve ingredient sections.\n");
        return -1;
    }

    instruction_count = recipes_get_instructions(
        recipe_id, instructions, 256);

    if (instruction_count < 0)
    {
        printf("Unable to retrieve instructions.\n");
        return -1;
    }

    instruction_section_count = recipes_get_instruction_sections(
        recipe_id, instruction_sections, SECTION_LIMIT);

    if (instruction_section_count < 0)
    {
        printf("Unable to retrieve instruction sections.\n");
        return -1;
    }

    if (render_ingredients(
            ingredients, count,
            sections, section_count,
            &ingredient_display) != 0)
    {
        printf("Unable to render recipe ingredients.\n");
        return -1;
    }

    if (render_instructions(
            instructions, instruction_count,
            instruction_sections, instruction_section_count,
            &instruction_display) != 0)
    {
        printf("Unable to render recipe instructions.\n");
        return -1;
    }

    return display_recipe_pages(
        &recipe, &ingredient_display, &instruction_display);
}