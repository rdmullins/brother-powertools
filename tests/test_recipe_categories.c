
#include <stdio.h>
#include <stdlib.h>

#include "recipes.h"

#define TEST_CATEGORY_COUNT 20

static void test_category_page(size_t offset)
{
    char *categories[TEST_CATEGORY_COUNT] = {0};

    int count = recipes_get_categories(
        categories,
        TEST_CATEGORY_COUNT,
        offset);

    if (count < 0)
    {
        printf("Category retrieval failed.\n");
        return;
    }

    printf("\nCategories %zu-%zu\n",
           offset + 1,
           offset + (size_t)count);

    printf("----------------------------------------\n");

    for (int i = 0; i < count; i++)
    {
        printf("%2d. %s\n", i + 1, categories[i]);
        free(categories[i]);
    }

    if (count == 0)
        printf("No categories found.\n");
}

int main(void)
{
    if (recipes_open(NULL) != 0)
    {
        printf("Unable to open recipe database.\n");
        return 1;
    }

    test_category_page(0);
    test_category_page(TEST_CATEGORY_COUNT);

    recipes_close();

    return 0;
}
