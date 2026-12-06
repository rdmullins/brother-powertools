
#ifndef RECIPES_H
#define RECIPES_H

#include <sqlite3.h>
#include <stddef.h>

#define RECIPE_DB_ENV "POWERTOOLS_RECIPE_DB"
#define RECIPE_TITLE_MAX 256

typedef struct {
    int id;
    char title[RECIPE_TITLE_MAX];
    int servings;
    char servings_unit[64];
} RecipeSummary;

/* Database lifecycle */
int recipes_open(const char *filename);
void recipes_close(void);

/* Retrieve an individual recipe */
int recipes_get_by_id(int id, RecipeSummary *result);

/* Search */
int recipes_search_title(const char *query,
                         RecipeSummary *results,
                         size_t max_results,
                         size_t offset);

int recipes_search_keyword(const char *query,
                           RecipeSummary *results,
                           size_t max_results,
                           size_t offset);

int recipes_search_category(const char *category,
                            RecipeSummary *results,
                            size_t max_results,
                            size_t offset);

int recipes_search_ingredient(const char *ingredient,
                              RecipeSummary *results,
                              size_t max_results);

/* Category and ingredient browsing */
int recipes_get_categories(char **names,
                           size_t max_results,
                           size_t offset);
int recipes_get_popular_ingredients(char **names, size_t max_results);
#define RECIPE_INGREDIENT_MAX 256
#define RECIPE_UNIT_MAX 8

typedef struct {
    int line;
    int amount_int;
    int amount_num;
    int amount_denom;
    char unit[RECIPE_UNIT_MAX];
    char name[RECIPE_INGREDIENT_MAX];
} RecipeIngredient;

int recipes_get_ingredients(int recipe_id,
                            RecipeIngredient *results,
                            size_t max_results);

#define RECIPE_SECTION_MAX 128

typedef enum {
    RECIPE_SEARCH_ALL = 0,
    RECIPE_SEARCH_TITLE,
    RECIPE_SEARCH_INGREDIENTS,
    RECIPE_SEARCH_INSTRUCTIONS
} RecipeSearchScope;

typedef struct {
    int line;
    char title[RECIPE_SECTION_MAX];
} RecipeSection;

int recipes_get_ingredient_sections(int recipe_id,
                                    RecipeSection *results,
                                    size_t max_results);

#define RECIPE_INSTRUCTION_MAX 2048

typedef struct {
    int line;
    char text[RECIPE_INSTRUCTION_MAX];
} RecipeInstruction;

int recipes_search_scoped(const char *query,
                          RecipeSearchScope scope,
                          RecipeSummary *results,
                          size_t max_results,
                          size_t offset);

int recipes_get_instructions(int recipe_id,
                             RecipeInstruction *results,
                             size_t max_results);

int recipes_get_instruction_sections(int recipe_id,
                                     RecipeSection *results,
                                     size_t max_results);
#endif
