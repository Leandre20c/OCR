# Makefile for OCR Word Search Solver

# --- Variables ---

# Compiler
CC = gcc

# Executable Names
TARGET = bin/solver

# Directories
SRCDIR = src
OBJDIR = build
BINDIR = bin
INCDIR = include

# --- Source Files ---

# Main application sources
APP_MAIN_SRC = $(SRCDIR)/interface/interface_main.c
APP_OTHER_SOURCES = $(wildcard $(SRCDIR)/preprocessing/*.c) \
                    $(wildcard $(SRCDIR)/segmentation/*.c) \
                    $(wildcard $(SRCDIR)/solver/*.c)

# --- Object Files ---
APP_MAIN_OBJ = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(APP_MAIN_SRC))
APP_OTHER_OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(APP_OTHER_SOURCES))

# --- Flags ---

# CFLAGS: Compiler flags
CFLAGS = -g -Wall -Wextra -I$(INCDIR) \
         $(shell pkg-config --cflags gtk+-3.0 sdl2 SDL2_image jansson)

# LDFLAGS: Linker flags
LDFLAGS = $(shell pkg-config --libs gtk+-3.0 sdl2 SDL2_image jansson) -lm

# --- Rules ---

.PHONY: all clean run build_ai

# Default rule
all: build_ai $(TARGET)

# Rule to build the user's AI
build_ai:
	@echo "--- Building User-Provided AI ---"
	@$(MAKE) -C letter_recognition/letter_recognition/
	@echo "--- Copying AI weights ---"
	@cp letter_recognition/letter_recognition/ocr_weights.dat .
	@echo "--- Setting execute permissions for AI executable ---"
	@chmod +x letter_recognition/letter_recognition/ocr_network

# Rule to link the main solver executable
$(TARGET): $(APP_MAIN_OBJ) $(APP_OTHER_OBJS)
	@mkdir -p $(BINDIR)
	@echo "LD  $@"
	@$(CC) $^ -o $@ $(LDFLAGS)

# Rule to compile main application source files
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(@D)
	@echo "CC  $@"
	@$(CC) $(CFLAGS) -c $< -o $@

# Rule to clean up the project
clean:
	@echo "CLEAN"
	@rm -rf $(OBJDIR) $(BINDIR) temp_processing output cache *.dat

# Rule to run the executable
run: all
	@echo "RUN  $(TARGET)"
	@./$(TARGET)