
#include <stdio.h>

#include "recipes.h"
#include "recipe_viewer.h"
int main(void)
{
    RecipeSummary recipe;

    if (recipes_open(NULL) != 0) {
        fprintf(stderr, "Database connection failed.\n");
        return 1;
    }

    int rc = recipes_get_by_id(36, &recipe);

    if (rc != 0) {
        fprintf(stderr, "Recipe lookup failed: %d\n", rc);
        recipes_close();
        return 1;
    }

    printf("Recipe ID: %d\n", recipe.id);
    printf("Title:     %s\n", recipe.title);
    printf("Servings:  %d %s\n",
           recipe.servings, recipe.servings_unit);

RecipeIngredient ingredients[100];

int count = recipes_get_ingredients(
    recipe.id, ingredients, 100
);

if (count < 0) {
    fprintf(stderr, "Ingredient retrieval failed.\n");
    recipes_close();
    return 1;
}

printf("\nINGREDIENTS (%d)\n", count);

for (int i = 0; i < count; i++) {
    RecipeIngredient *item = &ingredients[i];

    printf("%2d. ", item->line);

    if (item->amount_int != 0)
        printf("%d", item->amount_int);

    if (item->amount_num != 0) {
        if (item->amount_int != 0)
            printf(" ");

        printf("%d/%d",
               item->amount_num,
               item->amount_denom);
    }

    printf(" %s %s\n", item->unit, item->name);
}


           

RecipeSection sections[20];

int section_count = recipes_get_ingredient_sections(
    245608, sections, 20
);

if (section_count < 0) {
    fprintf(stderr, "Section retrieval failed.\n");
    recipes_close();
    return 1;
}

printf("\nINGREDIENT SECTIONS (%d)\n", section_count);

for (int i = 0; i < section_count; i++) {
    printf("%d: %s\n",
           sections[i].line,
           sections[i].title);
}

RecipeInstruction instructions[100];

int instruction_count = recipes_get_instructions(
    36, instructions, 100
);

if (instruction_count < 0) {
    fprintf(stderr, "Instruction retrieval failed.\n");
    recipes_close();
    return 1;
}

printf("\nINSTRUCTIONS (%d)\n", instruction_count);

for (int i = 0; i < instruction_count; i++) {
    printf("%2d: %s\n",
           instructions[i].line,
           instructions[i].text);
}
RecipeSection instruction_sections[20];

int instruction_section_count = recipes_get_instruction_sections(
    36, instruction_sections, 20
);

if (instruction_section_count < 0) {
    fprintf(stderr, "Instruction section retrieval failed.\n");
    recipes_close();
    return 1;
}

printf("\nINSTRUCTION SECTIONS (%d)\n", instruction_section_count);

for (int i = 0; i < instruction_section_count; i++) {
    printf("%d: %s\n",
           instruction_sections[i].line,
           instruction_sections[i].title);
}

printf("\nPress ENTER to display the recipe...");
getchar();

recipe_viewer_show(245608);

    recipes_close();
    return 0;
}
