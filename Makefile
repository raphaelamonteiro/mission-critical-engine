# ==============================================================================
# Mission Critical Engine
# C11 Resilient Space Station Telemetry Simulator
# ==============================================================================

# Compiler configuration
CC       := gcc

# Project directories
SRC_DIR  := src
BUILD_DIR := build

# Compiler flags
CPPFLAGS := -Iinclude
CFLAGS   := -std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -g -O2

# Source and object files
SRC      := $(wildcard $(SRC_DIR)/*.c)
OBJ      := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRC))
DEPS     := $(OBJ:.o=.d)

# Executable
TARGET   := $(BUILD_DIR)/engine

# Build rules
.PHONY: all run clean help

.DELETE_ON_ERROR:

all: $(TARGET)

# Link object files
$(TARGET): $(OBJ)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Compile source files and generate header dependencies
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# Create build directory
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Run simulation
run: $(TARGET)
	./$(TARGET) $(ARGS)

# Remove generated files
clean:
	rm -rf $(BUILD_DIR)

# Display available commands
help:
	@echo "Mission Critical Engine - Build System"
	@echo ""
	@echo "Available commands:"
	@echo "  make                  Build the project"
	@echo "  make run              Build and run the simulation"
	@echo "  make run ARGS='...'   Run with custom arguments"
	@echo "  make clean            Remove build artifacts"
	@echo "  make help             Display this help"

# Include automatically generated dependencies
-include $(DEPS)
