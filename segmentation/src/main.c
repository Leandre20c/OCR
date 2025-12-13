#include "../include/common.h"
#include "../src/parser.h"
#include "../src/grid.h"
#include "../src/extractor.h"
#include "../src/file_utils.h"
#include "../src/json_writer.h"
#include "../src/list_solver.h"

extern void debug_draw_grid(const char *image_path, GridConfig *grid); 
int main(int argc, char *argv[]) {
    // 1. Validation Args
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <input_dir> <rows> <cols>\n", argv[0]);
        fprintf(stderr, "Example: %s input/image1 17 17\n", argv[0]);
        return 1;
    }

    const char *input_dir = argv[1];
    int rows = atoi(argv[2]);
    int cols = atoi(argv[3]);

    if (rows < MIN_GRID_SIZE || rows > MAX_GRID_SIZE || cols < MIN_GRID_SIZE || cols > MAX_GRID_SIZE) {
        fprintf(stderr, "Error: Grid dimensions must be between %d and %d\n", MIN_GRID_SIZE, MAX_GRID_SIZE);
        return 1;
    }

    // 2. Building paths
    char image_path[256];
    char coords_path[256];
    char output_json_path[256];
    
    // Expected folders
    sprintf(image_path, "%s/output_detected.png", input_dir);
    sprintf(coords_path, "%s/coordinates.txt", input_dir);
    
    // Output folder
    char *folder_name = strrchr(input_dir, '/');
    folder_name = (folder_name) ? folder_name + 1 : (char*)input_dir;
    
    char output_dir[256];
    sprintf(output_dir, "output/%s", folder_name);
    sprintf(output_json_path, "%s/metadata.json", output_dir);

    printf("Processing: %s (Grid: %dx%d)\n", folder_name, rows, cols);

    // 3. Init SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL Init fail: %s\n", SDL_GetError());
        return 1;
    }

    // 4. Parsing Coord
    Coordinates *coords = parse_coordinates_file(coords_path);
    if (!coords) {
        SDL_Quit();
        return 1;
    }
    // 5. Config Grid
    
    GridConfig grid = init_grid_config(rows, cols, coords->grid_zone, coords->list_zone);

    // 6. Prepare folders
    if (!create_directory_tree(output_dir)) {
        fprintf(stderr, "Error creating output directories.\n");
        free(coords);
        SDL_Quit();
        return 1;
    }

    // 7. Extraction
    ExtractionMetadata *meta = extract_all_letters(image_path, output_dir, &grid);
    if (meta) {
        printf("Extracted %d letters to %s/letters/\n", meta->total_extracted, output_dir);
        
        // 8. Writing JSON
        write_metadata_json(meta, output_json_path);
        printf("Metadata saved to %s\n", output_json_path);
        
        free_metadata(meta);
    } else {
        fprintf(stderr, "Extraction failed.\n");
    }

    // Cleanup
    free(coords);
    SDL_Quit();
    return 0;
}


