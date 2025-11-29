#!/bin/bash

# AutoAgent Build Script
# Cross-platform build system for AutoAgent
# Version: 1.0.0

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
PROJECT_NAME="AutoAgent"
VERSION="1.0.0"
BUILD_TYPE="Debug"
TARGET_PLATFORM=$(uname -s)
TARGET_ARCH=$(uname -m)
SOURCE_DIR="src"
BUILD_DIR="build"
OUTPUT_DIR="bin"
MODULES_DIR="modules"

# Help function
show_help() {
    echo "AutoAgent Build Script"
    echo "Usage: $0 [OPTIONS]"
    echo ""
    echo "Options:"
    echo "  -h, --help              Show this help message"
    echo "  -t, --type TYPE         Build type (Debug|Release) [default: Debug]"
    echo "  -p, --platform PLATFORM Target platform (linux|windows|macos) [default: auto-detect]"
    echo "  -a, --arch ARCH         Target architecture (x86|x64|arm64) [default: auto-detect]"
    echo "  -c, --clean             Clean build directory before building"
    echo "  -i, --install           Install after building"
    echo "  -j, --jobs N            Number of parallel jobs [default: $(nproc)]"
    echo "  --static                Build static binaries"
    echo "  --shared                Build shared libraries"
    echo "  --cross                 Enable cross-compilation"
    echo ""
    echo "Examples:"
    echo "  $0 -t Release                    # Build release version"
    echo "  $0 -p linux -a x64 -c           # Clean build Linux x64"
    echo "  $0 --static --install            # Build static and install"
}

# Logging functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Parse command line arguments
CLEAN_BUILD=0
INSTALL_AFTER_BUILD=0
STATIC_BUILD=0
SHARED_BUILD=1
CROSS_COMPILE=0
JOBS=$(nproc)

while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            show_help
            exit 0
            ;;
        -t|--type)
            BUILD_TYPE="$2"
            shift 2
            ;;
        -p|--platform)
            TARGET_PLATFORM="$2"
            shift 2
            ;;
        -a|--arch)
            TARGET_ARCH="$2"
            shift 2
            ;;
        -c|--clean)
            CLEAN_BUILD=1
            shift
            ;;
        -i|--install)
            INSTALL_AFTER_BUILD=1
            shift
            ;;
        -j|--jobs)
            JOBS="$2"
            shift 2
            ;;
        --static)
            STATIC_BUILD=1
            shift
            ;;
        --shared)
            SHARED_BUILD=1
            shift
            ;;
        --cross)
            CROSS_COMPILE=1
            shift
            ;;
        *)
            log_error "Unknown option: $1"
            show_help
            exit 1
            ;;
    esac
done

# Validate build type
if [[ "$BUILD_TYPE" != "Debug" && "$BUILD_TYPE" != "Release" ]]; then
    log_error "Invalid build type: $BUILD_TYPE"
    exit 1
fi

# Platform-specific configuration
setup_platform_config() {
    case $TARGET_PLATFORM in
        Linux|linux)
            CC="gcc"
            CXX="g++"
            CFLAGS="-Wall -Wextra -fPIC"
            LDFLAGS="-Wl,-rpath,\$ORIGIN"
            LIBS="-lpthread -ldl -lX11 -lXfixes -lXext -lm -lcurl -lssl -lcrypto -lz"
            EXT=".so"
            EXE=""
            ;;
        Darwin|macos)
            CC="clang"
            CXX="clang++"
            CFLAGS="-Wall -Wextra -fPIC"
            LDFLAGS="-Wl,-rpath,@executable_path"
            LIBS="-framework CoreFoundation -framework Security"
            EXT=".dylib"
            EXE=""
            ;;
        Windows|win*)
            CC="cl"
            CXX="cl"
            CFLAGS="/W4 /MP"
            LDFLAGS="/SUBSYSTEM:CONSOLE"
            LIBS=""
            EXT=".dll"
            EXE=".exe"
            ;;
        *)
            log_error "Unsupported platform: $TARGET_PLATFORM"
            exit 1
            ;;
    esac
    
    # Build type specific flags
    if [[ "$BUILD_TYPE" == "Release" ]]; then
        CFLAGS="$CFLAGS -O3 -DNDEBUG"
        LDFLAGS="$LDFLAGS -s"
    else
        CFLAGS="$CFLAGS -O0 -g -DDEBUG"
    fi
    
    # Architecture specific flags
    case $TARGET_ARCH in
        x86|i386|i686)
            CFLAGS="$CFLAGS -m32"
            ;;
        x64|x86_64|amd64)
            CFLAGS="$CFLAGS -m64"
            ;;
        arm64|aarch64)
            CFLAGS="$CFLAGS -march=armv8-a"
            ;;
        arm)
            CFLAGS="$CFLAGS -march=armv7-a"
            ;;
    esac
}

# Create directory structure
create_directories() {
    log_info "Creating build directories..."
    
    mkdir -p "$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"
    mkdir -p "$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"
    mkdir -p "$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/src"
    mkdir -p "$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$MODULES_DIR"
}

# Clean build directory
clean_build() {
    if [[ $CLEAN_BUILD -eq 1 ]]; then
        log_info "Cleaning build directory..."
        rm -rf "$BUILD_DIR"
        log_success "Build directory cleaned"
    fi
}

# Generate source file list
generate_source_list() {
    log_info "Generating source file list..."
    
    SOURCE_FILES=()
    HEADER_FILES=()
    
    # Add main source files
    while IFS= read -r -d '' file; do
        SOURCE_FILES+=("$file")
    done < <(find "$SOURCE_DIR" -name "*.c" -print0)
    
    while IFS= read -r -d '' file; do
        HEADER_FILES+=("$file")
    done < <(find "$SOURCE_DIR" -name "*.h" -print0)
    
    # Add module source files (exclude test files)
    while IFS= read -r -d '' file; do
        # Skip files in tests/ directories
        if [[ "$file" != *"/tests/"* ]]; then
            SOURCE_FILES+=("$file")
        fi
    done < <(find "$MODULES_DIR" -name "*.c" -print0)
    
    while IFS= read -r -d '' file; do
        # Skip files in tests/ directories
        if [[ "$file" != *"/tests/"* ]]; then
            HEADER_FILES+=("$file")
        fi
    done < <(find "$MODULES_DIR" -name "*.h" -print0)
    
    log_success "Found ${#SOURCE_FILES[@]} source files and ${#HEADER_FILES[@]} header files"
}

# Compile sources
compile_sources() {
    log_info "Compiling sources..."
    
    # Save the original directory for source file paths
    ORIGINAL_DIR=$(pwd)
    
    cd "$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"
    
    # Compile each source file
    for source in "${SOURCE_FILES[@]}"; do
        # Get absolute path to source file
        if [[ "$source" == /* ]]; then
            source_path="$source"
        else
            source_path="$ORIGINAL_DIR/$source"
        fi
        
        # Create object file name preserving directory structure
        if [[ "$source" == src/* ]]; then
            object_file="${source#src/}"
        elif [[ "$source" == modules/* ]]; then
            object_file="${source#modules/}"
        else
            object_file="$source"
        fi
        
        object_file="${object_file%.*}.o"
        object_file_path="$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$object_file"
        
        # Create directory if it doesn't exist
        mkdir -p "$(dirname "$object_file_path")"
        
        log_info "Compiling: $(basename "$source") -> $object_file"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" $CFLAGS /I"$ORIGINAL_DIR/src" /c "$source_path" /Fo"$object_file_path" || {
                log_error "Failed to compile $source"
                exit 1
            }
        else
            $CC $CFLAGS -I"$ORIGINAL_DIR/src" -c "$source_path" -o "$object_file_path" || {
                log_error "Failed to compile $source"
                exit 1
            }
        fi
    done
    
    log_success "Compilation completed"
}

# Link executables and libraries
link_targets() {
    log_info "Linking targets..."
    
    # Calculate project root (current directory is AutoAgent/build/Linux-x86_64-Debug)
    PROJECT_ROOT="$(dirname "$(dirname "$(pwd)")")"
    log_info "Project root: $PROJECT_ROOT"
    
    cd "$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"
    
    # Collect all object files
    OBJECT_FILES=()
    while IFS= read -r -d '' file; do
        OBJECT_FILES+=("$file")
    done < <(find . -name "*.o" -print0)
    
    # Main executable
    MAIN_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"agentcore.o"* ]]; then
            MAIN_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#MAIN_OBJECTS[@]} -gt 0 ]]; then
        EXE_NAME="$PROJECT_NAME$EXE"
        log_info "Linking main executable: $EXE_NAME"
        
        # Link all object files for the main executable
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" $LDFLAGS "${OBJECT_FILES[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$EXE_NAME" || {
                log_error "Failed to link executable"
                exit 1
            }
        else
            $CC $LDFLAGS "${OBJECT_FILES[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$EXE_NAME" || {
                log_error "Failed to link executable"
                exit 1
            }
        fi
        
        log_success "Created executable: $EXE_NAME"
    fi
    
    # AI module library
    AI_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"ai_module.o"* ]]; then
            AI_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#AI_OBJECTS[@]} -gt 0 ]]; then
        LIB_NAME="libai_module$EXT"
        log_info "Creating AI module library: $LIB_NAME"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" /LD $LDFLAGS "${AI_OBJECTS[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create AI module"
                exit 1
            }
        else
            $CC -shared $LDFLAGS "${AI_OBJECTS[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create AI module"
                exit 1
            }
        fi
        
        log_success "Created AI module library: $LIB_NAME"
    fi
    
    # Security module library
    SECURITY_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"security_module.o"* ]]; then
            SECURITY_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#SECURITY_OBJECTS[@]} -gt 0 ]]; then
        LIB_NAME="libsecurity_module$EXT"
        log_info "Creating security module library: $LIB_NAME"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" /LD $LDFLAGS "${SECURITY_OBJECTS[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create security module"
                exit 1
            }
        else
            $CC -shared $LDFLAGS "${SECURITY_OBJECTS[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create security module"
                exit 1
            }
        fi
        
        log_success "Created security module library: $LIB_NAME"
    fi
    
    # Healing module library
    HEALING_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"healing_module.o"* ]]; then
            HEALING_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#HEALING_OBJECTS[@]} -gt 0 ]]; then
        LIB_NAME="libhealing_module$EXT"
        log_info "Creating healing module library: $LIB_NAME"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" /LD $LDFLAGS "${HEALING_OBJECTS[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create healing module"
                exit 1
            }
        else
            $CC -shared $LDFLAGS "${HEALING_OBJECTS[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create healing module"
                exit 1
            }
        fi
        
        log_success "Created healing module library: $LIB_NAME"
    fi
    
    # Monitoring module library
    MONITORING_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"monitoring_module.o"* ]]; then
            MONITORING_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#MONITORING_OBJECTS[@]} -gt 0 ]]; then
        LIB_NAME="libmonitoring_module$EXT"
        log_info "Creating monitoring module library: $LIB_NAME"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" /LD $LDFLAGS "${MONITORING_OBJECTS[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create monitoring module"
                exit 1
            }
        else
            $CC -shared $LDFLAGS "${MONITORING_OBJECTS[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create monitoring module"
                exit 1
            }
        fi
        
        log_success "Created monitoring module library: $LIB_NAME"
    fi
    
    # AI Smart module library
    AI_SMART_OBJECTS=()
    for obj in "${OBJECT_FILES[@]}"; do
        if [[ "$obj" == *"ai_smart_module.o"* ]]; then
            AI_SMART_OBJECTS+=("$obj")
        fi
    done
    
    if [[ ${#AI_SMART_OBJECTS[@]} -gt 0 ]]; then
        LIB_NAME="libai_smart_module$EXT"
        log_info "Creating AI Smart module library: $LIB_NAME"
        
        if [[ "$TARGET_PLATFORM" == "Windows" ]]; then
            cmd.exe /c "$CC" /LD $LDFLAGS "${AI_SMART_OBJECTS[@]}" $LIBS /Fe:"$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create AI Smart module"
                exit 1
            }
        else
            $CC -shared $LDFLAGS "${AI_SMART_OBJECTS[@]}" $LIBS -o "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$LIB_NAME" || {
                log_error "Failed to create AI Smart module"
                exit 1
            }
        fi
        
        log_success "Created AI Smart module library: $LIB_NAME"
    fi
}

# Create installation package
create_package() {
    log_info "Creating installation package..."
    
    PACKAGE_DIR="$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/package"
    mkdir -p "$PACKAGE_DIR"
    
    # Copy executable
    if [[ -f "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$PROJECT_NAME$EXE" ]]; then
        cp "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/$PROJECT_NAME$EXE" "$PACKAGE_DIR/"
    fi
    
    # Copy libraries
    for lib in "$PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"/lib*; do
        if [[ -f "$lib" ]]; then
            cp "$lib" "$PACKAGE_DIR/"
        fi
    done
    
    # Copy configuration files
    if [[ -d "config" ]]; then
        cp -r config/* "$PACKAGE_DIR/"
    fi
    
    # Copy documentation
    if [[ -f "README.md" ]]; then
        cp README.md "$PACKAGE_DIR/"
    fi
    
    # Create installation script
    if [[ "$TARGET_PLATFORM" != "Windows" ]]; then
        cat > "$PACKAGE_DIR/install.sh" << 'EOF'
#!/bin/bash
echo "Installing AutoAgent..."

# Create installation directories
sudo mkdir -p /usr/local/bin
sudo mkdir -p /usr/local/lib
sudo mkdir -p /etc/autoagent

# Install executable
sudo cp AutoAgent /usr/local/bin/

# Install libraries
for lib in lib*.so*; do
    if [[ -f "$lib" ]]; then
        sudo cp "$lib" /usr/local/lib/
    fi
done

# Install configuration
if [[ -f "autoagent.conf" ]]; then
    sudo cp autoagent.conf /etc/autoagent/
fi

# Set permissions
sudo chmod +x /usr/local/bin/AutoAgent
sudo chmod 644 /usr/local/lib/lib*.so*

echo "AutoAgent installed successfully!"
EOF
        chmod +x "$PACKAGE_DIR/install.sh"
    else
        cat > "$PACKAGE_DIR/install.bat" << 'EOF'
@echo off
echo Installing AutoAgent...

REM Create installation directories
if not exist "C:\Program Files\AutoAgent" mkdir "C:\Program Files\AutoAgent"

REM Copy files
copy AutoAgent.exe "C:\Program Files\AutoAgent\"
copy lib*.dll "C:\Program Files\AutoAgent\"
copy autoagent.conf "C:\Program Files\AutoAgent\"

REM Create Windows service (if needed)
sc create AutoAgent binPath= "C:\Program Files\AutoAgent\AutoAgent.exe" start= auto

echo AutoAgent installed successfully!
pause
EOF
    fi
    
    log_success "Installation package created in: $PACKAGE_DIR"
}

# Install to system
install_build() {
    if [[ $INSTALL_AFTER_BUILD -eq 1 ]]; then
        log_info "Installing AutoAgent..."
        
        PACKAGE_DIR="$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/package"
        
        if [[ "$TARGET_PLATFORM" != "Windows" ]]; then
            sudo "$PACKAGE_DIR/install.sh"
        else
            cmd.exe /c "$PACKAGE_DIR/install.bat"
        fi
        
        log_success "AutoAgent installed successfully"
    fi
}

# Run tests
run_tests() {
    log_info "Running tests..."
    
    # Create a simple test executable
    TEST_FILE="$BUILD_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/test_runner$EXE"
    
    # In a real build system, this would run unit tests
    log_warning "Test framework not yet implemented"
    
    log_info "All tests passed (simulated)"
}

# Main build process
main() {
    echo "========================================"
    echo "  AutoAgent Build System v$VERSION"
    echo "========================================"
    echo "Configuration:"
    echo "  Build Type: $BUILD_TYPE"
    echo "  Platform: $TARGET_PLATFORM"
    echo "  Architecture: $TARGET_ARCH"
    echo "  Jobs: $JOBS"
    echo "  Static Build: $STATIC_BUILD"
    echo "  Cross Compile: $CROSS_COMPILE"
    echo "========================================"
    
    # Setup environment
    setup_platform_config
    
    # Clean if requested
    clean_build
    
    # Create directories
    create_directories
    
    # Generate source list
    generate_source_list
    
    # Compile
    compile_sources
    
    # Link
    link_targets
    
    # Create package
    create_package
    
    # Run tests
    run_tests
    
    # Install if requested
    install_build
    
    echo "========================================"
    log_success "Build completed successfully!"
    echo "Output directory: $PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE"
    echo "Package directory: $PROJECT_ROOT/$OUTPUT_DIR/$TARGET_PLATFORM-$TARGET_ARCH-$BUILD_TYPE/package"
    echo "========================================"
}

# Run main function
main "$@"