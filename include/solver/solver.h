#ifndef SOLVER_H
#define SOLVER_H

typedef struct {
    char* word;
    int found;
    int start_row;
    int start_col;
    int end_row;
    int end_col;
} WordSolution;

/**
 * @brief Solves a word search puzzle from a JSON file.
 *
 * This function reads a JSON file specifying the grid and words to find,
 * then attempts to find the location of each word.
 *
 * @param json_filepath The path to the input JSON file.
 * @return An array of WordSolution structs. The caller is responsible for
 *         freeing this array and the `word` string inside each struct.
 *         Returns NULL on failure (e.g., file not found, JSON parsing error).
 */
WordSolution* solve_word_search_from_json(const char* json_filepath, int* solution_count);

#endif // SOLVER_H