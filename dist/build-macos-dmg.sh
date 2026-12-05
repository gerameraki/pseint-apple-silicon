#!/bin/bash
# Genera el instalador para macOS: una imagen de disco (.dmg) con PSeInt.app y un acceso
# a la carpeta Aplicaciones, para instalar arrastrando. Requiere haber ejecutado antes
#   make ARCH=mac && dist/build-macos-app.sh
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
APP="$ROOT/dist/PSeInt.app"
[ -d "$APP" ] || { echo "Falta $APP: ejecute antes dist/build-macos-app.sh" >&2; exit 1; }

VERSION="$(awk '/#define VERSION/{print $3}' "$ROOT/wxPSeInt/version.h")"
FORK_BUILD="$(awk -F'"' '/#define FORK_BUILD/{print $2}' "$ROOT/wxPSeInt/fork_info.h")"
NAME="PSeInt-$VERSION-mac-arm64.$FORK_BUILD"
DMG="$ROOT/dist/$NAME.dmg"

STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT
cp -R "$APP" "$STAGE/PSeInt.app"
ln -s /Applications "$STAGE/Aplicaciones"
cp "$ROOT/dist/license.txt" "$STAGE/Licencia-GPL.txt"
cat > "$STAGE/LEEME.txt" <<TXT
PSeInt $VERSION - compilacion no oficial para macOS Apple Silicon (entrega $FORK_BUILD)

PSeInt es obra de Pablo Novara (http://pseint.sourceforge.net), licencia GPL v2.
Adaptacion para macOS Apple Silicon: Gera Meraki (Gera.Meraki@gmail.com).

INSTALAR
  Arrastre PSeInt sobre la carpeta Aplicaciones.

PRIMERA VEZ QUE SE ABRE
  Esta aplicacion no esta firmada con una cuenta de desarrollador de Apple, por lo
  que macOS mostrara un aviso la primera vez. Para abrirla:
    1. Intente abrir PSeInt (aparecera el aviso; cierrelo).
    2. Vaya a Ajustes del Sistema > Privacidad y seguridad.
    3. Mas abajo, junto a "PSeInt", elija "Abrir igualmente".
  Solo hace falta una vez.

REQUISITOS
  Mac con procesador Apple (M1 o posterior) y macOS $(/usr/libexec/PlistBuddy -c "Print :LSMinimumSystemVersion" "$APP/Contents/Info.plist") o posterior.
TXT

rm -f "$DMG"
hdiutil create -volname "PSeInt $VERSION" -srcfolder "$STAGE" -ov -format UDZO "$DMG" >/dev/null
echo "Listo: $DMG"
