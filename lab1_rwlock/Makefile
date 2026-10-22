CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -pthread -D_DEFAULT_SOURCE -Iinclude
LDLIBS  := -pthread

SAN     ?=
BUILD   ?= build
BIN     ?= program

SRC     := src/my_rwlock.c src/rw_lock.c src/sorted_list.c \
           src/benchmark.c src/cli.c src/main.c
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
	./build/tsan/program my 8 1000 100000 0.8 0.1

asan:
	$(MAKE) BUILD=build/asan BIN=build/asan/program SAN="-fsanitize=address,undefined -g"
	./build/asan/program my 8 1000 100000 0.8 0.1

bench: $(BIN)
	./scripts/bench.sh

clean:
	rm -rf build program

-include $(wildcard $(BUILD)/*.d)
