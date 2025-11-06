# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS = 

# SDL2 flags
SDL_CFLAGS = $(shell sdl2-config --cflags)
SDL_LDFLAGS = $(shell sdl2-config --libs) -lSDL2_image -lSDL2_ttf

# Target executable
TARGET = main

# Source files
SRC = main.c

# Object files
OBJ = $(SRC:.c=.o)

# Default target
all: $(TARGET)

# Build main interface
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LDFLAGS)

# Compile object files with SDL flags
%.o: %.c
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(TARGET) $(OBJ)

# Rebuild everything
re: clean all

# Run the program
run: $(TARGET)
	./$(TARGET)

# Run with an example image
run-test: $(TARGET)
	./$(TARGET) test_image.png

# Install dependencies (Ubuntu/Debian)
install-deps:
	@echo "Installing SDL2 dependencies..."
	sudo apt-get update
	sudo apt-get install -y libsdl2-dev libsdl2-image-dev \
	                        libsdl2-ttf-dev

# Check if SDL2 is installed
check-sdl:
	@echo "Checking SDL2 installation..."
	@sdl2-config --version || echo "SDL2 not found!"
	@echo "SDL2 compile flags: $(SDL_CFLAGS)"
	@echo "SDL2 link flags: $(SDL_LDFLAGS)"

# Show help
help:
	@echo "Available targets:"
	@echo "  make          - Compile the interface"
	@echo "  make clean    - Remove compiled files"
	@echo "  make re       - Recompile everything"
	@echo "  make run      - Run the program"
	@echo "  make run-test - Run with test image"
	@echo "  make check-sdl- Check SDL2 installation"
	@echo "  make help     - Show this help"

# Phony targets
.PHONY: all clean re run run-test install-deps check-sdl help
