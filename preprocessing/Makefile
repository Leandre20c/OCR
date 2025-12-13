CC = gcc
CFLAGS = -Wall -Wextra -Werror -g
LDFLAGS = -lSDL2 -lSDL2_image -lm

SOURCES = main.c ui.c loader.c grayscale.c rotation.c grilledetect.c contrast.c filter.c 
OBJECTS = $(SOURCES:.c=.o)
EXECUTABLE = preprocessing

all: $(EXECUTABLE)

$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(EXECUTABLE)
	rm -f coordinates.txt
	rm -f output_detected.png



# Tests
test: $(EXECUTABLE)
	./$(EXECUTABLE)

