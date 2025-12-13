CC = gcc
CFLAGS = -Wall -g `sdl2-config --cflags`
LDFLAGS = `sdl2-config --libs` -lSDL2_image
SRC = main.c grid.c image_utils.c
OBJ = $(SRC:.c=.o)
BIN = extract_letters
all: $(BIN)
$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
clean:
	rm -f *.o $(BIN)


