
#include <stdio.h>

#include "recipes.h"

#define TEST_RESULTS 10

static void run_scope_test(const char *label,
                           const char *query,
                           RecipeSearchScope scope)
{
    RecipeSummary results[TEST_RESULTS];

    printf("\n%s: \"%s\"\n", label, query);
    printf("----------------------------------------\n");

    int count = recipes_search_scoped(
        query,
        scope,
        results,
        TEST_RESULTS,
        0);

    if (count < 0)
    {
        printf("Search failed.\n");
        return;
    }

    if (count == 0)
    {
        printf("No results found.\n");
        return;
    }

    printf("%d result(s):\n\n", count);

    for (int i = 0; i < count; i++)
    {
        printf("%2d. %-48.48s %4d %.12s\n",
               i + 1,
               results[i].title,
               results[i].servings,
               results[i].servings_unit);
    }
}

int main(void)
{
    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return 1;
    }

    run_scope_test("TITLE SEARCH",
                   "chocolate",
                   RECIPE_SEARCH_TITLE);

    run_scope_test("INGREDIENT SEARCH",
                   "chocolate",
                   RECIPE_SEARCH_INGREDIENTS);

    run_scope_test("INSTRUCTION SEARCH",
                   "Barney",
                   RECIPE_SEARCH_INSTRUCTIONS);

    run_scope_test("ALL-FIELDS SEARCH",
                   "Barney",
                   RECIPE_SEARCH_ALL);

    recipes_close();

    return 0;
}
