#include "segmentation/pipeline.h"
#include <err.h>
#include "segmentation/common.h"
#include "segmentation/parser.h"
#include "segmentation/grid.h"
#include "segmentation/extractor.h"
#include "segmentation/file_utils.h"
#include "segmentation/json_writer.h"
#include "segmentation/list_solver.h"

int run_segmentation(const char *input_dir, int rows, int cols) {
    printf("--- Running Segmentation on %s ---\
", input_dir);

    if (rows < MIN_GRID_SIZE || rows > MAX_GRID_SIZE || cols < MIN_GRID_SIZE || cols > MAX_GRID_SIZE) {
        warnx("Error: Grid dimensions must be between %d and %d", MIN_GRID_SIZE, MAX_GRID_SIZE);
        return 1;
    }

    // Build paths
    char image_path[512];
    char coords_path[512];
    char output_json_path[512];
    
    snprintf(image_path, sizeof(image_path), "%s/output_detected.png", input_dir);
    snprintf(coords_path, sizeof(coords_path), "%s/coordinates.txt", input_dir);
    
    const char *folder_name = strrchr(input_dir, '/');
    folder_name = (folder_name) ? folder_name + 1 : (char*)input_dir;
    
    char output_dir[512];
    snprintf(output_dir, sizeof(output_dir), "output/%s", folder_name);
    snprintf(output_json_path, sizeof(output_json_path), "%s/metadata.json", output_dir);

    printf(" > Processing: %s (Grid: %dx%d)\
", folder_name, rows, cols);

    // We don't need to Init/Quit SDL here, the main app will handle it.

    Coordinates *coords = parse_coordinates_file(coords_path);
    if (!coords) {
        warnx("Parsing coordinates file failed: %s", coords_path);
        return 1;
    }
    
    GridConfig grid = init_grid_config(rows, cols, coords->grid_zone, coords->list_zone);

    if (!create_directory_tree(output_dir)) {
        warnx("Error creating output directories for: %s", output_dir);
        free(coords);
        return 1;
    }

    ExtractionMetadata *meta = extract_all_letters(image_path, output_dir, &grid);
    if (meta) {
        printf(" > Extracted %d letters to %s/letters/\n", meta->total_extracted, output_dir);
        
        write_metadata_json(meta, output_json_path);
        printf(" > Metadata saved to %s\n", output_json_path);
        
        free_metadata(meta);
    } else {
        warnx("Extraction failed for image: %s", image_path);
        free(coords);
        return 1;
    }

    free(coords);
    printf("--- Segmentation OK ---\
");
    return 0;
}