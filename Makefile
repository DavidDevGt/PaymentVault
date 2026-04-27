# Makefile for PAYMENTS-CORE
# Personal Payment Tracking System

CC       = gcc
CFLAGS   = -Wall -Wextra -pedantic -std=c11 -O2
CFLAGS  += -I./include
CFLAGS  += $(shell pkg-config --cflags sqlite3 2>/dev/null || echo "-I/usr/include")
CFLAGS  += $(shell pkg-config --cflags lua5.4 2>/dev/null || echo "-I/usr/include/lua5.4")

LDFLAGS  = $(shell pkg-config --libs sqlite3 2>/dev/null || echo "-lsqlite3")
LDFLAGS += $(shell pkg-config --libs lua5.4 2>/dev/null || echo "-llua5.4")
LDFLAGS += -lm

SRC_DIR  = src/core
INCLUDE  = include
BUILD    = build

# Source files
SOURCES  = $(wildcard $(SRC_DIR)/*.c)
OBJECTS  = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD)/%.o)

# Test sources
TEST_SOURCES = $(wildcard tests/test_*.c)
TEST_OBJECTS = $(filter-out $(BUILD)/main.o, $(OBJECTS))

# Targets
TARGET   = payments-core
TEST_BIN = test-runner

# Default target
all: $(TARGET)

# Build main binary
$(TARGET): $(OBJECTS)
	@echo "Linking $(TARGET)..."
	@$(CC) -o $@ $^ $(LDFLAGS)
	@echo "✓ $(TARGET) built successfully"

# Compile object files
$(BUILD)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD)
	@echo "Compiling $<..."
	@$(CC) $(CFLAGS) -c $< -o $@

# Run tests
test: $(TEST_BIN)
	@echo "Running tests..."
	@./$(TEST_BIN)

# Build test runner
$(TEST_BIN): $(TEST_SOURCES) $(TEST_OBJECTS)
	@echo "Building test runner..."
	@$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "✓ Test runner built"

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	@rm -rf $(BUILD) $(TARGET) $(TEST_BIN)
	@echo "✓ Clean complete"

# Install to system (requires sudo)
install: $(TARGET)
	@echo "Installing $(TARGET) to /usr/local/bin..."
	@sudo install -D $(TARGET) /usr/local/bin/$(TARGET)
	@echo "Installing configuration files..."
	@sudo mkdir -p /etc/payments-core
	@sudo install -D src/config/*.lua /etc/payments-core/ 2>/dev/null || true
	@echo "✓ Installation complete"

# Uninstall from system
uninstall:
	@echo "Removing $(TARGET)..."
	@sudo rm -f /usr/local/bin/$(TARGET)
	@echo "✓ Uninstallation complete"

# Show help
help:
	@echo "PAYMENTS-CORE Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make            - Build the main binary"
	@echo "  make test       - Build and run tests"
	@echo "  make clean      - Remove build artifacts"
	@echo "  make install    - Install to /usr/local/bin"
	@echo "  make uninstall  - Remove from /usr/local/bin"
	@echo "  make help       - Show this help message"
	@echo ""
	@echo "Flags:"
	@echo "  CC=$(CC)"
	@echo "  CFLAGS=$(CFLAGS)"
	@echo "  LDFLAGS=$(LDFLAGS)"

# Phony targets
.PHONY: all test clean install uninstall help

# Suppress "Nothing to be done" message
.SILENT: help
