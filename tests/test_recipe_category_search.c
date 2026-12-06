
#include <stdio.h>

#include "recipes.h"

static void test_category(const char *category, size_t offset)
{
    RecipeSummary results[10];

    printf("\nCATEGORY: %s (offset %zu)\n", category, offset);
    printf("----------------------------------------\n");

    int count = recipes_search_category(
        category,
        results,
        10,
        offset);

    if (count < 0)
    {
        printf("Category search failed.\n");
        return;
    }

    printf("%d recipe(s) returned (maximum 10)\n\n", count);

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

    test_category("Main dish", 0);
    test_category("Main dish", 10);
    test_category("Italian", 0);
    test_category("* try me", 0);

    recipes_close();

    return 0;
}
