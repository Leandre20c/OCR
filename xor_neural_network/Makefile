CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g -Iinclude
LDFLAGS = -lm

SRCDIR = src
OBJDIR = obj

# Source files
COMMON_SRC = $(SRCDIR)/neuron.c $(SRCDIR)/network.c $(SRCDIR)/training.c
COMMON_OBJ = $(COMMON_SRC:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

# Targets
TRAIN = train
TEST = test
VIEW = view

all: $(OBJDIR) $(TRAIN) $(TEST) $(VIEW)

$(OBJDIR):
	mkdir -p $(OBJDIR)

$(OBJDIR)/%.o: $(SRCDIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TRAIN): $(COMMON_OBJ) $(OBJDIR)/train.o
	$(CC) $^ -o $@ $(LDFLAGS)

$(TEST): $(COMMON_OBJ) $(OBJDIR)/test.o
	$(CC) $^ -o $@ $(LDFLAGS)

$(VIEW): $(COMMON_OBJ) $(OBJDIR)/view.o
	$(CC) $^ -o $@ $(LDFLAGS)

# Clean
clean:
	rm -rf $(OBJDIR) $(TRAIN) $(TEST) $(VIEW) *.dat

demo: all
	@echo "\n=========================================="
	@echo "  XOR NEURAL NETWORK DEMO"
	@echo "==========================================\n"
	@echo "Step 1: Training the network..."
	@./$(TRAIN)
	@echo "\n\nStep 2: Viewing network weights..."
	@./$(VIEW)
	@echo "\n\nStep 3: Testing cases..."
	@./$(TEST) 0 0
	@./$(TEST) 0 1
	@./$(TEST) 1 0
	@./$(TEST) 1 1

.PHONY: all clean demo
