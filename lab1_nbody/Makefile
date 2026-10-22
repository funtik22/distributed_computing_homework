CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -pthread -D_DEFAULT_SOURCE -Iinclude
LDLIBS  := -pthread -lm

SAN     ?=
BUILD   ?= build
BIN     ?= program

SRC     := src/bodies.c src/physics.c src/barrier.c src/input.c \
           src/output.c src/cli.c src/simulation.c src/main.c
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
	./scripts/gen_input.sh 200 1 > build/tsan/input.txt
	./build/tsan/program 8 0.5 build/tsan/input.txt 0.01

asan:
	$(MAKE) BUILD=build/asan BIN=build/asan/program SAN="-fsanitize=address,undefined -g"
	./scripts/gen_input.sh 200 1 > build/asan/input.txt
	./build/asan/program 8 0.5 build/asan/input.txt 0.01

bench: $(BIN)
	./scripts/bench.sh

clean:
	rm -rf build program trajectories.csv

-include $(wildcard $(BUILD)/*.d)
