CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -pthread -D_DEFAULT_SOURCE -Iinclude
LDLIBS  := -pthread -lm

SAN     ?=
BUILD   ?= build
BIN     ?= program

SRC     := src/point.c src/mandelbrot.c src/sampler.c src/parallel_search.c \
           src/csv_writer.c src/cli.c src/main.c
OBJ     := $(SRC:src/%.c=$(BUILD)/%.o)

.PHONY: all tsan asan bench clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(SAN) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

tsan:
	$(MAKE) BUILD=build/tsan BIN=build/tsan/program SAN="-fsanitize=thread -g"
	./build/tsan/program 8 100000

asan:
	$(MAKE) BUILD=build/asan BIN=build/asan/program SAN="-fsanitize=address,undefined -g"
	./build/asan/program 8 100000

bench: $(BIN)
	./scripts/bench.sh

clean:
	rm -rf build program mandelbrot.csv

-include $(wildcard $(BUILD)/*.d)
