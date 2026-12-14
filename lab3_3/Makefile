CC       := mpicc
CPPFLAGS := -Iinclude
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
LDLIBS   := -lm

BUILD    := build
BIN      := dirichlet_mpi
SRC      := src/main.c src/cli.c src/grid.c src/parallel.c src/solver.c src/output.c
OBJ      := $(SRC:src/%.c=$(BUILD)/%.o)

.PHONY: all bench clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD):
	mkdir -p $@

bench: $(BIN)
	./scripts/bench.sh

clean:
	rm -rf $(BUILD) $(BIN)

-include $(OBJ:.o=.d)
