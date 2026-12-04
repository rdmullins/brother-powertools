#include <stdio.h>
#include "recipes.h"

int main(void)
{
    RecipeSummary results[10];

    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return 1;
    }

int count = recipes_search_title("chocolate", results, 10, 10);

    if (count < 0)
    {
        printf("Search failed.\n");
        recipes_close();
        return 1;
    }

    printf("\nCHOCOLATE SEARCH: %d results\n\n", count);

    for (int i = 0; i < count; i++)
    {
        printf("%2d. %-45s %d %s\n",
               i + 1,
               results[i].title,
               results[i].servings,
               results[i].servings_unit);
    }

    recipes_close();
    return 0;
}