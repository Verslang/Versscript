#!/bin/bash
# ──────────────────────────────────────────────────────────────
#  Versscript Language Installer for Linux
#  https://github.com/Verslang/Versscript
# ──────────────────────────────────────────────────────────────
set -e

# ─── Colors ───
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
MAGENTA='\033[0;35m'
BOLD='\033[1m'
DIM='\033[2m'
NC='\033[0m'

# ─── Configuration ───
VERSION="1.0.0"
INSTALL_DIR="/usr/local"
BIN_DIR="$INSTALL_DIR/bin"
LIB_DIR="$INSTALL_DIR/lib/versscript"
SHARE_DIR="$INSTALL_DIR/share/versscript"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
INSTALL_FROM_RELEASE=false
INSTALL_VSCODE_EXT=false
BUILD_FROM_SOURCE=false
GITHUB_REPO="Verslang/Versscript"

# ─── Detect mode ───
if [ -f "$SCRIPT_DIR/build/verss" ] || [ -f "$SCRIPT_DIR/../build/verss" ]; then
    # Running from cloned repo
    if [ -f "$SCRIPT_DIR/../build/verss" ]; then
        PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
    else
        PROJECT_DIR="$SCRIPT_DIR"
    fi
elif [ -f "$SCRIPT_DIR/bin/verss" ]; then
    # Running from release package
    PROJECT_DIR="$SCRIPT_DIR"
    INSTALL_FROM_RELEASE=true
else
    # No binary found — will build from source or download
    PROJECT_DIR="$SCRIPT_DIR"
    if [ -f "$PROJECT_DIR/CMakeLists.txt" ]; then
        BUILD_FROM_SOURCE=true
    fi
fi

# ──────────────────────────────────────────────────────────────
#  ASCII Banner
# ──────────────────────────────────────────────────────────────
show_banner() {
    echo ""
    echo -e "${CYAN}"
    echo '    ██╗   ██╗███████╗██████╗ ███████╗███████╗ ██████╗██████╗ ██╗██████╗ ████████╗'
    echo '    ██║   ██║██╔════╝██╔══██╗██╔════╝██╔════╝██╔════╝██╔══██╗██║██╔══██╗╚══██╔══╝'
    echo '    ██║   ██║█████╗  ██████╔╝███████╗███████╗██║     ██████╔╝██║██████╔╝   ██║   '
    echo '    ╚██╗ ██╔╝██╔══╝  ██╔══██╗╚════██║╚════██║██║     ██╔══██╗██║██╔═══╝    ██║   '
    echo '     ╚████╔╝ ███████╗██║  ██║███████║███████║╚██████╗██║  ██║██║██║        ██║   '
    echo '      ╚═══╝  ╚══════╝╚═╝  ╚═╝╚══════╝╚══════╝ ╚═════╝╚═╝  ╚═╝╚═╝╚═╝        ╚═╝   '
    echo -e "${NC}"
    echo -e "${DIM}    ─────────────────────────────────────────────────────────────────${NC}"
    echo -e "    ${BOLD}Linux Installer${NC}  ${DIM}v${VERSION}${NC}  ${DIM}│${NC}  ${BLUE}github.com/${GITHUB_REPO}${NC}"
    echo -e "${DIM}    ─────────────────────────────────────────────────────────────────${NC}"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Utility Functions
# ──────────────────────────────────────────────────────────────
info()    { echo -e "    ${BLUE}[*]${NC} $1"; }
success() { echo -e "    ${GREEN}[✓]${NC} $1"; }
warn()    { echo -e "    ${YELLOW}[!]${NC} $1"; }
error()   { echo -e "    ${RED}[✗]${NC} $1"; }
step()    { echo -e "    ${CYAN}[$1/$2]${NC} ${BOLD}$3${NC}"; }

check_root() {
    if [ "$(id -u)" -ne 0 ]; then
        warn "Root privileges required. Re-running with sudo..."
        exec sudo "$0" "$@"
        exit 1
    fi
}

check_existing() {
    if command -v verss &> /dev/null; then
        local existing_path
        existing_path=$(command -v verss)
        local existing_ver
        existing_ver=$(verss version 2>/dev/null || echo "unknown")
        echo ""
        echo -e "    ${YELLOW}┌─────────────────────────────────────────────┐${NC}"
        echo -e "    ${YELLOW}│${NC}  ${BOLD}Existing Installation Detected${NC}              ${YELLOW}│${NC}"
        echo -e "    ${YELLOW}│${NC}                                             ${YELLOW}│${NC}"
        echo -e "    ${YELLOW}│${NC}  Path:    ${DIM}$existing_path${NC}"
        echo -e "    ${YELLOW}│${NC}  Version: ${DIM}$existing_ver${NC}"
        echo -e "    ${YELLOW}│${NC}                                             ${YELLOW}│${NC}"
        echo -e "    ${YELLOW}│${NC}  The installer will update the existing      ${YELLOW}│${NC}"
        echo -e "    ${YELLOW}│${NC}  installation.                               ${YELLOW}│${NC}"
        echo -e "    ${YELLOW}└─────────────────────────────────────────────┘${NC}"
        echo ""
    fi
}

detect_distro() {
    if [ -f /etc/os-release ]; then
        . /etc/os-release
        DISTRO_NAME="${NAME}"
        DISTRO_ID="${ID}"
    elif [ -f /etc/lsb-release ]; then
        . /etc/lsb-release
        DISTRO_NAME="${DISTRIB_DESCRIPTION}"
        DISTRO_ID="${DISTRIB_ID}"
    else
        DISTRO_NAME="Unknown Linux"
        DISTRO_ID="unknown"
    fi
}

detect_arch() {
    ARCH=$(uname -m)
    case "$ARCH" in
        x86_64)  ARCH_LABEL="x86_64 (64-bit)" ;;
        aarch64) ARCH_LABEL="ARM64 (aarch64)" ;;
        armv7l)  ARCH_LABEL="ARMv7 (32-bit)" ;;
        *)       ARCH_LABEL="$ARCH" ;;
    esac
}

install_build_deps() {
    info "Checking build dependencies..."

    local missing=()

    if ! command -v g++ &> /dev/null && ! command -v clang++ &> /dev/null; then
        missing+=("c++ compiler")
    fi
    if ! command -v cmake &> /dev/null; then
        missing+=("cmake")
    fi
    if ! command -v make &> /dev/null; then
        missing+=("make")
    fi

    if [ ${#missing[@]} -eq 0 ]; then
        success "All build dependencies found"
        return 0
    fi

    warn "Missing: ${missing[*]}"
    info "Installing build dependencies..."

    case "$DISTRO_ID" in
        ubuntu|debian|pop|linuxmint|elementary)
            apt-get update -qq
            apt-get install -y -qq build-essential cmake git >/dev/null 2>&1
            ;;
        fedora)
            dnf install -y -q gcc-c++ cmake make git >/dev/null 2>&1
            ;;
        centos|rhel|rocky|alma)
            yum install -y -q gcc-c++ cmake make git >/dev/null 2>&1
            ;;
        arch|manjaro|endeavouros)
            pacman -Sy --noconfirm --quiet base-devel cmake git >/dev/null 2>&1
            ;;
        opensuse*|suse*)
            zypper install -y -q gcc-c++ cmake make git >/dev/null 2>&1
            ;;
        *)
            error "Unknown distro: $DISTRO_ID"
            error "Please install a C++20 compiler, cmake, and make manually."
            exit 1
            ;;
    esac

    success "Build dependencies installed"
}

build_from_source() {
    info "Building Versscript from source..."
    echo ""

    cd "$PROJECT_DIR"
    mkdir -p build-release
    cd build-release

    cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_STANDARD=20 2>&1 | while read -r line; do
        echo -e "    ${DIM}  cmake │ $line${NC}"
    done

    local nproc_val
    nproc_val=$(nproc 2>/dev/null || echo 2)
    make -j"$nproc_val" 2>&1 | while read -r line; do
        echo -e "    ${DIM}  make  │ $line${NC}"
    done

    if [ ! -f "$PROJECT_DIR/build-release/verss" ]; then
        error "Build failed! verss binary not found."
        exit 1
    fi

    success "Build complete"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Installation Steps
# ──────────────────────────────────────────────────────────────
do_install() {
    local total_steps=6
    local current=0

    # Step 1: Create directories
    current=$((current + 1))
    step "$current" "$total_steps" "Creating directories"
    mkdir -p "$BIN_DIR"
    mkdir -p "$LIB_DIR"
    mkdir -p "$LIB_DIR/modules"
    mkdir -p "$SHARE_DIR/examples"
    mkdir -p "$SHARE_DIR/docs"
    success "Created $LIB_DIR"

    # Step 2: Copy binary
    current=$((current + 1))
    step "$current" "$total_steps" "Installing verss binary"

    local binary_src=""
    if [ "$INSTALL_FROM_RELEASE" = true ]; then
        binary_src="$PROJECT_DIR/bin/verss"
    elif [ -f "$PROJECT_DIR/build-release/verss" ]; then
        binary_src="$PROJECT_DIR/build-release/verss"
    elif [ -f "$PROJECT_DIR/build/verss" ]; then
        binary_src="$PROJECT_DIR/build/verss"
    fi

    if [ -z "$binary_src" ] || [ ! -f "$binary_src" ]; then
        error "verss binary not found!"
        exit 1
    fi

    cp "$binary_src" "$BIN_DIR/verss"
    chmod +x "$BIN_DIR/verss"
    success "Installed ${DIM}$BIN_DIR/verss${NC}"

    # Step 3: Copy native modules
    current=$((current + 1))
    step "$current" "$total_steps" "Installing native modules"

    local modules_copied=0
    for modules_dir in "$PROJECT_DIR/build/vsnativemodules" "$PROJECT_DIR/src/vsnativemodules"; do
        if [ -d "$modules_dir" ]; then
            cp -r "$modules_dir"/* "$LIB_DIR/modules/" 2>/dev/null || true
            modules_copied=1
        fi
    done

    if [ "$modules_copied" -eq 1 ]; then
        local mod_count
        mod_count=$(find "$LIB_DIR/modules" -name "*.vs" 2>/dev/null | wc -l)
        success "Installed $mod_count native module(s)"
    else
        warn "No native modules found (skipped)"
    fi

    # Step 4: Copy examples
    current=$((current + 1))
    step "$current" "$total_steps" "Installing examples"

    if [ -d "$PROJECT_DIR/examples" ]; then
        cp -r "$PROJECT_DIR/examples"/* "$SHARE_DIR/examples/" 2>/dev/null || true
        local ex_count
        ex_count=$(find "$SHARE_DIR/examples" -name "*.vs" 2>/dev/null | wc -l)
        success "Installed $ex_count example script(s)"
    else
        warn "No examples found (skipped)"
    fi

    # Step 5: Copy docs
    current=$((current + 1))
    step "$current" "$total_steps" "Installing documentation"

    if [ -d "$PROJECT_DIR/docs" ]; then
        cp -r "$PROJECT_DIR/docs"/* "$SHARE_DIR/docs/" 2>/dev/null || true
        success "Documentation installed"
    else
        warn "No docs found (skipped)"
    fi

    # Step 6: Setup shell integration
    current=$((current + 1))
    step "$current" "$total_steps" "Configuring shell"

    # Verify it's on PATH
    if echo "$PATH" | grep -q "$BIN_DIR"; then
        success "verss is already on PATH"
    else
        # Add to profile files
        local profiles=("/etc/profile.d/versscript.sh")
        for profile in "${profiles[@]}"; do
            echo "export PATH=\"$BIN_DIR:\$PATH\"" > "$profile" 2>/dev/null || true
            chmod +x "$profile" 2>/dev/null || true
        done
        success "Added $BIN_DIR to PATH via /etc/profile.d/"
    fi

    # Create man page placeholder
    if [ -d "/usr/local/share/man/man1" ]; then
        cat > "/usr/local/share/man/man1/verss.1" 2>/dev/null <<'MANPAGE' || true
.TH VERSS 1 "2026" "Versscript 1.0.0" "Versscript Language"
.SH NAME
verss \- The Versscript Language Runtime
.SH SYNOPSIS
.B verss
.I command
.RI [ options ]
.RI [ file ]
.SH DESCRIPTION
Versscript is a modern scripting language with 500+ built-in functions
and 60+ modules for rapid development.
.SH COMMANDS
.TP
.B run \fIfile.vs\fR
Run a Versscript file
.TP
.B compile \fIfile.vs\fR \fB-o\fR \fIoutput\fR
Compile to bytecode
.TP
.B repl
Start interactive REPL
.TP
.B init
Initialize a new project
.TP
.B check \fIfile.vs\fR
Analyze for errors
.TP
.B fmt \fIfile.vs\fR
Format source code
.SH AUTHOR
Lonidev \- github.com/Verslang/Versscript
MANPAGE
        success "Man page installed (man verss)"
    fi
}

install_vscode_extension() {
    if command -v code &> /dev/null; then
        info "VS Code detected. Install Versscript extension? [y/N] "
        read -r -n 1 response
        echo ""
        if [[ "$response" =~ ^[Yy]$ ]]; then
            local vsix=""
            # Find the latest .vsix in vscode-extension/
            if [ -d "$PROJECT_DIR/vscode-extension" ]; then
                vsix=$(find "$PROJECT_DIR/vscode-extension" -name "*.vsix" -type f | sort -V | tail -1)
            fi

            if [ -n "$vsix" ] && [ -f "$vsix" ]; then
                code --install-extension "$vsix" 2>/dev/null && \
                    success "VS Code extension installed" || \
                    warn "Failed to install VS Code extension"
            else
                warn "No .vsix file found in vscode-extension/"
            fi
        fi
    fi
}

# ──────────────────────────────────────────────────────────────
#  Verification
# ──────────────────────────────────────────────────────────────
verify_install() {
    echo ""
    info "Verifying installation..."

    if [ -f "$BIN_DIR/verss" ]; then
        local ver
        ver=$("$BIN_DIR/verss" version 2>/dev/null || echo "$VERSION")
        success "verss binary OK — $ver"
    else
        error "verss binary not found at $BIN_DIR/verss"
        return 1
    fi

    if [ -d "$LIB_DIR" ]; then
        success "Library directory OK"
    fi

    return 0
}

# ──────────────────────────────────────────────────────────────
#  Completion Screen
# ──────────────────────────────────────────────────────────────
show_complete() {
    echo ""
    echo -e "    ${GREEN}┌─────────────────────────────────────────────────────────────┐${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}  ${BOLD}${GREEN}✓  Installation Complete!${NC}                                  ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}  ${DIM}Binary:${NC}    $BIN_DIR/verss"
    echo -e "    ${GREEN}│${NC}  ${DIM}Modules:${NC}   $LIB_DIR/modules/"
    echo -e "    ${GREEN}│${NC}  ${DIM}Examples:${NC}  $SHARE_DIR/examples/"
    echo -e "    ${GREEN}│${NC}  ${DIM}Docs:${NC}      $SHARE_DIR/docs/"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}  ${BOLD}Getting Started:${NC}                                          ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}\$ verss run hello.vs${NC}         Run a script               ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}\$ verss repl${NC}                 Interactive mode            ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}\$ verss init${NC}                 New project                 ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}\$ verss compile app.vs${NC}       Compile to bytecode         ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}\$ verss --help${NC}               Show all commands           ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}  ${DIM}Restart your terminal or run:${NC}                              ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    ${CYAN}source /etc/profile.d/versscript.sh${NC}                      ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}└─────────────────────────────────────────────────────────────┘${NC}"
    echo ""
    echo -e "    ${DIM}Built with C++20 • 500+ built-in functions • 60+ modules${NC}"
    echo -e "    ${DIM}https://github.com/${GITHUB_REPO}${NC}"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Uninstall
# ──────────────────────────────────────────────────────────────
do_uninstall() {
    show_banner
    check_root

    echo -e "    ${RED}┌─────────────────────────────────────────────┐${NC}"
    echo -e "    ${RED}│${NC}  ${BOLD}Uninstall Versscript${NC}                       ${RED}│${NC}"
    echo -e "    ${RED}│${NC}                                             ${RED}│${NC}"
    echo -e "    ${RED}│${NC}  This will remove:                          ${RED}│${NC}"
    echo -e "    ${RED}│${NC}    • $BIN_DIR/verss"
    echo -e "    ${RED}│${NC}    • $LIB_DIR/"
    echo -e "    ${RED}│${NC}    • $SHARE_DIR/"
    echo -e "    ${RED}│${NC}                                             ${RED}│${NC}"
    echo -e "    ${RED}└─────────────────────────────────────────────┘${NC}"
    echo ""
    echo -ne "    ${YELLOW}Continue? [y/N]:${NC} "
    read -r -n 1 response
    echo ""

    if [[ ! "$response" =~ ^[Yy]$ ]]; then
        info "Uninstall cancelled."
        exit 0
    fi

    echo ""
    info "Removing verss binary..."
    rm -f "$BIN_DIR/verss"
    success "Removed $BIN_DIR/verss"

    info "Removing library directory..."
    rm -rf "$LIB_DIR"
    success "Removed $LIB_DIR"

    info "Removing shared data..."
    rm -rf "$SHARE_DIR"
    success "Removed $SHARE_DIR"

    info "Removing PATH entry..."
    rm -f /etc/profile.d/versscript.sh 2>/dev/null || true
    success "Removed PATH entry"

    info "Removing man page..."
    rm -f /usr/local/share/man/man1/verss.1 2>/dev/null || true
    success "Removed man page"

    echo ""
    echo -e "    ${GREEN}✓  Versscript has been uninstalled.${NC}"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Help
# ──────────────────────────────────────────────────────────────
show_help() {
    show_banner
    echo -e "    ${BOLD}Usage:${NC}  ./install-linux.sh [options]"
    echo ""
    echo -e "    ${BOLD}Options:${NC}"
    echo -e "      ${CYAN}--install${NC}        Install Versscript ${DIM}(default)${NC}"
    echo -e "      ${CYAN}--uninstall${NC}      Remove Versscript from this system"
    echo -e "      ${CYAN}--prefix DIR${NC}     Install to DIR instead of /usr/local"
    echo -e "      ${CYAN}--help${NC}           Show this help message"
    echo ""
    echo -e "    ${BOLD}Examples:${NC}"
    echo -e "      ${DIM}sudo ./install-linux.sh${NC}"
    echo -e "      ${DIM}sudo ./install-linux.sh --prefix /opt/versscript${NC}"
    echo -e "      ${DIM}sudo ./install-linux.sh --uninstall${NC}"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Parse Arguments
# ──────────────────────────────────────────────────────────────
ACTION="install"

while [ $# -gt 0 ]; do
    case "$1" in
        --uninstall)    ACTION="uninstall"; shift ;;
        --install)      ACTION="install";   shift ;;
        --prefix)       INSTALL_DIR="$2"; BIN_DIR="$INSTALL_DIR/bin"; LIB_DIR="$INSTALL_DIR/lib/versscript"; SHARE_DIR="$INSTALL_DIR/share/versscript"; shift 2 ;;
        --help|-h)      show_help; exit 0 ;;
        *)              error "Unknown option: $1"; show_help; exit 1 ;;
    esac
done

# ──────────────────────────────────────────────────────────────
#  Main
# ──────────────────────────────────────────────────────────────
if [ "$ACTION" = "uninstall" ]; then
    do_uninstall
    exit 0
fi

show_banner
check_root

detect_distro
detect_arch

echo -e "    ${BOLD}System Information${NC}"
echo -e "    ${DIM}──────────────────────────────────────────${NC}"
echo -e "    OS:           ${DISTRO_NAME}"
echo -e "    Architecture: ${ARCH_LABEL}"
echo -e "    Install to:   ${INSTALL_DIR}"
echo ""

check_existing

# Build from source if no binary
if [ "$BUILD_FROM_SOURCE" = true ]; then
    warn "No pre-built binary found. Building from source..."
    echo ""
    install_build_deps
    build_from_source
fi

# Install
echo -e "    ${BOLD}Installing Versscript${NC}"
echo -e "    ${DIM}──────────────────────────────────────────${NC}"
echo ""

do_install

# VS Code extension
install_vscode_extension

# Verify
verify_install

# Done
show_complete
