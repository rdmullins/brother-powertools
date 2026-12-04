
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "recipe_search.h"
#include "recipes.h"
#include "recipe_viewer.h"

#define RECIPE_QUERY_MAX 128
#define RECIPE_RESULTS_PER_PAGE 10

void recipe_search_menu(void)
{
    char query[RECIPE_QUERY_MAX];
    char input[32];

    RecipeSummary results[RECIPE_RESULTS_PER_PAGE + 1];

    size_t offset = 0;
    int count;
    int running = 1;

    printf("\nRECIPE SEARCH\n");
    printf("------------------------\n");
    printf("Search by title: ");

    if (fgets(query, sizeof(query), stdin) == NULL)
        return;

    query[strcspn(query, "\n")] = '\0';

    if (query[0] == '\0')
        return;

    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return;
    }

    while (running)
    {
        count = recipes_search_title(
            query,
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

        printf("\nRECIPE SEARCH: %s\n\n", query);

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
