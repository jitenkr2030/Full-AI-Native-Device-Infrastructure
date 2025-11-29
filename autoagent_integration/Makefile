# AutoAgent - ExoStack Integration Makefile
# 
# Builds the C client library and demo programs for AutoAgent integration
# with the ExoStack platform.
#
# Author: MiniMax Agent
# Date: 2025-11-29
# Version: 1.0.0

# Compiler and flags
CC = gcc
CXX = g++
CFLAGS = -Wall -Wextra -O2 -std=c11 -fPIC
CXXFLAGS = -Wall -Wextra -O2 -std=c++17 -fPIC
LDFLAGS = -shared -Wl,-soname,libexostack_client.so.1

# Library paths
LIB_DIR = ./lib
INCLUDE_DIR = .
SRC_DIR = .
OBJ_DIR = ./obj

# Output files
LIBRARY = $(LIB_DIR)/libexostack_client.so
LIBRARY_STATIC = $(LIB_DIR)/libexostack_client.a
DEMO = $(SRC_DIR)/demo
TEST = $(SRC_DIR)/test

# Dependencies (install with package manager)
LIBS = -lcurl -ljson-c -lpthread -lssl -lcrypto
INCLUDES = -I$(INCLUDE_DIR)

# Source files
CLIENT_SRC = $(SRC_DIR)/exostack_client.c
DEMO_SRC = $(SRC_DIR)/demo.c
TEST_SRC = $(SRC_DIR)/test.c

# Object files
CLIENT_OBJ = $(OBJ_DIR)/exostack_client.o
DEMO_OBJ = $(OBJ_DIR)/demo.o
TEST_OBJ = $(OBJ_DIR)/test.o

# Directories
$(shell mkdir -p $(LIB_DIR) $(OBJ_DIR))

# Default target
.PHONY: all
all: library demo

# Build shared library
$(LIBRARY): $(CLIENT_OBJ)
	@echo "Building shared library: $@"
	$(CC) $(LDFLAGS) -o $@ $< $(LIBS)
	@echo "Library built successfully"

# Build static library
$(LIBRARY_STATIC): $(CLIENT_OBJ)
	@echo "Building static library: $@"
	ar rcs $@ $<
	@echo "Static library built successfully"

# Compile client object file
$(OBJ_DIR)/exostack_client.o: $(CLIENT_SRC)
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Compile demo object file
$(OBJ_DIR)/demo.o: $(DEMO_SRC)
	@echo "Compiling: $<"
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Build demo executable
$(DEMO): $(DEMO_OBJ) $(LIBRARY)
	@echo "Building demo: $@"
	$(CC) -o $@ $< -L$(LIB_DIR) -lexostack_client -Wl,-rpath,$(LIB_DIR) $(LIBS)
	@echo "Demo built successfully"

# Clean build artifacts
.PHONY: clean
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(OBJ_DIR) $(LIB_DIR) $(DEMO) $(TEST)
	@echo "Clean completed"

# Install library and headers
.PHONY: install
install: library
	@echo "Installing library..."
	sudo cp $(LIBRARY) /usr/local/lib/
	sudo cp $(LIBRARY_STATIC) /usr/local/lib/
	sudo cp $(INCLUDE_DIR)/exostack_client.h /usr/local/include/
	sudo ldconfig
	@echo "Installation completed"

# Uninstall library
.PHONY: uninstall
uninstall:
	@echo "Uninstalling library..."
	sudo rm -f /usr/local/lib/libexostack_client.so*
	sudo rm -f /usr/local/include/exostack_client.h
	sudo ldconfig
	@echo "Uninstallation completed"

# Test the library
.PHONY: test
test: $(TEST)
	@echo "Running tests..."
	@echo "Note: Start the ExoStack server first with: python3 main.py"
	@$(TEST)

# Debug build
.PHONY: debug
debug: CFLAGS += -g -DDEBUG -fsanitize=address -fsanitize=undefined
debug: all

# Release build (optimized)
.PHONY: release
release: CFLAGS += -O3 -DNDEBUG -flto
release: all

# Show build information
.PHONY: info
info:
	@echo "AutoAgent + ExoStack Integration Build System"
	@echo "=========================================="
	@echo "Compiler: $(CC)"
	@echo "C Flags: $(CFLAGS)"
	@echo "Libraries: $(LIBS)"
	@echo "Include Directory: $(INCLUDE_DIR)"
	@echo "Library Directory: $(LIB_DIR)"
	@echo "Source Directory: $(SRC_DIR)"
	@echo "Object Directory: $(OBJ_DIR)"
	@echo ""
	@echo "Available targets:"
	@echo "  all         - Build library and demo (default)"
	@echo "  library     - Build shared and static libraries"
	@echo "  demo        - Build demo program"
	@echo "  clean       - Remove all build artifacts"
	@echo "  install     - Install library system-wide"
	@echo "  uninstall   - Remove library from system"
	@echo "  test        - Run test program"
	@echo "  debug       - Build with debug symbols"
	@echo "  release     - Build optimized release version"
	@echo "  info        - Show this information"

# Help target
.PHONY: help
help: info

# Check system dependencies
.PHONY: check-deps
check-deps:
	@echo "Checking system dependencies..."
	@echo -n "Checking for gcc: "
	@which $(CC) > /dev/null && echo "OK" || echo "MISSING"
	@echo -n "Checking for curl: "
	@curl-config --version > /dev/null 2>&1 && echo "OK" || echo "MISSING (install libcurl4-openssl-dev)"
	@echo -n "Checking for json-c: "
	@pkg-config --exists json-c && echo "OK" || echo "MISSING (install libjson-c-dev)"
	@echo ""
	@echo "To install missing dependencies on Ubuntu/Debian:"
	@echo "  sudo apt-get update"
	@echo "  sudo apt-get install build-essential libcurl4-openssl-dev libjson-c-dev"

# Development setup
.PHONY: setup
setup: check-deps
	@echo "Setting up development environment..."
	@mkdir -p $(OBJ_DIR) $(LIB_DIR)
	@echo "Development environment ready"

# Build with specific configuration
.PHONY: config-debug
config-debug:
	$(MAKE) clean
	$(MAKE) debug

.PHONY: config-release
config-release:
	$(MAKE) clean
	$(MAKE) release

# Documentation target (if doxygen is available)
.PHONY: docs
docs:
	@echo "Generating documentation..."
	@if command -v doxygen > /dev/null; then \
		doxygen Doxyfile; \
		echo "Documentation generated in docs/"; \
	else \
		echo "Doxygen not found. Install doxygen to generate documentation."; \
	fi

# Package target (creates distribution package)
.PHONY: package
package: release
	@echo "Creating distribution package..."
	@mkdir -p package/include package/lib
	@cp $(LIBRARY) package/lib/
	@cp $(LIBRARY_STATIC) package/lib/
	@cp $(INCLUDE_DIR)/exostack_client.h package/include/
	@cp README.md package/
	@cp LICENSE package/
	@cd package && tar -czf ../exostack-client-1.0.0.tar.gz *
	@echo "Package created: exostack-client-1.0.0.tar.gz"

# Validation targets
.PHONY: validate
validate: all
	@echo "Validating build..."
	@if [ -f $(LIBRARY) ]; then echo "✓ Shared library built"; else echo "✗ Shared library missing"; fi
	@if [ -f $(LIBRARY_STATIC) ]; then echo "✓ Static library built"; else echo "✗ Static library missing"; fi
	@if [ -f $(DEMO) ]; then echo "✓ Demo executable built"; else echo "✗ Demo executable missing"; fi
	@echo "Validation complete"

# Run demo (requires server to be running)
.PHONY: run-demo
run-demo: demo
	@echo "Running demo..."
	@echo "Make sure the ExoStack server is running on $(shell grep -o 'http://[^"]*' $(DEMO) | head -1 || echo 'http://localhost:8000')"
	@$(DEMO)

# Continuous integration targets
.PHONY: ci-build
ci-build: CFLAGS += -Wall -Wextra -Werror -pedantic
ci-build: all

.PHONY: ci-test
ci-test: ci-build test

# Default target for convenience
.DEFAULT_GOAL := all

# Phony targets
.PHONY: all library demo clean install uninstall test debug release info help check-deps setup config-debug config-release docs package validate run-demo ci-build ci-test
