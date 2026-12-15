NAME    = diorama
CC      = gcc

SRC_DIR = src
OBJ_DIR = obj

SRC     = $(SRC_DIR)/main.c \
          $(SRC_DIR)/core/camera.c \
          $(SRC_DIR)/core/asset_path.c \
          $(SRC_DIR)/core/settings.c \
          $(SRC_DIR)/core/script.c \
          $(SRC_DIR)/world/blocktype.c \
          $(SRC_DIR)/world/level.c \
          $(SRC_DIR)/world/movement.c \
          $(SRC_DIR)/world/platform.c $(SRC_DIR)/world/switches.c $(SRC_DIR)/world/patrol.c $(SRC_DIR)/entities/burr.c \
          $(SRC_DIR)/render/block_render.c \
          $(SRC_DIR)/render/island_base.c \
          $(SRC_DIR)/render/switch_render.c $(SRC_DIR)/render/burr_render.c $(SRC_DIR)/render/petal.c \
          $(SRC_DIR)/render/lighting.c \
          $(SRC_DIR)/render/vegetation.c \
          $(SRC_DIR)/render/sky.c \
          $(SRC_DIR)/render/backdrop.c \
          $(SRC_DIR)/render/title_logo.c \
          $(SRC_DIR)/render/rocket.c \
          $(SRC_DIR)/render/collectible.c \
          $(SRC_DIR)/render/crystal_hue.c \
          $(SRC_DIR)/render/dust.c \
          $(SRC_DIR)/render/snow.c \
          $(SRC_DIR)/render/postfx.c \
          $(SRC_DIR)/render/shadow.c \
          $(SRC_DIR)/render/dressing.c \
          $(SRC_DIR)/entities/player.c \
          $(SRC_DIR)/entities/crank.c \
          $(SRC_DIR)/ui/ui.c \
          $(SRC_DIR)/ui/settings_menu.c \
          $(SRC_DIR)/game/game.c \
          $(SRC_DIR)/game/game_draw.c \
          $(SRC_DIR)/game/game_menu.c \
          $(SRC_DIR)/game/editor.c \
          $(SRC_DIR)/game/world.c \
          $(SRC_DIR)/core/progress.c \
          $(SRC_DIR)/core/sfx.c \
          $(SRC_DIR)/core/i18n.c
OBJ     = $(SRC:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEP     = $(OBJ:.o=.d)

ifeq ($(OS),Windows_NT)
# Windows: MSYS2 UCRT64 (pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib make)
EXE     = .exe
INCS    =
LDFLAGS = -lraylib -lglfw3 -lopengl32 -lgdi32 -lwinmm -lm
else
# Linux / X11: raylib installed in /usr/local
EXE     =
INCS    = -I/usr/local/include
LDFLAGS = -L/usr/local/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

BIN     = $(NAME)$(EXE)
CFLAGS  = -Wall -Wextra -std=c99 -g -I$(SRC_DIR) $(INCS) -MMD -MP

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

TEST_SRC = tests/test_movement.c $(SRC_DIR)/world/solver.c $(SRC_DIR)/game/world.c $(SRC_DIR)/core/progress.c $(SRC_DIR)/core/i18n.c $(SRC_DIR)/core/settings.c $(SRC_DIR)/world/level.c $(SRC_DIR)/world/movement.c $(SRC_DIR)/world/platform.c $(SRC_DIR)/world/switches.c $(SRC_DIR)/world/patrol.c $(SRC_DIR)/entities/burr.c \
           $(SRC_DIR)/world/blocktype.c $(SRC_DIR)/render/block_render.c $(SRC_DIR)/render/switch_render.c $(SRC_DIR)/render/lighting.c $(SRC_DIR)/core/asset_path.c

SOLVER_SRC = $(SRC_DIR)/world/solver.c $(SRC_DIR)/world/level.c $(SRC_DIR)/world/movement.c $(SRC_DIR)/world/platform.c $(SRC_DIR)/world/switches.c \
             $(SRC_DIR)/world/blocktype.c $(SRC_DIR)/render/block_render.c $(SRC_DIR)/render/switch_render.c $(SRC_DIR)/render/lighting.c $(SRC_DIR)/core/asset_path.c
SOLVER_BIN = tools/level_solver/diorama_solve$(EXE)

solver: $(SOLVER_BIN)

$(SOLVER_BIN): tools/level_solver/diorama_solve.c $(SOLVER_SRC) $(SRC_DIR)/world/solver.h
	$(CC) -Wall -Wextra -std=c99 -O2 -g -I$(SRC_DIR) $(INCS) tools/level_solver/diorama_solve.c $(SOLVER_SRC) -o $@ $(LDFLAGS)

test: $(SOLVER_BIN)
	$(CC) -Wall -Wextra -std=c99 -g -I$(SRC_DIR) $(INCS) $(TEST_SRC) -o test_movement$(EXE) $(LDFLAGS)
	./test_movement$(EXE)
	rm -f test_movement$(EXE)
	$(CC) -Wall -Wextra -std=c99 -g -I$(SRC_DIR) $(INCS) tests/test_solver.c $(SOLVER_SRC) $(SRC_DIR)/game/world.c $(SRC_DIR)/core/i18n.c $(SRC_DIR)/core/settings.c -o test_solver$(EXE) $(LDFLAGS)
	./test_solver$(EXE)
	rm -f test_solver$(EXE)
	python3 tests/check_glb_origin.py
	python3 -I tests/test_solve_cli.py

run: $(BIN)
	./$(BIN)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(BIN)

re: fclean all

-include $(DEP)

.PHONY: all run test solver clean fclean re
