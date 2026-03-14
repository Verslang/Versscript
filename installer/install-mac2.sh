#!/bin/bash
set -e

echo "============================================"
echo "  Versscript Language Installer - macOS"
echo "============================================"
echo ""

INSTALL_DIR="/usr/local"
BIN_DIR="$INSTALL_DIR/bin"
LIB_DIR="$INSTALL_DIR/lib/versscript"
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

echo "[*] Installing Versscript to: $INSTALL_DIR"
echo ""

# Check if binary exists
if [ ! -f "$PROJECT_DIR/build/verss" ]; then
    echo "[!] Error: build/verss not found."
    echo "    Please build the project first:"
    echo "    cd $PROJECT_DIR && mkdir -p build && cd build && cmake .. && make"
    exit 1
fi

# Create directories (may need sudo)
if [ ! -w "$BIN_DIR" ]; then
    echo "[!] Need sudo access to install to $INSTALL_DIR"
    sudo mkdir -p "$BIN_DIR" "$LIB_DIR"
    sudo cp "$PROJECT_DIR/build/verss" "$BIN_DIR/verss"
    sudo chmod +x "$BIN_DIR/verss"
else
    mkdir -p "$BIN_DIR" "$LIB_DIR"
    cp "$PROJECT_DIR/build/verss" "$BIN_DIR/verss"
    chmod +x "$BIN_DIR/verss"
fi
echo "[+] Installed verss to $BIN_DIR/verss"

# Copy examples
if [ -d "$PROJECT_DIR/examples" ]; then
    mkdir -p "$LIB_DIR/examples" 2>/dev/null || sudo mkdir -p "$LIB_DIR/examples"
    cp "$PROJECT_DIR"/examples/*.vs "$LIB_DIR/examples/" 2>/dev/null || \
        sudo cp "$PROJECT_DIR"/examples/*.vs "$LIB_DIR/examples/" 2>/dev/null || true
    echo "[+] Copied example scripts"
fi

# Copy documentation
if [ -d "$PROJECT_DIR/docs" ]; then
    mkdir -p "$LIB_DIR/docs" 2>/dev/null || sudo mkdir -p "$LIB_DIR/docs"
    cp "$PROJECT_DIR"/docs/*.md "$LIB_DIR/docs/" 2>/dev/null || \
        sudo cp "$PROJECT_DIR"/docs/*.md "$LIB_DIR/docs/" 2>/dev/null || true
    echo "[+] Copied documentation"
fi

echo ""
echo "============================================"
echo "  Installation Complete!"
echo "============================================"
echo ""
echo "  Binary: $BIN_DIR/verss"
echo "  Examples: $LIB_DIR/examples/"
echo ""
echo "  Usage:"
echo "    verss run script.vs"
echo "    verss repl"
echo "    verss compile script.vs -o output"
echo "    verss --help"
echo ""
