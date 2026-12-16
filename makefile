# Compiler and flags
CC = clang

BASE_CFLAGS    = -Wall -Wextra -Ilib/sds --std=c2x -Wno-unused-parameter -Wno-unused-const-variable
CFLAGS_DEBUG   = -g
CFLAGS_RELEASE = -O3 -D YA_DEBUG=0

LDFLAGS = -L.
LDLIBS  = -lyabge

# SDL3 flags (using pkg-config)
SDL_CFLAGS = $(shell pkg-config --cflags sdl3) $(shell pkg-config --cflags sdl3-image) $(shell pkg-config --cflags sdl3-ttf)
SDL_LIBS   = $(shell pkg-config --libs sdl3)   $(shell pkg-config --libs sdl3-image)   $(shell pkg-config --libs sdl3-ttf)

# Directories
SRC_DIR   = src
SDS_DIR   = lib/sds
TEST_DIR  = test
BUILD_DIR = build
BIN_DIR   = bin

# Source files
SRCS      = $(wildcard $(SRC_DIR)/*.c)
SDS_SRCS  = $(SDS_DIR)/sds.c
TEST_SRCS = $(wildcard $(TEST_DIR)/*.c)

# Object files
OBJS      = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
SDS_OBJS  = $(BUILD_DIR)/sds.o
TEST_BINS = $(patsubst $(TEST_DIR)/%.c,$(BIN_DIR)/%,$(TEST_SRCS))

# Library name
LIB_NAME = libyabge.a

.PHONY: all clean test debug release

# Default build (release)
all: release

release: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_RELEASE)
release: $(LIB_NAME)

debug: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_DEBUG)
debug: $(LIB_NAME)

test: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_DEBUG)
test: $(TEST_BINS)

test_release: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_RELEASE)
test_release: $(TEST_BINS)


# Create build and bin directories if they don't exist
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Compile main source files (with SDL3 flags)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -c $< -o $@

# Compile SDS source file (no SDL needed here)
$(BUILD_DIR)/sds.o: $(SDS_DIR)/sds.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Create static library (includes SDL-dependent objects)
$(LIB_NAME): $(OBJS) $(SDS_OBJS)
	ar rcs $@ $^

# Compile test executables (link against libyabge.a and SDL3)
$(BIN_DIR)/%: $(TEST_DIR)/%.c $(LIB_NAME) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $< $(LDFLAGS) $(SDL_LIBS) $(LDLIBS) -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(LIB_NAME)
