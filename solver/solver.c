#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_GRID_SIZE 100
#define MAX_WORD_LENGTH 100

// Structure for grid
typedef struct {
    char **data;
    int rows;
    int cols;
} Grid;

// Structure for coordinates
typedef struct {
    int x;
    int y;
} Coord;

// 8 directions: Right, Left, Down, Up, DR, DL, UR, UL
int dx[] = {1, -1, 0, 0, 1, 1, -1, -1};
int dy[] = {0, 0, 1, -1, 1, -1, 1, -1};

// Load grid from file
Grid* load_grid(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return NULL;
    }

    Grid *grid = malloc(sizeof(Grid));
    if (!grid) {
        fclose(file);
        return NULL;
    }

    // Allocate temporary storage for lines
    char **lines = malloc(MAX_GRID_SIZE * sizeof(char*));
    grid->rows = 0;
    grid->cols = 0;

    char buffer[MAX_GRID_SIZE * 2];
    while (fgets(buffer, sizeof(buffer), file) &&
           grid->rows < MAX_GRID_SIZE) {
        // Remove newline
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len - 1] == '\n') {
            buffer[len - 1] = '\0';
            len--;
        }

        if (len == 0) continue;

        // Store line
        lines[grid->rows] = malloc((len + 1) * sizeof(char));
        strcpy(lines[grid->rows], buffer);

        if (grid->cols == 0) {
            grid->cols = len;
        }

        grid->rows++;
    }

    fclose(file);

    // Copy to grid structure
    grid->data = malloc(grid->rows * sizeof(char*));
    for (int i = 0; i < grid->rows; i++) {
        grid->data[i] = lines[i];
    }
    free(lines);

    return grid;
}

// Free grid memory
void free_grid(Grid *grid) {
    if (!grid) return;

    for (int i = 0; i < grid->rows; i++) {
        free(grid->data[i]);
    }
    free(grid->data);
    free(grid);
}

// Convert string to uppercase
void to_uppercase(char *str) {
    for (int i = 0; str[i]; i++) {
        str[i] = toupper((unsigned char)str[i]);
    }
}

// Search word in a specific direction from starting position
int search_direction(Grid *grid, const char *word, int start_x,
                     int start_y, int dir, Coord *end) {
    int word_len = strlen(word);
    int x = start_x;
    int y = start_y;
    int errors = 0;
    const int MAX_ERRORS = 2;

    // Check if word can fit in this direction
    for (int i = 0; i < word_len; i++) {
        // Check bounds
        if (x < 0 || x >= grid->cols ||
            y < 0 || y >= grid->rows) {
            return 0;
        }

        // Check character match
        if (toupper((unsigned char)grid->data[y][x]) !=
            toupper((unsigned char)word[i])) {
            errors++;
            if (errors > MAX_ERRORS) {
                return 0;
            }
        }

        // Move to next position
        if (i < word_len - 1) {
            x += dx[dir];
            y += dy[dir];
        }
    }

    // Word found! Store end coordinates
    end->x = x;
    end->y = y;
    return 1;
}

// Search word in grid (all 8 directions)
int search_word(Grid *grid, const char *word,
                Coord *start, Coord *end) {
    int word_len = strlen(word);

    if (word_len == 0) {
        return 0;
    }

    // Try each position as starting point
    for (int y = 0; y < grid->rows; y++) {
        for (int x = 0; x < grid->cols; x++) {
            // Try all 8 directions
            for (int dir = 0; dir < 8; dir++) {
                if (search_direction(grid, word, x, y, dir, end)) {
                    start->x = x;
                    start->y = y;
                    return 1;
                }
            }
        }
    }

    return 0;
}

int main(int argc, char *argv[]) {
    // Check arguments
    if (argc < 3) {
        return -1;
    }

    const char *filename = argv[1];

    // Load grid
    Grid *grid = load_grid(filename);
    if (!grid) {
        return -1;
    }

    // Search word
    Coord start, end;
    for (int i = 2; i < argc; i++) {
        char *word = argv[i];
        char word_upper[MAX_WORD_LENGTH];
        strncpy(word_upper, word, MAX_WORD_LENGTH - 1);
        word_upper[MAX_WORD_LENGTH - 1] = '\0';
        to_uppercase(word_upper);

        if (search_word(grid, word_upper, &start, &end)) {
            printf("(%d,%d)(%d,%d)\n", start.x, start.y, end.x, end.y);
        } else {
            printf("Not found\n");
        }
    }

    // Cleanup
    free_grid(grid);

    return 0;
}
