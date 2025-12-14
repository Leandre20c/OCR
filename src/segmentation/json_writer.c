#include "segmentation/json_writer.h"

int write_metadata_json(const ExtractionMetadata *meta, const char *output_path) {
    FILE *f = fopen(output_path, "w");
    if (!f) return 0;

    fprintf(f, "{\n");
    fprintf(f, "  \"source\": \"%s\",\n", meta->source_image);
    
    // Grid section
    fprintf(f, "  \"grid\": {\n");
    fprintf(f, "    \"rows\": %d,\n", meta->grid.rows);
    fprintf(f, "    \"cols\": %d,\n", meta->grid.cols);
    fprintf(f, "    \"total_cells\": %d,\n", meta->total_extracted);
    fprintf(f, "    \"cell_size_px\": {\"width\": %d, \"height\": %d}\n", 
            meta->grid.cell_width, meta->grid.cell_height);
    fprintf(f, "  },\n");

    // Extraction info
    fprintf(f, "  \"extraction\": {\n");
    fprintf(f, "    \"output_size\": \"%dx%d\",\n", TARGET_SIZE, TARGET_SIZE);
    fprintf(f, "    \"format\": \"BMP 8-bit grayscale\"\n");
    fprintf(f, "  },\n");

    // Letters array
    fprintf(f, "  \"letters\": [\n");
    for (int i = 0; i < meta->total_extracted; i++) {
        LetterInfo *l = &meta->letters[i];
        fprintf(f, "    {\n");
        fprintf(f, "      \"id\": \"%s\",\n", l->id);
        fprintf(f, "      \"file\": \"%s\",\n", l->filename);
        fprintf(f, "      \"position\": {\"row\": %d, \"col\": %d},\n", l->row, l->col);
        fprintf(f, "      \"source_bbox\": {\"x\": %d, \"y\": %d, \"w\": %d, \"h\": %d}\n", 
                l->source_bbox.x, l->source_bbox.y, l->source_bbox.width, l->source_bbox.height);
        if (i < meta->total_extracted - 1) fprintf(f, "    },\n");
        else fprintf(f, "    }\n");
    }
    fprintf(f, "  ]\n");
    fprintf(f, "}\n");

    fclose(f);
    return 1;
}
