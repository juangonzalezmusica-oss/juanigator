#!/bin/bash
# Instalador de Juanigator para macOS (VST3 + Audio Unit)
cd "$(dirname "$0")" || exit 1

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"

echo ""
echo "  Instalando Juanigator..."
echo ""

mkdir -p "$VST3_DIR" "$AU_DIR"
rm -rf "$VST3_DIR/Juanigator.vst3" "$AU_DIR/Juanigator.component"
cp -R "Juanigator.vst3" "$VST3_DIR/" || { echo "Error copiando el VST3"; exit 1; }
cp -R "Juanigator.component" "$AU_DIR/" || { echo "Error copiando el AU"; exit 1; }

# Quita la marca de "descargado de internet" para que macOS deje cargarlo.
xattr -dr com.apple.quarantine "$VST3_DIR/Juanigator.vst3" "$AU_DIR/Juanigator.component" 2>/dev/null

# Refresca la cache de Audio Units.
killall -9 AudioComponentRegistrar 2>/dev/null

echo "  Listo:"
echo "   - $VST3_DIR/Juanigator.vst3"
echo "   - $AU_DIR/Juanigator.component"
echo ""
echo "  Abre Ableton > Settings > Plug-ins y pulsa 'Rescan'."
echo ""
read -n 1 -s -r -p "  Pulsa cualquier tecla para cerrar."
echo ""
