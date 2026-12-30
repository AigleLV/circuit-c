CC      := cc
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -Iinclude -MMD -MP
LDFLAGS :=
LDLIBS  := -lraylib -lm
SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)
BIN     := bin/circuit

# macOS : raylib est installé avec Homebrew (brew install raylib).
# -isystem au lieu de -I : les éventuels warnings venant de raylib.h sont ignorés.
ifeq ($(shell uname -s),Darwin)
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null)
    CFLAGS  += -isystem $(BREW_PREFIX)/include
    LDFLAGS += -L$(BREW_PREFIX)/lib
endif

all: $(BIN)

$(BIN): $(OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) $(LDLIBS) -o $@

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: $(BIN)
	./$(BIN) $(CIRCUIT)

# La simulation seule, compilée SANS raylib : si un de ces fichiers en dépend, ça ne compile pas
SIM := $(filter-out src/main.c src/mode_play.c src/mode_train.c src/render.c, $(SRC))

sim:
	@mkdir -p bin
	$(CC) -Wall -Wextra -Werror -std=c11 -O2 -Iinclude $(SIM) tests/sim.c -lm -o bin/sim
	./bin/sim

# Les tests du réseau de neurones
test:
	@mkdir -p bin
	$(CC) -Wall -Wextra -Werror -std=c11 -O2 -Iinclude $(SIM) tests/test_nn.c -lm -o bin/test_nn
	./bin/test_nn

# Entraîner l'IA, sans fenêtre
train: $(BIN)
	@mkdir -p brains logs
	./$(BIN) --train $(or $(CIRCUIT),circuits/ovale.txt) $(or $(VOITURE),voitures/gt.txt)

# Faire passer un cerveau sur tous les circuits
eval: $(BIN)
	./$(BIN) --eval $(or $(CERVEAU),brains/Ovale_GT.bin) $(or $(VOITURE),voitures/gt.txt)

debug: CFLAGS  += -g -O0 -fsanitize=address,undefined
debug: LDFLAGS += -fsanitize=address,undefined
debug: clean $(BIN)

clean:
	rm -rf build bin

# -MMD -MP génère des fichiers .d : si un .h change, les .c qui l'incluent sont recompilés.
-include $(OBJ:.o=.d)

.PHONY: all run sim train eval test debug clean
