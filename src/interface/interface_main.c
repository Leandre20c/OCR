/*
 * OCR Word Search Solver - Main Interface (GTK 3)
 * EPITA S3 Project 2024/2025
 */

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h> // For mkdir
#include <unistd.h>   // For access (file existence check)
#include <libgen.h>   // For basename (POSIX)

#include "preprocessing/pipeline.h"
#include "segmentation/pipeline.h"
#include "solver/solver.h"

/* Global structure to hold application state */
typedef struct {
    GtkWindow *window;
    GtkImage *image_display;
    GtkWidget *solve_button;
    gchar *current_image_path;
    gboolean image_loaded;
} AppGtk;

AppGtk app;

/* --- Forward Declarations --- */
static void on_open_image_clicked(G_GNUC_UNUSED GtkWidget *widget, AppGtk *app_data);

/* --- GTK Callbacks and Setup --- */

static void on_solve_clicked(G_GNUC_UNUSED GtkWidget *widget, AppGtk *app_data) {
    if (!app_data->image_loaded) return;

    printf("Solve button clicked for image: %s\n", app_data->current_image_path);
    gtk_button_set_label(GTK_BUTTON(app_data->solve_button), "Solving...");
    gtk_widget_set_sensitive(app_data->solve_button, FALSE);
    while (gtk_events_pending()) gtk_main_iteration();

    const char* temp_output_dir = "output/temp_processing";
    // Ensure temporary output directories exist
    g_mkdir_with_parents(temp_output_dir, 0755);

    char preproc_img_path[512], preproc_coords_path[512];
    snprintf(preproc_img_path, sizeof(preproc_img_path), "%s/output_detected.png", temp_output_dir);
    snprintf(preproc_coords_path, sizeof(preproc_coords_path), "%s/coordinates.txt", temp_output_dir);

    if (run_preprocessing(app_data->current_image_path, preproc_img_path, preproc_coords_path) == 0) {
        gtk_image_set_from_file(app_data->image_display, preproc_img_path);
        if (run_segmentation(temp_output_dir, 17, 17) == 0) {
            
            printf("--- Running User-Provided AI for OCR ---\n");
            char command[1024];
            const char* ai_executable = "letter_recognition/letter_recognition/ocr_network";
            const char* ai_input_json = "output/temp_processing/metadata.json";
            const char* ai_output_json = "ai_output.json";

            snprintf(command, sizeof(command), "%s -json %s %s", ai_executable, ai_input_json, ai_output_json);
            
            int ai_result = system(command);

            if (ai_result == 0) {
                printf("--- AI processing complete. Calling solver. ---\n");
                int solution_count = 0;
                WordSolution* solutions = solve_word_search_from_json(ai_output_json, &solution_count);
                
                if (solutions) {
                    for(int i=0; i<solution_count; ++i) free(solutions[i].word);
                    free(solutions);
                }
            } else {
                fprintf(stderr, "--- User-Provided AI failed to execute correctly. ---\n");
            }

            printf("--- Full Pipeline Successful ---\n");
        } else {
            fprintf(stderr, "--- Segmentation Failed ---\n");
        }
    } else {
        fprintf(stderr, "--- Preprocessing Failed ---\n");
    }

    gtk_button_set_label(GTK_BUTTON(app_data->solve_button), "Solve Grid");
    gtk_widget_set_sensitive(app_data->solve_button, TRUE);
    printf("Solving complete! Button restored.\n");
}

static void on_open_image_clicked(G_GNUC_UNUSED GtkWidget *widget, AppGtk *app_data) {
    GtkWidget *dialog = gtk_file_chooser_dialog_new("Open Image File", app_data->window, GTK_FILE_CHOOSER_ACTION_OPEN,
                                                    "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Images (PNG, JPG, BMP)");
    gtk_file_filter_add_mime_type(filter, "image/png");
    gtk_file_filter_add_mime_type(filter, "image/jpeg");
    gtk_file_filter_add_mime_type(filter, "image/bmp");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (app_data->current_image_path) g_free(app_data->current_image_path);
        app_data->current_image_path = filename;
        gtk_image_set_from_file(app_data->image_display, filename);
        app_data->image_loaded = TRUE;
        gtk_widget_set_sensitive(app_data->solve_button, TRUE);
        printf("Image loaded: %s\n", filename);
    }
    gtk_widget_destroy(dialog);
}

static void activate(GtkApplication *gtk_app, AppGtk *app_data) {
    GtkWidget *window, *vbox, *hbox_buttons, *open_button, *scrolled_window;
    window = gtk_application_window_new(gtk_app);
    gtk_window_set_title(GTK_WINDOW(window), "OCR Word Search Solver");
    gtk_window_set_default_size(GTK_WINDOW(window), 1024, 768);
    app_data->window = GTK_WINDOW(window);
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    hbox_buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_start(hbox_buttons, 10);
    gtk_widget_set_margin_top(hbox_buttons, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_buttons, FALSE, FALSE, 0);
    open_button = gtk_button_new_with_label("Open Image");
    g_signal_connect(open_button, "clicked", G_CALLBACK(on_open_image_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(hbox_buttons), open_button, FALSE, FALSE, 0);
    app_data->solve_button = gtk_button_new_with_label("Solve Grid");
    gtk_widget_set_sensitive(app_data->solve_button, FALSE);
    g_signal_connect(app_data->solve_button, "clicked", G_CALLBACK(on_solve_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(hbox_buttons), app_data->solve_button, FALSE, FALSE, 0);
    app_data->image_display = GTK_IMAGE(gtk_image_new());
    scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scrolled_window), GTK_WIDGET(app_data->image_display));
    gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 10);
    gtk_widget_show_all(window);
}

static void cleanup_app(AppGtk *app_data) {
    if (app_data->current_image_path) g_free(app_data->current_image_path);
}

int main(int argc, char **argv) {
    GtkApplication *gtk_app;
    int status;
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        fprintf(stderr, "SDL Init failed: %s\n", SDL_GetError());
        return 1;
    }
    memset(&app, 0, sizeof(AppGtk));
    gtk_app = gtk_application_new("fr.epita.ocr.wordsearch", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(gtk_app, "activate", G_CALLBACK(activate), &app);
    status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    cleanup_app(&app);
    g_object_unref(gtk_app);
    SDL_Quit();
    printf("Application closed successfully\n");
    return status;
}