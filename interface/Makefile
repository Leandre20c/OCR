## 🎨 Makefile pour une application C utilisant GTK 3
# Remplace les dépendances SDL2 par GTK 3

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS =

# 💡 GTK 3 flags (remplace SDL_CFLAGS et SDL_LDFLAGS)
# pkg-config récupère les drapeaux de compilation et d'édition de liens pour GTK 3
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-3.0)
GTK_LDFLAGS = $(shell pkg-config --libs gtk+-3.0)

# Target executable
TARGET = main

# Source files
SRC = main.c

# Object files
OBJ = $(SRC:.c=.o)

# Default target
all: $(TARGET)

## 🔨 Build main interface
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(GTK_LDFLAGS)

## ⚙️ Compile object files with GTK flags
%.o: %.c
	$(CC) $(CFLAGS) $(GTK_CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(TARGET) $(OBJ)

# Rebuild everything
re: clean all

# Run the program
run: $(TARGET)
	./$(TARGET)

# Run with an example image (GTK will handle the command line arg differently)
run-test: $(TARGET)
	./$(TARGET)

# Install dependencies (Ubuntu/Debian)
install-deps:
	@echo "Installing GTK 3 dependencies..."
	sudo apt-get update
	sudo apt-get install -y libgtk-3-dev

# Check if GTK 3 is installed
check-gtk:
	@echo "Checking GTK 3 installation..."
	@pkg-config --modversion gtk+-3.0 || echo "GTK 3 not found!"
	@echo "GTK 3 compile flags: $(GTK_CFLAGS)"
	@echo "GTK 3 link flags: $(GTK_LDFLAGS)"

# Show help
help:
	@echo "Available targets:"
	@echo "  make            - Compile the interface (GTK 3)"
	@echo "  make clean      - Remove compiled files"
	@echo "  make re         - Recompile everything"
	@echo "  make run        - Run the program"
	@echo "  make install-deps - Install GTK 3 dependencies (Debian/Ubuntu)"
	@echo "  make check-gtk  - Check GTK 3 installation"
	@echo "  make help       - Show this help"

# Phony targets
.PHONY: all clean re run run-test install-deps check-gtk help
