#include "solver/solver.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <jansson.h>

// --- Levenshtein Distance Implementation ---

// Helper function to find the minimum of three integers
static int min3(int a, int b, int c) {
    if (a < b && a < c) return a;
    if (b < a && b < c) return b;
    return c;
}

// Calculates the Levenshtein distance between two strings
static int levenshtein_distance(const char *s1, const char *s2) {
    int len1 = strlen(s1);
    int len2 = strlen(s2);

    int *d = malloc((len1 + 1) * (len2 + 1) * sizeof(int));
    if (!d) return -1; // Memory allocation error

    for (int i = 0; i <= len1; i++) {
        d[i * (len2 + 1)] = i;
    }
    for (int j = 0; j <= len2; j++) {
        d[j] = j;
    }

    for (int i = 1; i <= len1; i++) {
        for (int j = 1; j <= len2; j++) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            d[i * (len2 + 1) + j] = min3(
                d[(i - 1) * (len2 + 1) + j] + 1,      // Deletion
                d[i * (len2 + 1) + (j - 1)] + 1,      // Insertion
                d[(i - 1) * (len2 + 1) + (j - 1)] + cost // Substitution
            );
        }
    }

    int result = d[len1 * (len2 + 1) + len2];
    free(d);
    return result;
}


// --- New Best-Fit Solver Logic ---

// Directions for search: N, NE, E, SE, S, SW, W, NW
const int d_rows[] = {-1, -1, 0, 1, 1, 1, 0, -1};
const int d_cols[] = {0, 1, 1, 1, 0, -1, -1, -1};

// Main search logic using Levenshtein distance
static WordSolution* solve_grid_fuzzy(const char** grid, int rows, int cols,
                                      const char** words, int word_count) {
    
    WordSolution* solutions = malloc(word_count * sizeof(WordSolution));

    for (int i = 0; i < word_count; ++i) {
        solutions[i].word = strdup(words[i]);
        solutions[i].found = 0;

        int best_score = 1000; // Initialize with a high distance
        int word_len = strlen(words[i]);
        if (word_len == 0) continue;

        char* grid_word = malloc(word_len + 1);

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                for (int dir = 0; dir < 8; ++dir) {
                    // Extract the word from the grid in the current direction
                    int k;
                    for (k = 0; k < word_len; ++k) {
                        int current_row = r + k * d_rows[dir];
                        int current_col = c + k * d_cols[dir];
                        if (current_row < 0 || current_row >= rows ||
                            current_col < 0 || current_col >= cols) {
                            break; // Out of bounds
                        }
                        grid_word[k] = grid[current_row][current_col];
                    }
                    
                    if (k == word_len) { // If we could extract a full-length word
                        grid_word[k] = '\0';
                        int distance = levenshtein_distance(words[i], grid_word);

                        if (distance < best_score) {
                            best_score = distance;
                            solutions[i].found = 1;
                            solutions[i].start_row = r;
                            solutions[i].start_col = c;
                            solutions[i].end_row = r + (word_len - 1) * d_rows[dir];
                            solutions[i].end_col = c + (word_len - 1) * d_cols[dir];
                        }
                    }
                }
            }
        }
        free(grid_word);
    }
    return solutions;
}

// --- Public API ---

WordSolution* solve_word_search_from_json(const char* json_filepath, int* solution_count) {
    json_error_t error;
    json_t *root = json_load_file(json_filepath, 0, &error);
    if (!root) {
        fprintf(stderr, "ERROR: Failed to load JSON file '%s': %s (line %d, col %d)\n",
                json_filepath, error.text, error.line, error.column);
        return NULL;
    }

    // --- Parse Grid ---
    json_t* grid_json = json_object_get(root, "grid");
    if (!json_is_array(grid_json)) {
        fprintf(stderr, "ERROR: JSON 'grid' key is not an array.\n");
        json_decref(root);
        return NULL;
    }

    int rows = 0, cols = 0;
    for (size_t i = 0; i < json_array_size(grid_json); i++) {
        json_t* cell = json_array_get(grid_json, i);
        int r = json_integer_value(json_object_get(cell, "row"));
        int c = json_integer_value(json_object_get(cell, "col"));
        if (r > rows) rows = r;
        if (c > cols) cols = c;
    }
    rows++; cols++;
    char** grid = malloc(rows * sizeof(char*));
    for (int i = 0; i < rows; i++) {
        grid[i] = malloc(cols * sizeof(char));
        memset(grid[i], ' ', cols); // Initialize with spaces
    }


    for (size_t i = 0; i < json_array_size(grid_json); i++) {
        json_t* cell = json_array_get(grid_json, i);
        int r = json_integer_value(json_object_get(cell, "row"));
        int c = json_integer_value(json_object_get(cell, "col"));
        const char* letter = json_string_value(json_object_get(cell, "letter"));
        if (letter && strlen(letter) > 0) grid[r][c] = letter[0];
        else grid[r][c] = '?'; // Placeholder for missing or invalid letters
    }

    printf("\n--- Recognized Grid for Debugging ---\n");
    for (int i = 0; i < rows; i++) {
        printf("  ");
        for (int j = 0; j < cols; j++) {
            printf("%c ", grid[i][j]);
        }
        printf("\n");
    }
    printf("-------------------------------------\n");


    // --- Parse Words ---
    json_t* words_json = json_object_get(root, "words_to_find");
    if (!json_is_array(words_json)) {
        fprintf(stderr, "ERROR: JSON 'words_to_find' key is not an array.\n");
        // Free grid memory
        for (int i = 0; i < rows; i++) free(grid[i]);
        free(grid);
        json_decref(root);
        return NULL;
    }
    
    int word_count = json_array_size(words_json);
    const char** words = malloc(word_count * sizeof(char*));
    for (int i = 0; i < word_count; i++) {
        words[i] = json_string_value(json_array_get(words_json, i));
    }
    
    *solution_count = word_count;

    // --- Run Solver ---
    WordSolution* solutions = solve_grid_fuzzy((const char**)grid, rows, cols, words, word_count);

    // --- Print & Cleanup ---
    printf("\n--- Fuzzy Solver Results ---\n");
    for (int i = 0; i < word_count; ++i) {
        if (solutions[i].found) {
            printf("Best match for '%s' is from (%d, %d) to (%d, %d)\n",
                   solutions[i].word, solutions[i].start_row, solutions[i].start_col,
                   solutions[i].end_row, solutions[i].end_col);
        } else {
            printf("Could not find any reasonable match for '%s'\n", solutions[i].word);
        }
    }
    printf("---------------------------\n");

    for (int i = 0; i < rows; i++) free(grid[i]);
    free(grid);
    free(words);
    json_decref(root);

    return solutions;
}