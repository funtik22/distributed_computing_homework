CC      := gcc
CFLAGS  := -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS := -Iinclude
OPENMP  := -fopenmp
LDLIBS  := -lm

BUILD   := build
BIN     := convex_hull
SRC     := src/main.c src/cli.c src/io.c src/point.c src/hull.c
OBJ     := $(SRC:src/%.c=$(BUILD)/%.o)

.PHONY: all clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) $(OPENMP) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OPENMP) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD) $(BIN)

-include $(OBJ:.o=.d)
