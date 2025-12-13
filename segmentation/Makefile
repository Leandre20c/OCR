# --- CONFIGURATION ---

# Compilateur
CC = gcc

# Flags de compilation :
# -Wall -Wextra : Affiche tous les avertissements (bon pour le debug)
# -O2 : Optimisation pour la vitesse
# -std=c99 : Standard C requis
# -Iinclude : Cherche les headers .h dans le dossier include
# $(shell sdl2-config --cflags) : Ajoute automatiquement les chemins SDL2
CFLAGS = -Wall -Wextra -O2 -std=c99 -Iinclude $(shell sdl2-config --cflags)

# Flags de l'éditeur de liens (Linker) :
# $(shell sdl2-config --libs) : Ajoute les libs SDL2
# -lSDL2_image : Ajoute l'extension Image
# -lm : Ajoute la bibliothèque Math (indispensable pour sqrt, pow...)
LDFLAGS = $(shell sdl2-config --libs) -lSDL2_image -lm

# Dossiers
SRCDIR = src
OBJDIR = obj
BINDIR = bin

# --- AUTOMATISATION ---

# Trouve tous les fichiers .c dans src/ (ex: src/main.c src/extractor.c src/list_solver.c)
SRCS = $(wildcard $(SRCDIR)/*.c)

# Génère la liste des objets correspondants dans obj/ (ex: obj/main.o ...)
OBJS = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

# Nom de l'exécutable final
TARGET = $(BINDIR)/segmentation

# --- RÈGLES ---

# Règle par défaut
all: $(TARGET)

# Édition de liens (Création de l'exécutable)
$(TARGET): $(OBJS)
	@mkdir -p $(BINDIR)
	@echo "Linking $@"
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

# Compilation (Création des fichiers objets .o)
$(OBJDIR)/%.o: $(SRCDIR)/%.c
	@mkdir -p $(OBJDIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Nettoyage des fichiers de compilation
clean:
	@echo "Cleaning build files..."
	rm -rf $(OBJDIR) $(BINDIR)

# Nettoyage des fichiers de sortie (images générées)
clean-output:
	@echo "Cleaning output directory..."
	rm -rf output/

# Nettoyage total
clean-all: clean clean-output

# Raccourci pour lancer le programme sur l'image 1 (exemple)
run: $(TARGET)
	./$(TARGET) input/image1 17 17

# Aide
help:
	@echo "Commandes disponibles :"
	@echo "  make         : Compile le projet"
	@echo "  make clean   : Supprime les fichiers temporaires"
	@echo "  make run     : Lance le programme test"




