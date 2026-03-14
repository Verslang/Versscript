#!/bin/bash
# ──────────────────────────────────────────────────────────────
#  Versscript Language Installer for macOS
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
BUILD_FROM_SOURCE=false
GITHUB_REPO="Verslang/Versscript"

# ─── Detect mode ───
if [ -f "$SCRIPT_DIR/build/verss" ] || [ -f "$SCRIPT_DIR/../build/verss" ]; then
    if [ -f "$SCRIPT_DIR/../build/verss" ]; then
        PROJECT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
    else
        PROJECT_DIR="$SCRIPT_DIR"
    fi
elif [ -f "$SCRIPT_DIR/bin/verss" ]; then
    PROJECT_DIR="$SCRIPT_DIR"
    INSTALL_FROM_RELEASE=true
else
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
    echo -e "    ${BOLD}macOS Installer${NC}  ${DIM}v${VERSION}${NC}  ${DIM}│${NC}  ${BLUE}github.com/${GITHUB_REPO}${NC}"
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

need_sudo() {
    if [ ! -w "$BIN_DIR" ] || [ ! -w "$(dirname "$LIB_DIR")" ]; then
        return 0  # true, need sudo
    fi
    return 1  # false, don't need
}

run_privileged() {
    if need_sudo; then
        sudo "$@"
    else
        "$@"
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

detect_mac_info() {
    MAC_VERSION=$(sw_vers -productVersion 2>/dev/null || echo "Unknown")
    MAC_ARCH=$(uname -m)
    case "$MAC_ARCH" in
        arm64)   MAC_ARCH_LABEL="Apple Silicon (arm64)" ;;
        x86_64)  MAC_ARCH_LABEL="Intel (x86_64)" ;;
        *)       MAC_ARCH_LABEL="$MAC_ARCH" ;;
    esac
}

check_xcode_tools() {
    if ! xcode-select -p &>/dev/null; then
        warn "Xcode Command Line Tools not found."
        info "Installing Xcode Command Line Tools..."
        info "A dialog may appear — click 'Install' and wait for it to complete."
        echo ""
        xcode-select --install 2>/dev/null || true

        # Wait for installation
        local max_wait=300
        local waited=0
        while ! xcode-select -p &>/dev/null && [ $waited -lt $max_wait ]; do
            sleep 5
            waited=$((waited + 5))
        done

        if xcode-select -p &>/dev/null; then
            success "Xcode Command Line Tools installed"
        else
            error "Xcode CLT installation timed out. Please install manually and re-run."
            exit 1
        fi
    else
        success "Xcode Command Line Tools found"
    fi
}

install_cmake_mac() {
    if ! command -v cmake &>/dev/null; then
        warn "cmake not found."

        if command -v brew &>/dev/null; then
            info "Installing cmake via Homebrew..."
            brew install cmake 2>&1 | while read -r line; do
                echo -e "    ${DIM}  brew │ $line${NC}"
            done
            success "cmake installed"
        else
            warn "Homebrew not found. Installing Homebrew first..."
            /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
            info "Installing cmake via Homebrew..."
            brew install cmake
            success "cmake installed"
        fi
    else
        success "cmake found"
    fi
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
    nproc_val=$(sysctl -n hw.ncpu 2>/dev/null || echo 2)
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
    run_privileged mkdir -p "$BIN_DIR"
    run_privileged mkdir -p "$LIB_DIR"
    run_privileged mkdir -p "$LIB_DIR/modules"
    run_privileged mkdir -p "$SHARE_DIR/examples"
    run_privileged mkdir -p "$SHARE_DIR/docs"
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

    run_privileged cp "$binary_src" "$BIN_DIR/verss"
    run_privileged chmod +x "$BIN_DIR/verss"
    success "Installed ${DIM}$BIN_DIR/verss${NC}"

    # Step 3: Copy native modules
    current=$((current + 1))
    step "$current" "$total_steps" "Installing native modules"

    local modules_copied=0
    for modules_dir in "$PROJECT_DIR/build/vsnativemodules" "$PROJECT_DIR/src/vsnativemodules"; do
        if [ -d "$modules_dir" ]; then
            run_privileged cp -R "$modules_dir"/* "$LIB_DIR/modules/" 2>/dev/null || true
            modules_copied=1
        fi
    done

    if [ "$modules_copied" -eq 1 ]; then
        local mod_count
        mod_count=$(find "$LIB_DIR/modules" -name "*.vs" 2>/dev/null | wc -l | tr -d ' ')
        success "Installed $mod_count native module(s)"
    else
        warn "No native modules found (skipped)"
    fi

    # Step 4: Copy examples
    current=$((current + 1))
    step "$current" "$total_steps" "Installing examples"

    if [ -d "$PROJECT_DIR/examples" ]; then
        run_privileged cp -R "$PROJECT_DIR/examples"/* "$SHARE_DIR/examples/" 2>/dev/null || true
        local ex_count
        ex_count=$(find "$SHARE_DIR/examples" -name "*.vs" 2>/dev/null | wc -l | tr -d ' ')
        success "Installed $ex_count example script(s)"
    else
        warn "No examples found (skipped)"
    fi

    # Step 5: Copy docs
    current=$((current + 1))
    step "$current" "$total_steps" "Installing documentation"

    if [ -d "$PROJECT_DIR/docs" ]; then
        run_privileged cp -R "$PROJECT_DIR/docs"/* "$SHARE_DIR/docs/" 2>/dev/null || true
        success "Documentation installed"
    else
        warn "No docs found (skipped)"
    fi

    # Step 6: Shell config
    current=$((current + 1))
    step "$current" "$total_steps" "Configuring shell"

    if echo "$PATH" | grep -q "$BIN_DIR"; then
        success "verss is already on PATH"
    else
        # For macOS, add to shell profiles
        local shell_rc=""
        if [ -n "$SHELL" ]; then
            case "$SHELL" in
                */zsh)  shell_rc="$HOME/.zshrc" ;;
                */bash) shell_rc="$HOME/.bash_profile" ;;
                *)      shell_rc="$HOME/.profile" ;;
            esac
        else
            shell_rc="$HOME/.zshrc"  # macOS default
        fi

        if [ -n "$shell_rc" ]; then
            # Only add if not already present
            if ! grep -q "versscript" "$shell_rc" 2>/dev/null; then
                echo "" >> "$shell_rc"
                echo "# Versscript Language" >> "$shell_rc"
                echo "export PATH=\"$BIN_DIR:\$PATH\"" >> "$shell_rc"
                success "Added to $shell_rc"
            else
                success "PATH entry already in $shell_rc"
            fi
        fi
    fi
}

install_vscode_extension() {
    if command -v code &>/dev/null; then
        info "VS Code detected. Install Versscript extension? [y/N] "
        read -r -n 1 response
        echo ""
        if [[ "$response" =~ ^[Yy]$ ]]; then
            local vsix=""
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

    # Verify code signing (macOS Gatekeeper)
    if codesign -v "$BIN_DIR/verss" 2>/dev/null; then
        success "Binary is code-signed"
    else
        warn "Binary is unsigned — you may need to allow it in System Settings > Privacy & Security"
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
    echo -e "    ${GREEN}│${NC}    ${CYAN}source ~/.zshrc${NC}                                          ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}                                                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}  ${YELLOW}⚠  If macOS blocks the binary:${NC}                             ${GREEN}│${NC}"
    echo -e "    ${GREEN}│${NC}    System Settings → Privacy & Security → Allow             ${GREEN}│${NC}"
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
    run_privileged rm -f "$BIN_DIR/verss"
    success "Removed $BIN_DIR/verss"

    info "Removing library directory..."
    run_privileged rm -rf "$LIB_DIR"
    success "Removed $LIB_DIR"

    info "Removing shared data..."
    run_privileged rm -rf "$SHARE_DIR"
    success "Removed $SHARE_DIR"

    # Remove from shell rc
    local shell_rc=""
    case "$SHELL" in
        */zsh)  shell_rc="$HOME/.zshrc" ;;
        */bash) shell_rc="$HOME/.bash_profile" ;;
        *)      shell_rc="$HOME/.profile" ;;
    esac

    if [ -n "$shell_rc" ] && [ -f "$shell_rc" ]; then
        if grep -q "versscript" "$shell_rc" 2>/dev/null; then
            sed -i.bak '/# Versscript Language/d;/versscript/d' "$shell_rc" 2>/dev/null || \
                sed -i '' '/# Versscript Language/d;/versscript/d' "$shell_rc" 2>/dev/null || true
            success "Removed PATH entry from $shell_rc"
        fi
    fi

    echo ""
    echo -e "    ${GREEN}✓  Versscript has been uninstalled.${NC}"
    echo ""
}

# ──────────────────────────────────────────────────────────────
#  Help
# ──────────────────────────────────────────────────────────────
show_help() {
    show_banner
    echo -e "    ${BOLD}Usage:${NC}  ./install-mac.sh [options]"
    echo ""
    echo -e "    ${BOLD}Options:${NC}"
    echo -e "      ${CYAN}--install${NC}        Install Versscript ${DIM}(default)${NC}"
    echo -e "      ${CYAN}--uninstall${NC}      Remove Versscript from this system"
    echo -e "      ${CYAN}--prefix DIR${NC}     Install to DIR instead of /usr/local"
    echo -e "      ${CYAN}--help${NC}           Show this help message"
    echo ""
    echo -e "    ${BOLD}Examples:${NC}"
    echo -e "      ${DIM}./install-mac.sh${NC}"
    echo -e "      ${DIM}./install-mac.sh --prefix ~/versscript${NC}"
    echo -e "      ${DIM}./install-mac.sh --uninstall${NC}"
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

detect_mac_info

echo -e "    ${BOLD}System Information${NC}"
echo -e "    ${DIM}──────────────────────────────────────────${NC}"
echo -e "    macOS:        ${MAC_VERSION}"
echo -e "    Architecture: ${MAC_ARCH_LABEL}"
echo -e "    Install to:   ${INSTALL_DIR}"
echo ""

if need_sudo; then
    info "Administrator access required. You may be prompted for your password."
    echo ""
fi

check_existing

# Build from source if no binary
if [ "$BUILD_FROM_SOURCE" = true ]; then
    warn "No pre-built binary found. Building from source..."
    echo ""
    check_xcode_tools
    install_cmake_mac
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
