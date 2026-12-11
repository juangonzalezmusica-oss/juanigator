#!/bin/bash
# Compila e instala Juanigator en este Mac (VST3 + Audio Unit).
# La primera vez tarda ~15 min; las siguientes, unos minutos.
set -e

WORK="$HOME/Juanigator-build"
REPO_ZIP="https://github.com/juangonzalezmusica-oss/juanigator/archive/refs/heads/main.zip"
CMAKE_URL="https://github.com/Kitware/CMake/releases/download/v3.31.6/cmake-3.31.6-macos-universal.tar.gz"

echo ""
echo "  == Juanigator: compilar e instalar (script v5) =="
echo ""

# 1. Herramientas de Apple (compilador)
if ! xcode-select -p >/dev/null 2>&1; then
    echo "  Hace falta instalar las 'Command Line Tools' de Apple (gratis)."
    echo "  Se abrira una ventana: pulsa 'Instalar'. Cuando acabe, vuelve a ejecutar este script."
    xcode-select --install || true
    exit 1
fi

mkdir -p "$WORK"
cd "$WORK"

# 2. CMake (herramienta de compilacion): siempre la misma version, sin tocar el sistema
CMAKE="$WORK/cmake/CMake.app/Contents/bin/cmake"
if [ ! -x "$CMAKE" ]; then
    echo "  Descargando CMake..."
    curl -fsSL -o cmake.tar.gz "$CMAKE_URL"
    mkdir -p cmake
    tar -xzf cmake.tar.gz -C cmake --strip-components=1
    rm cmake.tar.gz
fi

# 3. Ultima version del codigo
echo "  Descargando la ultima version de Juanigator..."
curl -fsSL -o src.zip "$REPO_ZIP"
rm -rf src
mkdir src
ditto -x -k src.zip src
rm src.zip
SRC="$WORK/src/juanigator-main"
# Las fechas del zip pueden parecer mas antiguas que la compilacion anterior (zona horaria):
# se marcan como recien modificados para que siempre se recompile el codigo nuevo.
find "$SRC" -type f -exec touch {} +

# 4. Compilar (universal: Apple Silicon + Intel, por si Ableton va con Rosetta)
SDK="$(xcrun --sdk macosx --show-sdk-path 2>/dev/null || true)"
if [ -z "$SDK" ] || [ ! -d "$SDK" ]; then
    echo "  No encuentro el SDK de macOS. Reinstala las Command Line Tools con:"
    echo "    sudo rm -rf /Library/Developer/CommandLineTools && xcode-select --install"
    exit 1
fi
export SDKROOT="$SDK"
# Tambien por flags: JUCE compila una herramienta interna que solo hereda el entorno.
export CFLAGS="-isysroot $SDK"
export CXXFLAGS="-isysroot $SDK"
export CC="$(xcrun -f clang)"
export CXX="$(xcrun -f clang++)"
echo "  SDK: $SDK"

# Si una compilacion anterior se configuro sin SDK, se empieza de cero.
if [ -f build/CMakeCache.txt ] && ! grep -q "JGTR_SCRIPT_V4" build/CMakeCache.txt; then
    rm -rf build
fi

echo "  Compilando (la primera vez tarda un rato, paciencia)..."
"$CMAKE" -S "$SRC" -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
         -DCMAKE_OSX_SYSROOT="$SDK" -DJGTR_SCRIPT_V4=ON >/dev/null
"$CMAKE" --build build --config Release -j "$(sysctl -n hw.ncpu)" --target Juanigator_VST3 Juanigator_AU

# 5. Instalar
ART="$WORK/build/Juanigator_artefacts/Release"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"
rm -rf "$VST3_DIR/Juanigator.vst3" "$AU_DIR/Juanigator.component"
cp -R "$ART/VST3/Juanigator.vst3" "$VST3_DIR/"
cp -R "$ART/AU/Juanigator.component" "$AU_DIR/"
codesign --force --deep --sign - "$VST3_DIR/Juanigator.vst3" "$AU_DIR/Juanigator.component" 2>/dev/null || true
killall -9 AudioComponentRegistrar 2>/dev/null || true

echo ""
echo "  LISTO! Juanigator instalado."
echo "  Abre Ableton > Settings > Plug-ins y pulsa 'Rescan'."
echo ""
read -n 1 -s -r -p "  Pulsa cualquier tecla para cerrar."
echo ""
