CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
CPPFLAGS := -Iinclude
OMPFLAGS := -fopenmp
LDLIBS  := -lm

BUILD   := build
BIN     := option_price
SRC     := src/main.c src/cli.c src/generator.c src/option.c src/output.c
OBJ     := $(SRC:src/%.c=$(BUILD)/%.o)

.PHONY: all bench clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(OMPFLAGS) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(OMPFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

bench: $(BIN)
	./scripts/bench.sh

clean:
	rm -rf $(BUILD) $(BIN)

-include $(OBJ:.o=.d)
