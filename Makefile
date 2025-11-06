CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = -lm -lSDL2 -lSDL2_image

SRCS = main.c image.c segmentation.c
OBJS = $(SRCS:.c=.o)
TARGET = segmentation

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $(TARGET)..."
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)
	@echo "✓ Build complete!"

%.o: %.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	@echo "Running segmentation..."
	@./$(TARGET)

clean:
	@echo "Cleaning build files (.o and executable)..."
	@rm -f $(OBJS) $(TARGET)
	@echo "✓ Clean complete!"

clean-dataset:
	@echo "Removing dataset folder..."
	@rm -rf dataset/
	@echo "✓ Dataset removed!"

clean-all: clean clean-dataset
	@echo "✓ Everything cleaned!"

help:
	@echo "P2 Segmentation Makefile"
	@echo "========================"
	@echo ""
	@echo "Available targets:"
	@echo "  make           - Compile the project"
	@echo "  make run       - Compile and run"
	@echo "  make clean     - Remove .o files and executable ONLY"
	@echo "  make clean-dataset - Remove dataset/ folder ONLY"
	@echo "  make clean-all - Remove all generated files"
	@echo "  make help      - Show this help"
	@echo ""
	@echo "Source files kept: *.c *.h coordinates.txt *.png *.bmp"
	@echo ""
	@echo "Usage examples:"
	@echo "  ./segmentation"
	@echo "  ./segmentation coordinates.txt output_detected.png dataset"

.PHONY: all run clean clean-dataset clean-all help
