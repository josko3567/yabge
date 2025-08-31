# Compiler and flags
CC = clang

BASE_CFLAGS    = -Wall -Wextra -Ilib/sds --std=c2x -Wno-unused-parameter -Wno-unused-const-variable
CFLAGS_DEBUG   = -g
CFLAGS_RELEASE = -O2 -D YA_DEBUG=0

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
SDS_BUILD_DIR = $(BUILD_DIR)/sds

# Source files
SRCS      = $(wildcard $(SRC_DIR)/*.c)
TEST_SRCS = $(wildcard $(TEST_DIR)/*.c)

# Object files
OBJS      = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST_BINS = $(patsubst $(TEST_DIR)/%.c,$(BIN_DIR)/%,$(TEST_SRCS))

# SDS library files
SDS_LIB = $(SDS_BUILD_DIR)/libsds.a

# Extract SDS object files from the library
SDS_OBJS = $(SDS_BUILD_DIR)/sds.c.o

# Library name
LIB_NAME = libyabge.a

.PHONY: all clean test debug release sds_lib

# Default build (release)
all: release

release: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_RELEASE)
release: $(LIB_NAME)

debug: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_DEBUG)
debug: $(LIB_NAME)

test: CFLAGS = $(BASE_CFLAGS) $(CFLAGS_DEBUG)
test: $(TEST_BINS)

# Create build directories if they don't exist
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(SDS_BUILD_DIR):
	mkdir -p $(SDS_BUILD_DIR)

# Build SDS library with CMake
$(SDS_LIB): | $(SDS_BUILD_DIR)
	cd $(SDS_BUILD_DIR) && cmake $(abspath $(SDS_DIR)) -DCMAKE_C_COMPILER=$(CC) && make

# Extract object files from SDS library
$(SDS_OBJS): $(SDS_LIB)
	cd $(SDS_BUILD_DIR) && ar x libsds.a

# Alias for SDS library target
sds_lib: $(SDS_LIB)

# Compile main source files (with SDL3 flags and SDS include)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR) $(SDS_LIB)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) -I$(SDS_DIR) -c $< -o $@

# Create static library (includes both your objects and SDS objects)
$(LIB_NAME): $(OBJS) $(SDS_OBJS)
	ar rcs $@ $^

# Compile test executables (link against libyabge.a and SDL3)
$(BIN_DIR)/%: $(TEST_DIR)/%.c $(LIB_NAME) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(SDL_CFLAGS) $< $(LDFLAGS) $(SDL_LIBS) $(LDLIBS) -o $@

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR) $(LIB_NAME)

clean_all: clean
	rm -rf $(SDS_BUILD_DIR)
