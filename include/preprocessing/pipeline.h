#ifndef PREPROCESSING_PIPELINE_H
#define PREPROCESSING_PIPELINE_H

#include <SDL2/SDL.h>

/**
 * @brief Runs the entire non-interactive preprocessing pipeline on an image.
 *
 * This function takes an input image file, performs all the necessary
 * preprocessing steps (grayscaling, filtering, rotation, grid detection),
 * and saves the results to the specified output paths.
 *
 * @param input_path The path to the source image file.
 * @param output_image_path The path where the processed image with
 *                          detection overlays will be saved.
 * @param output_coords_path The path where the coordinates file for the
 *                           detected grid and word list will be saved.
 * @return 0 on success, non-zero on failure.
 */
int run_preprocessing(const char* input_path, const char* output_image_path, const char* output_coords_path);

#endif // PREPROCESSING_PIPELINE_H
