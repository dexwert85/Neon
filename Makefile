CC       := clang
BUILD    ?= debug

ifeq ($(BUILD),debug)
CONFIG_FLAGS := -O0 -g -D_DEBUG
else ifeq ($(BUILD),release)
# Don't add -DNDEBUG here: it clashes with the NDEBUG() log macro.
CONFIG_FLAGS := -O3 -DNEON_RELEASE
else
$(error BUILD must be debug or release, got '$(BUILD)')
endif

TARGET   := bin/$(BUILD)/voxel
OBJ_DIR  := bin/$(BUILD)/obj

SRC_DIRS := Engine/src App/src
SRCS     := $(shell find $(SRC_DIRS) \( -name '*.c' -o -name '*.m' \))
OBJS     := $(SRCS:%=$(OBJ_DIR)/%.o)
DEPS     := $(OBJS:.o=.d)

CFLAGS   := -std=c23 -Wall -Wextra $(CONFIG_FLAGS) -IEngine/src -IApp/src -MMD -MP
LDFLAGS  := -framework Cocoa -framework QuartzCore -framework Foundation -framework Metal

RED      := \033[31m
CYAN     := \033[36m
BLUE     := \033[34m
RESET    := \033[0m

.PHONY: build debug release run run-release clean

build: $(TARGET)

debug:
	@$(MAKE) build BUILD=debug

release:
	@$(MAKE) build BUILD=release

run: build
	@printf "$(BLUE)Running $(TARGET)$(RESET)\n"
	@./$(TARGET)

run-release:
	@$(MAKE) run BUILD=release

clean:
	@printf "$(RED)Cleaning$(RESET)\n"
	@rm -rf bin

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	@printf "$(CYAN)Linking $@$(RESET)\n"
	@$(CC) $(OBJS) $(LDFLAGS) -o $@

$(OBJ_DIR)/%.c.o: %.c
	@mkdir -p $(dir $@)
	@printf "$(CYAN)Compiling $<$(RESET)\n"
	@$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.m.o: %.m
	@mkdir -p $(dir $@)
	@printf "$(CYAN)Compiling $<$(RESET)\n"
	@$(CC) $(CFLAGS) -fno-objc-arc -c $< -o $@

-include $(DEPS)