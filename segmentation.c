#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// ==================== CONFIGURATION ====================
#define TARGET_SIZE 28        // Output letter size (28x28 pixels)
#define MAX_GRID_SIZE 20      // Max grid dimensions
#define MAX_LETTERS 500       // Max letters in word list
#define CELL_MARGIN 2         // Margin when extracting cells

// ==================== DATA STRUCTURES ====================

// Image structure
typedef struct {
    uint8_t *data;      // Pixel data (grayscale)
    int width;
    int height;
} Image;

// Bounding box for connected components
typedef struct {
    int x, y, width, height;
} BBox;

// Grid lines detected
typedef struct {
    int *h_lines;       // Horizontal line positions
    int h_count;
    int *v_lines;       // Vertical line positions
    int v_count;
} GridLines;

// Connected components (for letter detection)
typedef struct {
    BBox *boxes;
    int count;
} Components;

// ==================== BMP FILE HANDLING ====================

#pragma pack(push, 1)
typedef struct {
    uint16_t type;
    uint32_t size;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t offset;
} BMPHeader;

typedef struct {
    uint32_t size;
    int32_t width;
    int32_t height;
    uint16_t planes;
    uint16_t bits;
    uint32_t compression;
    uint32_t imagesize;
    int32_t xresolution;
    int32_t yresolution;
    uint32_t ncolors;
    uint32_t importantcolors;
} BMPInfoHeader;
#pragma pack(pop)

// Load BMP image (8-bit or 24-bit)
Image* load_bmp(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) {
        printf("Error: cannot open %s\n", filename);
        return NULL;
    }

    BMPHeader header;
    BMPInfoHeader info;
    
    fread(&header, sizeof(BMPHeader), 1, f);
    fread(&info, sizeof(BMPInfoHeader), 1, f);
    
    if (header.type != 0x4D42) {
        printf("Error: not a BMP file\n");
        fclose(f);
        return NULL;
    }
    
    int width = info.width;
    int height = abs(info.height);
    int bits = info.bits;
    
    // Calculate row padding
    int row_size = ((bits * width + 31) / 32) * 4;
    
    Image *img = (Image*)malloc(sizeof(Image));
    img->width = width;
    img->height = height;
    img->data = (uint8_t*)malloc(width * height);
    
    fseek(f, header.offset, SEEK_SET);
    
    uint8_t *row_buffer = (uint8_t*)malloc(row_size);
    
    // Read pixels (BMP stores bottom-up)
    for (int y = height - 1; y >= 0; y--) {
        fread(row_buffer, 1, row_size, f);
        
        for (int x = 0; x < width; x++) {
            if (bits == 24) {
                // Convert BGR to grayscale
                uint8_t b = row_buffer[x * 3];
                uint8_t g = row_buffer[x * 3 + 1];
                uint8_t r = row_buffer[x * 3 + 2];
                img->data[y * width + x] = (r * 30 + g * 59 + b * 11) / 100;
            } else if (bits == 8) {
                img->data[y * width + x] = row_buffer[x];
            }
        }
    }
    
    free(row_buffer);
    fclose(f);
    
    return img;
}

// Save image as BMP (8-bit grayscale)
void save_bmp(const char *filename, Image *img) {
    FILE *f = fopen(filename, "wb");
    if (!f) return;
    
    int row_size = ((img->width + 3) / 4) * 4;
    int image_size = row_size * img->height;
    
    BMPHeader header = {0x4D42, 54 + 1024 + image_size, 0, 0, 54 + 1024};
    BMPInfoHeader info = {40, img->width, img->height, 1, 8, 0, image_size, 0, 0, 256, 0};
    
    fwrite(&header, sizeof(BMPHeader), 1, f);
    fwrite(&info, sizeof(BMPInfoHeader), 1, f);
    
    // Write grayscale palette (0-255)
    for (int i = 0; i < 256; i++) {
        uint8_t color[4] = {i, i, i, 0};
        fwrite(color, 4, 1, f);
    }
    
    // Write pixels with padding
    uint8_t padding[3] = {0, 0, 0};
    int pad = row_size - img->width;
    
    for (int y = img->height - 1; y >= 0; y--) {
        fwrite(&img->data[y * img->width], 1, img->width, f);
        if (pad > 0) fwrite(padding, 1, pad, f);
    }
    
    fclose(f);
}

// ==================== IMAGE PROCESSING ====================

// Binary thresholding
void binarize(Image *img, int threshold) {
    for (int i = 0; i < img->width * img->height; i++) {
        img->data[i] = (img->data[i] < threshold) ? 0 : 255;
    }
}

// Otsu's automatic thresholding method
void auto_threshold(Image *img) {
    int histogram[256] = {0};
    int total = img->width * img->height;
    
    // Build histogram
    for (int i = 0; i < total; i++) {
        histogram[img->data[i]]++;
    }
    
    int sum = 0;
    for (int i = 0; i < 256; i++) sum += i * histogram[i];
    
    int sumB = 0, wB = 0, wF = 0;
    double maxVar = 0;
    int threshold = 0;
    
    // Find optimal threshold
    for (int t = 0; t < 256; t++) {
        wB += histogram[t];
        if (wB == 0) continue;
        
        wF = total - wB;
        if (wF == 0) break;
        
        sumB += t * histogram[t];
        
        double mB = (double)sumB / wB;
        double mF = (double)(sum - sumB) / wF;
        
        double varBetween = (double)wB * wF * (mB - mF) * (mB - mF);
        
        if (varBetween > maxVar) {
            maxVar = varBetween;
            threshold = t;
        }
    }
    
    binarize(img, threshold);
}

// Invert image (black <-> white)
Image* invert_image(Image *img) {
    Image *inv = (Image*)malloc(sizeof(Image));
    inv->width = img->width;
    inv->height = img->height;
    inv->data = (uint8_t*)malloc(img->width * img->height);
    
    for (int i = 0; i < img->width * img->height; i++) {
        inv->data[i] = 255 - img->data[i];
    }
    
    return inv;
}

// ==================== GRID DETECTION ====================

// Detect grid lines using projection method
GridLines* detect_grid_lines(Image *binary_img) {
    int *h_projection = (int*)calloc(binary_img->height, sizeof(int));
    int *v_projection = (int*)calloc(binary_img->width, sizeof(int));
    
    // Calculate projections
    for (int y = 0; y < binary_img->height; y++) {
        for (int x = 0; x < binary_img->width; x++) {
            if (binary_img->data[y * binary_img->width + x] == 0) { // Black pixel
                h_projection[y]++;
                v_projection[x]++;
            }
        }
    }
    
    // Calculate thresholds (mean * 2)
    int h_sum = 0, v_sum = 0;
    for (int i = 0; i < binary_img->height; i++) h_sum += h_projection[i];
    for (int i = 0; i < binary_img->width; i++) v_sum += v_projection[i];
    
    int h_threshold = (h_sum / binary_img->height) * 2;
    int v_threshold = (v_sum / binary_img->width) * 2;
    
    // Allocate result structure
    GridLines *lines = (GridLines*)malloc(sizeof(GridLines));
    lines->h_lines = (int*)malloc(MAX_GRID_SIZE * sizeof(int));
    lines->v_lines = (int*)malloc(MAX_GRID_SIZE * sizeof(int));
    lines->h_count = 0;
    lines->v_count = 0;
    
    int in_line = 0, start = 0;
    
    // Detect horizontal lines (peaks in projection)
    for (int i = 0; i < binary_img->height; i++) {
        if (h_projection[i] > h_threshold && !in_line) {
            start = i;
            in_line = 1;
        } else if (h_projection[i] <= h_threshold && in_line) {
            if (lines->h_count < MAX_GRID_SIZE) {
                lines->h_lines[lines->h_count++] = (start + i) / 2;
            }
            in_line = 0;
        }
    }
    
    // Detect vertical lines
    in_line = 0;
    for (int i = 0; i < binary_img->width; i++) {
        if (v_projection[i] > v_threshold && !in_line) {
            start = i;
            in_line = 1;
        } else if (v_projection[i] <= v_threshold && in_line) {
            if (lines->v_count < MAX_GRID_SIZE) {
                lines->v_lines[lines->v_count++] = (start + i) / 2;
            }
            in_line = 0;
        }
    }
    
    free(h_projection);
    free(v_projection);
    
    printf("[Grid] Detected %d horizontal lines, %d vertical lines\n", 
           lines->h_count, lines->v_count);
    
    return lines;
}

// ==================== CELL EXTRACTION ====================

// Extract a rectangular region from image
Image* extract_cell(Image *img, int x1, int y1, int x2, int y2, int margin) {
    x1 += margin;
    y1 += margin;
    x2 -= margin;
    y2 -= margin;
    
    if (x2 <= x1 || y2 <= y1) return NULL;
    
    int w = x2 - x1;
    int h = y2 - y1;
    
    Image *cell = (Image*)malloc(sizeof(Image));
    cell->width = w;
    cell->height = h;
    cell->data = (uint8_t*)malloc(w * h);
    
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int src_y = y1 + y;
            int src_x = x1 + x;
            
            if (src_y >= 0 && src_y < img->height && src_x >= 0 && src_x < img->width) {
                cell->data[y * w + x] = img->data[src_y * img->width + src_x];
            } else {
                cell->data[y * w + x] = 255; // White background
            }
        }
    }
    
    return cell;
}

// Normalize image to TARGET_SIZE x TARGET_SIZE
Image* normalize_image(Image *img) {
    if (!img) return NULL;
    
    // Create normalized image with white background
    Image *normalized = (Image*)malloc(sizeof(Image));
    normalized->width = TARGET_SIZE;
    normalized->height = TARGET_SIZE;
    normalized->data = (uint8_t*)malloc(TARGET_SIZE * TARGET_SIZE);
    memset(normalized->data, 255, TARGET_SIZE * TARGET_SIZE);
    
    // Calculate scale factor (keep aspect ratio, leave 20% margin)
    float scale_x = (float)(TARGET_SIZE * 0.8) / img->width;
    float scale_y = (float)(TARGET_SIZE * 0.8) / img->height;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    
    int new_w = (int)(img->width * scale);
    int new_h = (int)(img->height * scale);
    
    // Center the image
    int offset_x = (TARGET_SIZE - new_w) / 2;
    int offset_y = (TARGET_SIZE - new_h) / 2;
    
    // Resize using nearest neighbor interpolation
    for (int y = 0; y < new_h; y++) {
        for (int x = 0; x < new_w; x++) {
            int src_x = (int)(x / scale);
            int src_y = (int)(y / scale);
            
            if (src_x < img->width && src_y < img->height) {
                int dst_idx = (offset_y + y) * TARGET_SIZE + (offset_x + x);
                int src_idx = src_y * img->width + src_x;
                normalized->data[dst_idx] = img->data[src_idx];
            }
        }
    }
    
    return normalized;
}

// Extract all grid cells and save them
void extract_and_save_grid_cells(Image *img, GridLines *lines, const char *output_dir) {
    char filepath[256];
    int cell_count = 0;
    
    printf("\n[Grid] Extracting cells...\n");
    
    for (int i = 0; i < lines->h_count - 1; i++) {
        for (int j = 0; j < lines->v_count - 1; j++) {
            int y1 = lines->h_lines[i];
            int y2 = lines->h_lines[i + 1];
            int x1 = lines->v_lines[j];
            int x2 = lines->v_lines[j + 1];
            
            Image *cell = extract_cell(img, x1, y1, x2, y2, CELL_MARGIN);
            if (cell) {
                Image *normalized = normalize_image(cell);
                
                sprintf(filepath, "%s/letter_grid_%03d.bmp", output_dir, cell_count);
                save_bmp(filepath, normalized);
                
                free(cell->data);
                free(cell);
                free(normalized->data);
                free(normalized);
                
                cell_count++;
            }
        }
    }
    
    printf("[Grid] Saved %d cells\n", cell_count);
}

// ==================== CONNECTED COMPONENTS ====================

// Flood fill algorithm (finds one connected component)
void flood_fill(uint8_t *visited, Image *img, int x, int y, 
                int *min_x, int *min_y, int *max_x, int *max_y) {
    if (x < 0 || x >= img->width || y < 0 || y >= img->height) return;
    if (visited[y * img->width + x]) return;
    if (img->data[y * img->width + x] != 0) return; // Not black
    
    visited[y * img->width + x] = 1;
    
    // Update bounding box
    if (x < *min_x) *min_x = x;
    if (x > *max_x) *max_x = x;
    if (y < *min_y) *min_y = y;
    if (y > *max_y) *max_y = y;
    
    // Recursive 4-connectivity
    flood_fill(visited, img, x + 1, y, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x - 1, y, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x, y + 1, min_x, min_y, max_x, max_y);
    flood_fill(visited, img, x, y - 1, min_x, min_y, max_x, max_y);
}

// Find all connected components (letters) in image
Components* find_connected_components(Image *binary_img) {
    uint8_t *visited = (uint8_t*)calloc(binary_img->width * binary_img->height, 1);
    
    Components *comp = (Components*)malloc(sizeof(Components));
    comp->boxes = (BBox*)malloc(MAX_LETTERS * sizeof(BBox));
    comp->count = 0;
    
    // Scan image for unvisited black pixels
    for (int y = 0; y < binary_img->height; y++) {
        for (int x = 0; x < binary_img->width; x++) {
            if (!visited[y * binary_img->width + x] && 
                binary_img->data[y * binary_img->width + x] == 0) {
                
                int min_x = x, min_y = y, max_x = x, max_y = y;
                
                flood_fill(visited, binary_img, x, y, &min_x, &min_y, &max_x, &max_y);
                
                int w = max_x - min_x + 1;
                int h = max_y - min_y + 1;
                int area = w * h;
                
                // Filter by size (remove noise and too large regions)
                if (area > 20 && area < 5000 && w > 3 && h > 3) {
                    if (comp->count < MAX_LETTERS) {
                        comp->boxes[comp->count].x = min_x;
                        comp->boxes[comp->count].y = min_y;
                        comp->boxes[comp->count].width = w;
                        comp->boxes[comp->count].height = h;
                        comp->count++;
                    }
                }
            }
        }
    }
    
    free(visited);
    return comp;
}

// Comparison function for sorting bounding boxes
int compare_boxes(const void *a, const void *b) {
    BBox *ba = (BBox*)a;
    BBox *bb = (BBox*)b;
    
    // Sort by line (y/50) then by column (x)
    int line_a = ba->y / 50;
    int line_b = bb->y / 50;
    
    if (line_a != line_b) return line_a - line_b;
    return ba->x - bb->x;
}

// Extract letters from word list and save them
void extract_and_save_letters(Image *img, Components *comp, const char *output_dir) {
    char filepath[256];
    
    printf("\n[List] Extracting letters...\n");
    
    // Sort components left-to-right, top-to-bottom
    qsort(comp->boxes, comp->count, sizeof(BBox), compare_boxes);
    
    for (int i = 0; i < comp->count; i++) {
        BBox box = comp->boxes[i];
        
        Image *letter = extract_cell(img, box.x, box.y, 
                                     box.x + box.width, box.y + box.height, 0);
        
        if (letter) {
            Image *normalized = normalize_image(letter);
            
            sprintf(filepath, "%s/letter_list_%03d.bmp", output_dir, i);
            save_bmp(filepath, normalized);
            
            free(letter->data);
            free(letter);
            free(normalized->data);
            free(normalized);
        }
    }
    
    printf("[List] Saved %d letters\n", comp->count);
}

// ==================== MAIN SEGMENTATION PIPELINE ====================

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <input.bmp> [output_dir]\n", argv[0]);
        printf("\nP2 - Image Segmentation Module\n");
        printf("Extracts individual letters from word search grid\n");
        printf("Output: normalized 28x28 BMP files for neural network training\n");
        return 1;
    }
    
    const char *input = argv[1];
    const char *output_dir = (argc > 2) ? argv[2] : "dataset";
    
    printf("=== P2: IMAGE SEGMENTATION ===\n");
    printf("Input:  %s\n", input);
    printf("Output: %s/\n", output_dir);
    
    // Create output directory
    char cmd[512];
    sprintf(cmd, "mkdir -p %s", output_dir);
    system(cmd);
    
    // STEP 1: Load image (already preprocessed by P1)
    printf("\n[1/5] Loading image...\n");
    Image *img = load_bmp(input);
    if (!img) return 1;
    printf("      Image loaded: %dx%d pixels\n", img->width, img->height);
    
    // STEP 2: Binarization
    printf("\n[2/5] Binarizing image (Otsu's method)...\n");
    auto_threshold(img);
    
    // STEP 3: Invert (make text black)
    printf("\n[3/5] Inverting image...\n");
    Image *inverted = invert_image(img);
    
    // STEP 4: Grid detection and cell extraction
    printf("\n[4/5] Detecting grid structure...\n");
    GridLines *lines = detect_grid_lines(inverted);
    
    if (lines->h_count < 2 || lines->v_count < 2) {
        printf("Error: Grid not detected properly\n");
        return 1;
    }
    
    extract_and_save_grid_cells(inverted, lines, output_dir);
    
    // STEP 5: Word list letter extraction
    printf("\n[5/5] Detecting letters in word list...\n");
    
    // Extract word list region (below grid)
    int list_start_y = lines->h_lines[lines->h_count - 1];
    
    Image list_img;
    list_img.width = inverted->width;
    list_img.height = inverted->height - list_start_y;
    list_img.data = &inverted->data[list_start_y * inverted->width];
    
    Components *comp = find_connected_components(&list_img);
    printf("      Found %d components\n", comp->count);
    
    extract_and_save_letters(img, comp, output_dir);
    
    // Cleanup
    free(img->data);
    free(img);
    free(inverted->data);
    free(inverted);
    free(lines->h_lines);
    free(lines->v_lines);
    free(lines);
    free(comp->boxes);
    free(comp);
    
    printf("\n=== SEGMENTATION COMPLETE ===\n");
    printf("Output files: %s/letter_grid_*.bmp\n", output_dir);
    printf("              %s/letter_list_*.bmp\n", output_dir);
    printf("Ready for P3 neural network training!\n");
    
    return 0;
}
