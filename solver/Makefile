# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS = 

# SDL2 flags
SDL_CFLAGS = $(shell sdl2-config --cflags)
SDL_LDFLAGS = $(shell sdl2-config --libs) -lSDL2_image

# Target executables
SOLVER = solver
MAIN = main

# Source files
SOLVER_SRC = solver.c
MAIN_SRC = main.c

# Object files
SOLVER_OBJ = $(SOLVER_SRC:.c=.o)
MAIN_OBJ = $(MAIN_SRC:.c=.o)

# Default target
all: $(SOLVER) $(MAIN)

# Build solver
$(SOLVER): $(SOLVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Build main interface
$(MAIN): $(MAIN_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(SDL_LDFLAGS)

# Compile solver object files
solver.o: solver.c
	$(CC) $(CFLAGS) -c $< -o $@

# Compile main object files with SDL flags
main.o: main.c
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -f $(SOLVER) $(MAIN) $(SOLVER_OBJ) $(MAIN_OBJ)

# Rebuild everything
re: clean all

# Run tests on solver
test: $(SOLVER)
	@echo "=== Running solver tests ==="
	@echo "Test 1: horizontal"
	@./$(SOLVER) test_grid horizontal || true
	@echo "\nTest 2: vertical"
	@./$(SOLVER) test_grid vertical || true
	@echo "\nTest 3: diagonal"
	@./$(SOLVER) test_grid diagonal || true

# Phony targets
.PHONY: all clean re test
