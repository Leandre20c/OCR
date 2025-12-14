# OCR Word Search Solver

This project is a C application designed to solve word search puzzles from an image. It uses a GTK-based graphical interface and a pipeline of modules to perform this task.

The application is now composed of four main modules:
1.  **Interface**: A GTK-based graphical interface that allows the user to load an image.
2.  **Preprocessing**: A series of image processing operations to detect the word search grid and the list of words to find.
3.  **Segmentation**: Extracts individual characters from the grid and word list and generates a metadata file describing them.
4.  **Letter Recognition**: A user-provided neural network that takes the output of the segmentation module, performs OCR, and produces a JSON file of the recognized grid and words.
5.  **Solver**: Reads the JSON file from the recognition module and solves the word search puzzle.

## Project Structure

The project is organized into the following directories:

- `bin/`: Contains the final compiled executable (`solver`).
- `build/`: Contains intermediate object files (`.o`) generated during compilation.
- `src/`: Contains all C source code for the main application pipeline.
- `include/`: Contains all header files for the main application.
- `assets/`: Contains assets like fonts.
- `letter_recognition/`: Contains the user-provided, pre-trained neural network for character recognition.

## Dependencies

To build and run this project, you need the following libraries:

-   GCC (or another C compiler)
-   Make
-   GTK+ 3.0
-   SDL2
-   SDL2_image
-   Jansson (for JSON parsing)

On a Debian-based system (like Ubuntu), you can install them with:
```bash
sudo apt-get update
sudo apt-get install build-essential libgtk-3-dev libsdl2-dev libsdl2-image-dev libjansson-dev
```

You can verify your dependencies by running the `check_deps.sh` script included in the project (though it has been removed in the final cleanup, it can be restored from git history).

## How to Build

A unified `Makefile` is provided that builds both the main application and the user-provided AI module. To build the entire project, simply run `make` in the root directory:

```bash
make
```

This will:
1.  Compile the user-provided AI in `letter_recognition/letter_recognition/`.
2.  Copy the necessary AI weights file (`ocr_weights.dat`) to the root directory.
3.  Compile all the modules of the main application.
4.  Link everything into the final executable: `bin/solver`.

## How to Run

After building the project, you can run the application with:

```bash
make run
```
or
```bash
./bin/solver
```

This will launch the GUI. Click "Open Image" to select a word search puzzle image, then click "Solve Grid" to start the full processing pipeline. The results from the solver will be printed to the console.

## Cleaning Up

To remove all generated files (executables, object files, intermediate processing files, and copied weights), you can run:

```bash
make clean
```