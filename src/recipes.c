
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "recipes.h"

static sqlite3 *recipe_db = NULL;

int recipes_open(const char *filename)
{
    char default_path[512];
    const char *path = filename;

    if (recipe_db != NULL)
        return 0;

    if (path == NULL || path[0] == '\0') {
        path = getenv(RECIPE_DB_ENV);
    }

    if (path == NULL || path[0] == '\0') {
        const char *home = getenv("HOME");

        if (home == NULL) {
            fprintf(stderr, "Recipe database: HOME is not set.\n");
            return -1;
        }

        snprintf(default_path, sizeof(default_path),
                 "%s/.local/share/anymeal/anymeal.sqlite", home);

        path = default_path;
    }

    int rc = sqlite3_open_v2(
        path,
        &recipe_db,
        SQLITE_OPEN_READONLY,
        NULL
    );

    if (rc != SQLITE_OK) {
        fprintf(stderr, "Unable to open recipe database: %s\n",
                recipe_db ? sqlite3_errmsg(recipe_db) : "Unknown error");

        sqlite3_close(recipe_db);
        recipe_db = NULL;
        return -1;
    }

    return 0;
}

void recipes_close(void)
{
    if (recipe_db != NULL) {
        sqlite3_close(recipe_db);
        recipe_db = NULL;
    }
}

int recipes_search_keyword(const char *query,
                           RecipeSummary *results,
                           size_t max_results,
                           size_t offset)
{
    sqlite3_stmt *stmt;

    const char *sql =
        "SELECT r.id, r.title, r.servings, r.servingsunit "
        "FROM recipes r "
        "WHERE "
        "instr(lower(r.title), lower(?)) > 0 "
        "OR EXISTS ("
        "    SELECT 1 FROM ingredient i "
        "    JOIN ingredients ing ON ing.id = i.ingredientid "
        "    WHERE i.recipeid = r.id "
        "    AND instr(lower(ing.name), lower(?)) > 0 "
        ") "
        "OR EXISTS ("
        "    SELECT 1 FROM instruction ins "
        "    WHERE ins.recipeid = r.id "
        "    AND instr(lower(ins.txt), lower(?)) > 0 "
        ") "
        "ORDER BY r.title COLLATE NOCASE "
        "LIMIT ? OFFSET ?;";

    int count = 0;

    if (!recipe_db || !query || !results || max_results == 0)
        return -1;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK)
        return -1;

    sqlite3_bind_text(stmt, 1, query, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, query, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, query, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, (int)max_results);
    sqlite3_bind_int64(stmt, 5, (sqlite3_int64)offset);

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        results[count].id = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 RECIPE_TITLE_MAX,
                 "%s",
                 sqlite3_column_text(stmt, 1));

        results[count].servings = sqlite3_column_int(stmt, 2);

        snprintf(results[count].servings_unit,
                 sizeof(results[count].servings_unit),
                 "%s",
                 sqlite3_column_text(stmt, 3));

        count++;
    }

    sqlite3_finalize(stmt);

    return count;
}

int recipes_search_scoped(const char *query,
                          RecipeSearchScope scope,
                          RecipeSummary *results,
                          size_t max_results,
                          size_t offset)
{
    if (!recipe_db || !query || !results || max_results == 0)
        return -1;

    const char *sql;

    switch (scope)
    {
        case RECIPE_SEARCH_TITLE:
            sql =
                "SELECT id, title, servings, servingsunit "
                "FROM recipes "
                "WHERE instr(lower(title), lower(?)) > 0 "
                "ORDER BY title COLLATE NOCASE "
                "LIMIT ? OFFSET ?";
            break;

        case RECIPE_SEARCH_INGREDIENTS:
            sql =
                "SELECT r.id, r.title, r.servings, r.servingsunit "
                "FROM recipes r "
                "WHERE EXISTS ("
                " SELECT 1 FROM ingredient i "
                " JOIN ingredients ing ON ing.id = i.ingredientid "
                " WHERE i.recipeid = r.id "
                " AND instr(lower(ing.name), lower(?)) > 0"
                ") "
                "ORDER BY r.title COLLATE NOCASE "
                "LIMIT ? OFFSET ?";
            break;

        case RECIPE_SEARCH_INSTRUCTIONS:
            sql =
                "SELECT r.id, r.title, r.servings, r.servingsunit "
                "FROM recipes r "
                "WHERE EXISTS ("
                " SELECT 1 FROM instruction ins "
                " WHERE ins.recipeid = r.id "
                " AND instr(lower(ins.txt), lower(?)) > 0"
                ") "
                "ORDER BY r.title COLLATE NOCASE "
                "LIMIT ? OFFSET ?";
            break;

        case RECIPE_SEARCH_ALL:
            sql =
                "SELECT r.id, r.title, r.servings, r.servingsunit "
                "FROM recipes r "
                "WHERE instr(lower(r.title), lower(?)) > 0 "
                "OR EXISTS ("
                " SELECT 1 FROM ingredient i "
                " JOIN ingredients ing ON ing.id = i.ingredientid "
                " WHERE i.recipeid = r.id "
                " AND instr(lower(ing.name), lower(?)) > 0"
                ") "
                "OR EXISTS ("
                " SELECT 1 FROM instruction ins "
                " WHERE ins.recipeid = r.id "
                " AND instr(lower(ins.txt), lower(?)) > 0"
                ") "
                "ORDER BY r.title COLLATE NOCASE "
                "LIMIT ? OFFSET ?";
            break;

        default:
            return -1;
    }

    sqlite3_stmt *stmt;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK)
        return -1;

    int param = 1;

    sqlite3_bind_text(stmt, param++, query, -1, SQLITE_TRANSIENT);

    if (scope == RECIPE_SEARCH_ALL)
    {
        sqlite3_bind_text(stmt, param++, query, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, param++, query, -1, SQLITE_TRANSIENT);
    }

    sqlite3_bind_int(stmt, param++, (int)max_results);
    sqlite3_bind_int(stmt, param, (int)offset);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
    {
        results[count].id = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 sizeof(results[count].title),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        results[count].servings = sqlite3_column_int(stmt, 2);

        snprintf(results[count].servings_unit,
                 sizeof(results[count].servings_unit),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 3));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE)
        return -1;

    return count;
}

int recipes_get_categories(char **names,
                           size_t max_results,
                           size_t offset)
{
    if (!recipe_db || !names || max_results == 0)
        return -1;

    const char *sql =
        "SELECT name "
        "FROM categories "
        "WHERE trim(name) <> '' "
        "ORDER BY name COLLATE NOCASE "
        "LIMIT ? OFFSET ?";

    sqlite3_stmt *stmt;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK)
        return -1;

    sqlite3_bind_int(stmt, 1, (int)max_results);
    sqlite3_bind_int(stmt, 2, (int)offset);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
    {
        const unsigned char *value = sqlite3_column_text(stmt, 0);

        if (!value)
            continue;

        size_t length = strlen((const char *)value);

        names[count] = malloc(length + 1);

        if (!names[count])
        {
            for (int i = 0; i < count; i++)
                free(names[i]);

            sqlite3_finalize(stmt);
            return -1;
        }

        memcpy(names[count], value, length + 1);
        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE)
    {
        for (int i = 0; i < count; i++)
            free(names[i]);

        return -1;
    }

    return count;
}


int recipes_search_category(const char *category,
                            RecipeSummary *results,
                            size_t max_results,
                            size_t offset)
{
    if (!recipe_db || !category || !results || max_results == 0)
        return -1;

    const char *sql =
        "SELECT r.id, r.title, r.servings, r.servingsunit "
        "FROM recipes r "
        "WHERE EXISTS ("
        " SELECT 1 FROM category c "
        " JOIN categories cat ON cat.id = c.categoryid "
        " WHERE c.recipeid = r.id "
        " AND cat.name = ?"
        ") "
        "ORDER BY r.title COLLATE NOCASE "
        "LIMIT ? OFFSET ?";

    sqlite3_stmt *stmt;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK)
        return -1;

    sqlite3_bind_text(stmt, 1, category, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, (int)max_results);
    sqlite3_bind_int(stmt, 3, (int)offset);
    
    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW)
    {
        results[count].id = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 sizeof(results[count].title),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        results[count].servings = sqlite3_column_int(stmt, 2);

        snprintf(results[count].servings_unit,
                 sizeof(results[count].servings_unit),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 3));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE)
        return -1;

    return count;
}


int recipes_search_title(const char *query,
                         RecipeSummary *results,
                         size_t max_results,
                         size_t offset)

                         {

    sqlite3_stmt *stmt;
const char *sql =
    "SELECT id, title, servings, servingsunit "
    "FROM recipes "
    "WHERE instr(lower(title), lower(?)) > 0 "
    "ORDER BY title COLLATE NOCASE "
    "LIMIT ? OFFSET ?;";

    int count = 0;

    if (!recipe_db || !query || !results || max_results == 0)
        return -1;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK)
        return -1;

    sqlite3_bind_text(stmt, 1, query, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, (int)max_results);
    sqlite3_bind_int64(stmt, 3, (sqlite3_int64)offset);
    
    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        results[count].id = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 RECIPE_TITLE_MAX,
                 "%s",
                 sqlite3_column_text(stmt, 1));

        results[count].servings = sqlite3_column_int(stmt, 2);

        snprintf(results[count].servings_unit,
                 sizeof(results[count].servings_unit),
                 "%s",
                 sqlite3_column_text(stmt, 3));

        count++;
    }

    sqlite3_finalize(stmt);

    return count;
}

int recipes_get_by_id(int id, RecipeSummary *result)
{
    if (recipe_db == NULL || result == NULL || id <= 0)
        return -1;

    const char *sql =
        "SELECT id, title, servings, servingsunit "
        "FROM recipes WHERE id = ?;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK) {
        fprintf(stderr, "Recipe query preparation failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, id);

    int rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        memset(result, 0, sizeof(*result));

        result->id = sqlite3_column_int(stmt, 0);

        snprintf(result->title, sizeof(result->title), "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        result->servings = sqlite3_column_int(stmt, 2);

        snprintf(result->servings_unit, sizeof(result->servings_unit),
                 "%s", (const char *)sqlite3_column_text(stmt, 3));

        sqlite3_finalize(stmt);
        return 0;
    }

    sqlite3_finalize(stmt);

    if (rc == SQLITE_DONE)
        return 1;  /* Recipe not found */

    fprintf(stderr, "Recipe lookup failed: %s\n",
            sqlite3_errmsg(recipe_db));

    return -1;
}

int recipes_get_ingredients(int recipe_id,
                            RecipeIngredient *results,
                            size_t max_results)
{
    if (recipe_db == NULL || results == NULL ||
        max_results == 0 || recipe_id <= 0)
        return -1;

    const char *sql =
        "SELECT i.line, i.amountint, i.amountnum, "
        "i.amountdenom, i.unit, ing.name "
        "FROM ingredient AS i "
        "JOIN ingredients AS ing ON ing.id = i.ingredientid "
        "WHERE i.recipeid = ? "
        "ORDER BY i.line "
        "LIMIT ?;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK) {
        fprintf(stderr, "Ingredient query preparation failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, recipe_id);
    sqlite3_bind_int(stmt, 2, (int)max_results);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        RecipeIngredient *item = &results[count];

        item->line = sqlite3_column_int(stmt, 0);
        item->amount_int = sqlite3_column_int(stmt, 1);
        item->amount_num = sqlite3_column_int(stmt, 2);
        item->amount_denom = sqlite3_column_int(stmt, 3);

        snprintf(item->unit, sizeof(item->unit), "%s",
                 (const char *)sqlite3_column_text(stmt, 4));

        snprintf(item->name, sizeof(item->name), "%s",
                 (const char *)sqlite3_column_text(stmt, 5));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Ingredient retrieval failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    return count;
}

int recipes_get_ingredient_sections(int recipe_id,
                                    RecipeSection *results,
                                    size_t max_results)
{
    if (recipe_db == NULL || results == NULL ||
        max_results == 0 || recipe_id <= 0)
        return -1;

    const char *sql =
        "SELECT line, title "
        "FROM ingredientsection "
        "WHERE recipeid = ? "
        "ORDER BY line "
        "LIMIT ?;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK) {
        fprintf(stderr, "Ingredient section query failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, recipe_id);
    sqlite3_bind_int(stmt, 2, (int)max_results);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        results[count].line = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 sizeof(results[count].title),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Ingredient section retrieval failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    return count;
}


int recipes_get_instructions(int recipe_id,
                             RecipeInstruction *results,
                             size_t max_results)
{
    if (recipe_db == NULL || results == NULL ||
        max_results == 0 || recipe_id <= 0)
        return -1;

    const char *sql =
        "SELECT line, txt "
        "FROM instruction "
        "WHERE recipeid = ? "
        "ORDER BY line "
        "LIMIT ?;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK) {
        fprintf(stderr, "Instruction query preparation failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, recipe_id);
    sqlite3_bind_int(stmt, 2, (int)max_results);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        results[count].line = sqlite3_column_int(stmt, 0);

        snprintf(results[count].text,
                 sizeof(results[count].text),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Instruction retrieval failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    return count;
}

int recipes_get_instruction_sections(int recipe_id,
                                     RecipeSection *results,
                                     size_t max_results)
{
    if (recipe_db == NULL || results == NULL ||
        max_results == 0 || recipe_id <= 0)
        return -1;

    const char *sql =
        "SELECT line, title "
        "FROM instructionsection "
        "WHERE recipeid = ? "
        "ORDER BY line "
        "LIMIT ?;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(recipe_db, sql, -1, &stmt, NULL)
        != SQLITE_OK) {
        fprintf(stderr, "Instruction section query preparation failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    sqlite3_bind_int(stmt, 1, recipe_id);
    sqlite3_bind_int(stmt, 2, (int)max_results);

    int count = 0;
    int rc;

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        results[count].line = sqlite3_column_int(stmt, 0);

        snprintf(results[count].title,
                 sizeof(results[count].title),
                 "%s",
                 (const char *)sqlite3_column_text(stmt, 1));

        count++;
    }

    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        fprintf(stderr, "Instruction section retrieval failed: %s\n",
                sqlite3_errmsg(recipe_db));
        return -1;
    }

    return count;
}
