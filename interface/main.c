/*
 * OCR Word Search Solver - Main Interface (GTK 3)
 * EPITA S3 Project 2024/2025
 */

#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Global structure to hold application state, similar to 'App' in SDL */
typedef struct {
    GtkWindow *window;          /* Main application window */
    GtkImage *image_display;    /* Widget to display the loaded image */
    GtkWidget *solve_button;    /* "Solve Grid" button */
    gchar *current_image_path;  /* Path to the currently loaded image */
    gboolean image_loaded;      /* TRUE if an image is loaded */
} AppGtk;

/* Global application state instance */
AppGtk app;

/* --- Fonctions de gestion de l'interface --- */

/**
 * @brief Fonction de rappel pour rétablir l'état du bouton après un délai.
 * Cette fonction est appelée par g_timeout_add_seconds_full.
 * @param user_data Le GtkWidget* du bouton à rétablir.
 * @return G_SOURCE_REMOVE (FALSE) pour que le timer s'arrête.
 */
static gboolean restore_solve_button_state(gpointer user_data)
{
    GtkWidget *widget = GTK_WIDGET(user_data);
    
    // Rétablissement de l'état du bouton
    gtk_button_set_label(GTK_BUTTON(widget), "Solve Grid");
    gtk_widget_set_sensitive(widget, TRUE);

    printf("Solving complete! Button restored.\n");
    
    // Retourne G_SOURCE_REMOVE (FALSE) pour ne pas répéter le timer
    return G_SOURCE_REMOVE;
}


/**
 * @brief Ouvre une boîte de dialogue de fichier native pour choisir une image.
 */
static void on_open_image_clicked(G_GNUC_UNUSED GtkWidget *widget, AppGtk *app_data)
{
    GtkWidget *dialog;
    GtkFileChooserAction action = GTK_FILE_CHOOSER_ACTION_OPEN;
    gint res;

    /* Create a native file chooser dialog */
    dialog = gtk_file_chooser_dialog_new("Open Image File",
                                         app_data->window,
                                         action,
                                         "_Cancel", GTK_RESPONSE_CANCEL,
                                         "_Open", GTK_RESPONSE_ACCEPT,
                                         NULL);
    
    /* Add filters for common image files */
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "Images (PNG, JPG, BMP)");
    gtk_file_filter_add_mime_type(filter, "image/png");
    gtk_file_filter_add_mime_type(filter, "image/jpeg");
    gtk_file_filter_add_mime_type(filter, "image/bmp");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), filter);
    
    GtkFileFilter *all_filter = gtk_file_filter_new();
    gtk_file_filter_set_name(all_filter, "All Files");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dialog), all_filter);

    res = gtk_dialog_run(GTK_DIALOG(dialog));

    if (res == GTK_RESPONSE_ACCEPT)
    {
        GtkFileChooser *chooser = GTK_FILE_CHOOSER(dialog);
        gchar *filename = gtk_file_chooser_get_filename(chooser);
        
        /* Free previous path */
        if (app_data->current_image_path) {
            g_free(app_data->current_image_path);
        }
        app_data->current_image_path = filename;

        /* Load and display the image using GTK/GDK pixbuf */
        gtk_image_set_from_file(app_data->image_display, filename);
        
        app_data->image_loaded = TRUE;
        
        /* Enable the Solve button */
        gtk_widget_set_sensitive(app_data->solve_button, TRUE);
        
        printf("Image loaded: %s\n", filename);
    }

    gtk_widget_destroy(dialog);
}

/**
 * @brief Gère le clic sur le bouton "Solve Grid" (Résoudre).
 */
static void on_solve_clicked(G_GNUC_UNUSED GtkWidget *widget, AppGtk *app_data)
{
    if (app_data->image_loaded)
    {
        printf("Solve button clicked for image: %s\n", app_data->current_image_path);
        printf("TODO: Implement grid solving...\n");

        /* Simulate solving delay */
        gtk_button_set_label(GTK_BUTTON(app_data->solve_button), "Solving...");
        gtk_widget_set_sensitive(app_data->solve_button, FALSE);
        
        /* Use g_timeout_add_seconds_full to call restore_solve_button_state after 3 seconds. */
        g_timeout_add_seconds_full(G_PRIORITY_DEFAULT, 
                                   3,
                                   restore_solve_button_state,
                                   app_data->solve_button,
                                   NULL); 
    }
}

/**
 * @brief Initialise et configure la fenêtre principale de l'application.
 */
static void activate(GtkApplication *gtk_app, AppGtk *app_data)
{
    GtkWidget *window;
    GtkWidget *vbox;
    GtkWidget *hbox_buttons;
    GtkWidget *open_button;
    GtkWidget *scrolled_window;

    /* 1. Create the main window */
    window = gtk_application_window_new(gtk_app);
    gtk_window_set_title(GTK_WINDOW(window), "OCR Word Search Solver (GTK)");
    gtk_window_set_default_size(GTK_WINDOW(window), 1024, 768);
    app_data->window = GTK_WINDOW(window);

    /* 2. Main vertical container (VBox) */
    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), vbox);

    /* 3. Horizontal container for buttons (HBox) */
    hbox_buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_start(hbox_buttons, 10);
    gtk_widget_set_margin_top(hbox_buttons, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_buttons, FALSE, FALSE, 0);
    
    /* 4. "Open Image" button */
    open_button = gtk_button_new_with_label("Open Image");
    g_signal_connect(open_button, "clicked", 
                     G_CALLBACK(on_open_image_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(hbox_buttons), open_button, FALSE, FALSE, 0);

    /* 5. "Solve Grid" button */
    app_data->solve_button = gtk_button_new_with_label("Solve Grid");
    /* Disable Solve button until an image is loaded */
    gtk_widget_set_sensitive(app_data->solve_button, FALSE);
    g_signal_connect(app_data->solve_button, "clicked",
                     G_CALLBACK(on_solve_clicked), app_data);
    gtk_box_pack_start(GTK_BOX(hbox_buttons), app_data->solve_button, FALSE, FALSE, 0);

    /* 6. Image display area (GtkImage inside GtkScrolledWindow) */
    app_data->image_display = GTK_IMAGE(gtk_image_new());
    
    /* Scrolled Window for zoom/pan functionality (automatic) */
    scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window),
                                   GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_min_content_width(GTK_SCROLLED_WINDOW(scrolled_window), 500);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scrolled_window), 500);

    /* Add the image widget to the scrollable area */
    gtk_container_add(GTK_CONTAINER(scrolled_window), 
                      GTK_WIDGET(app_data->image_display));
    
    /* Pack the scrolled window (image area) to fill the remaining space */
    gtk_box_pack_start(GTK_BOX(vbox), scrolled_window, TRUE, TRUE, 10);
    
    /* Show the main window and all its contents */
    gtk_widget_show_all(window);
}

/**
 * @brief Nettoie les ressources allouées.
 */
static void cleanup_app(AppGtk *app_data)
{
    /* Free the allocated image path string */
    if (app_data->current_image_path) {
        g_free(app_data->current_image_path);
    }
}

/**
 * @brief Point d'entrée principal.
 */
int main(int argc, char **argv)
{
    GtkApplication *gtk_app;
    int status;

    /* Initialize the application state */
    memset(&app, 0, sizeof(AppGtk));
    app.image_loaded = FALSE;

    /* Print usage (same as your SDL version) */
    printf("=== OCR Word Search Solver ===\n");
    printf("Usage: ./main\n\n");
    printf("Controls:\n");
    printf("  Click 'Open Image' : Open native file dialog\n");
    printf("  Click 'Solve Grid' : Trigger the solver\n");
    printf("  Scrollbars         : Pan image (if it's larger than the window)\n");
    printf("  Window close button: Quit\n\n");

    /* Create the GTK application instance */
    gtk_app = gtk_application_new("fr.epita.ocr.wordsearch", G_APPLICATION_DEFAULT_FLAGS);
    
    /* Connect the 'activate' signal (when the app starts) */
    g_signal_connect(gtk_app, "activate", G_CALLBACK(activate), &app);
    
    /* Run the GTK main loop */
    status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
    
    /* Cleanup resources before exiting */
    cleanup_app(&app);
    
    g_object_unref(gtk_app);

    printf("Application closed successfully\n");
    return status;
}