#include "segmentation/common.h"
#include <sys/stat.h>
#include <errno.h>

// Check folder
int file_exists(const char *path) {
    FILE *f = fopen(path, "r");
    if (f) {
        fclose(f);
        return 1;
    }
    return 0;
}

// Create folder)
int make_dir(const char *path) {
    struct stat st = {0};
    if (stat(path, &st) == -1) {
        if (mkdir(path, 0700) != 0 && errno != EEXIST) {
            return 0; 
        }
    }
    return 1; 
}

// Create tree
int create_directory_tree(const char *base_output_path) {
    char temp[512];
    snprintf(temp, sizeof(temp), "output");
    if (!make_dir(temp)) return 0;
    if (!make_dir(base_output_path)) return 0;
    snprintf(temp, sizeof(temp), "%s/letters", base_output_path);
    if (!make_dir(temp)) return 0;

    return 1;
}

void join_paths(char *buffer, const char *folder, const char *file) {
    sprintf(buffer, "%s/%s", folder, file);
}
