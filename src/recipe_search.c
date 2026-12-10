
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>

#include "recipe_search.h"
#include "recipes.h"
#include "recipe_viewer.h"

#define RECIPE_QUERY_MAX 128
#define RECIPE_RESULTS_PER_PAGE 10

static const char *recipe_scope_name(RecipeSearchScope scope)
{
    switch (scope)
    {
        case RECIPE_SEARCH_ALL:          return "All Fields";
        case RECIPE_SEARCH_TITLE:        return "Titles";
        case RECIPE_SEARCH_INGREDIENTS:  return "Ingredients";
        case RECIPE_SEARCH_INSTRUCTIONS: return "Instructions";
        default:                         return "Unknown";
    }
}


void recipe_search_menu(void)
{
    char query[RECIPE_QUERY_MAX];
    char input[32];

    RecipeSummary results[RECIPE_RESULTS_PER_PAGE + 1];

    size_t offset = 0;
    int count;
    int running = 1;
    RecipeSearchScope scope;

    /* Select search scope */
    printf("========================================\n");
    printf("           brother PowerTools\n");
    printf("             Recipe Search\n");
    printf("========================================\n");
    printf("\n");
    printf(" 1. All fields\n");
    printf(" 2. Titles\n");
    printf(" 3. Ingredients\n");
    printf(" 4. Instructions\n");
    printf(" B. Back\n");
    printf("\nSelect search scope: ");

    if (fgets(input, sizeof(input), stdin) == NULL)
        return;

    input[strcspn(input, "\n")] = '\0';

    if (strcasecmp(input, "b") == 0)
        return;

    switch (input[0])
    {
        case '1': scope = RECIPE_SEARCH_ALL; break;
        case '2': scope = RECIPE_SEARCH_TITLE; break;
        case '3': scope = RECIPE_SEARCH_INGREDIENTS; break;
        case '4': scope = RECIPE_SEARCH_INSTRUCTIONS; break;
        default:
            printf("Invalid search scope.\n");
            return;
    }

    /* Get search term */
    printf("\nSearch %s (B = Back): ", recipe_scope_name(scope));

    if (fgets(query, sizeof(query), stdin) == NULL)
        return;

    query[strcspn(query, "\n")] = '\0';

    if (strcasecmp(query, "b") == 0 || query[0] == '\0')
        return;

    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return;
    }

    while (running)
    {
        count = recipes_search_scoped(
            query,
            scope,
            results,
            RECIPE_RESULTS_PER_PAGE + 1,
            offset);

        if (count < 0)
        {
            printf("Recipe search failed.\n");
            break;
        }

        int displayed = count;

        if (displayed > RECIPE_RESULTS_PER_PAGE)
            displayed = RECIPE_RESULTS_PER_PAGE;

        printf("\nRECIPE SEARCH: %s\n", query);
        printf("Scope: %s\n\n", recipe_scope_name(scope));

        if (displayed == 0)
        {
            printf("No matching recipes found.\n");
            break;
        }

        for (int i = 0; i < displayed; i++)
        {
            printf("%2d. %-48.48s %4d %.12s\n",
                   i + 1,
                   results[i].title,
                   results[i].servings,
                   results[i].servings_unit);
        }

        printf("\nResults %zu-%zu",
               offset + 1,
               offset + (size_t)displayed);

        printf("\nN = Next  P = Previous  B = Back");
        printf("\nSelect recipe number: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            break;

        input[strcspn(input, "\n")] = '\0';

        if (strlen(input) == 1)
        {
            char command = (char)tolower((unsigned char)input[0]);

            if (command == 'b')
                break;

            if (command == 'n')
            {
                if (count > RECIPE_RESULTS_PER_PAGE)
                    offset += RECIPE_RESULTS_PER_PAGE;
                continue;
            }

            if (command == 'p')
            {
                if (offset >= RECIPE_RESULTS_PER_PAGE)
                    offset -= RECIPE_RESULTS_PER_PAGE;
                continue;
            }
        }

        char *endptr;
        long selection = strtol(input, &endptr, 10);

        if (*input == '\0' || *endptr != '\0' ||
            selection < 1 || selection > displayed)
        {
            printf("Invalid selection.\n");
            continue;
        }

        recipe_viewer_show(results[selection - 1].id);
    }

    recipes_close();
}

#define RECIPE_CATEGORY_PAGE_SIZE 10

static void free_category_names(char **names, int count)
{
    for (int i = 0; i < count; i++)
        free(names[i]);
}

static void browse_category_recipes(const char *category)
{
    RecipeSummary results[RECIPE_RESULTS_PER_PAGE + 1];
    char input[32];
    size_t offset = 0;

    while (1)
    {
        int count = recipes_search_category(
            category,
            results,
            RECIPE_RESULTS_PER_PAGE + 1,
            offset);

        if (count < 0)
        {
            printf("Category search failed.\n");
            return;
        }

        int displayed = count;

        if (displayed > RECIPE_RESULTS_PER_PAGE)
            displayed = RECIPE_RESULTS_PER_PAGE;

        printf("\nCATEGORY: %s\n\n", category);

        if (displayed == 0)
        {
            printf("No recipes found.\n");
            return;
        }

        for (int i = 0; i < displayed; i++)
        {
            printf("%2d. %-48.48s %4d %.12s\n",
                   i + 1,
                   results[i].title,
                   results[i].servings,
                   results[i].servings_unit);
        }

        printf("\nResults %zu-%zu",
               offset + 1,
               offset + (size_t)displayed);

        printf("\nN = Next  P = Previous  B = Categories");
        printf("\nSelect recipe number: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
            return;

        input[strcspn(input, "\n")] = '\0';

        if (strlen(input) == 1)
        {
            char command = (char)tolower((unsigned char)input[0]);

            if (command == 'b')
                return;

            if (command == 'n')
            {
                if (count > RECIPE_RESULTS_PER_PAGE)
                    offset += RECIPE_RESULTS_PER_PAGE;
                continue;
            }

            if (command == 'p')
            {
                if (offset >= RECIPE_RESULTS_PER_PAGE)
                    offset -= RECIPE_RESULTS_PER_PAGE;
                continue;
            }
        }

        char *endptr;
        long selection = strtol(input, &endptr, 10);

        if (*input == '\0' || *endptr != '\0' ||
            selection < 1 || selection > displayed)
        {
            printf("Invalid selection.\n");
            continue;
        }

        recipe_viewer_show(results[selection - 1].id);
    }
}

void recipe_category_menu(void)
{
    char input[32];

    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return;
    }

    size_t offset = 0;

    while (1)
    {
        char *categories[RECIPE_CATEGORY_PAGE_SIZE + 1] = {0};

        int count = recipes_get_categories(
            categories,
            RECIPE_CATEGORY_PAGE_SIZE + 1,
            offset);

        if (count < 0)
        {
            printf("Unable to retrieve categories.\n");
            break;
        }

        int displayed = count;

        if (displayed > RECIPE_CATEGORY_PAGE_SIZE)
            displayed = RECIPE_CATEGORY_PAGE_SIZE;

        printf("========================================\n");
        printf("           brother PowerTools\n");
        printf("           Recipe Categories\n");
        printf("========================================\n");
        printf("\n");
        
        for (int i = 0; i < displayed; i++)
            printf("%2d. %s\n", i + 1, categories[i]);

        if (displayed == 0)
            printf("No categories found.\n");

        printf("\nCategories %zu-%zu",
               offset + 1,
               offset + (size_t)displayed);

        printf("\nN = Next  P = Previous  B = Back");
        printf("\nSelect category: ");

        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            free_category_names(categories, count);
            break;
        }

        input[strcspn(input, "\n")] = '\0';

        if (strlen(input) == 1)
        {
            char command = (char)tolower((unsigned char)input[0]);

            if (command == 'b')
            {
                free_category_names(categories, count);
                break;
            }

            if (command == 'n')
            {
                if (count > RECIPE_CATEGORY_PAGE_SIZE)
                    offset += RECIPE_CATEGORY_PAGE_SIZE;

                free_category_names(categories, count);
                continue;
            }

            if (command == 'p')
            {
                if (offset >= RECIPE_CATEGORY_PAGE_SIZE)
                    offset -= RECIPE_CATEGORY_PAGE_SIZE;

                free_category_names(categories, count);
                continue;
            }
        }

        char *endptr;
        long selection = strtol(input, &endptr, 10);

        if (*input == '\0' || *endptr != '\0' ||
            selection < 1 || selection > displayed)
        {
            printf("Invalid selection.\n");
            free_category_names(categories, count);
            continue;
        }

        char selected_category[RECIPE_CATEGORY_MAX];

        snprintf(selected_category,
                 sizeof(selected_category),
                 "%s",
                 categories[selection - 1]);

        free_category_names(categories, count);

        browse_category_recipes(selected_category);
    }

    recipes_close();
}

