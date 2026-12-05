#!/bin/bash
# Genera dist/PSeInt.app nativo (arm64 en Apple Silicon) a partir de lo compilado con
#   make ARCH=mac
# Copia dentro del bundle las bibliotecas de Homebrew que se usan (wxWidgets y sus
# dependencias), reescribe sus rutas con install_name_tool y firma todo (ad-hoc),
# porque en Apple Silicon un binario sin firma valida es terminado por el sistema.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
APP="$ROOT/dist/PSeInt.app"
C="$APP/Contents"

rm -rf "$APP"
mkdir -p "$C/MacOS" "$C/Resources/Fonts" "$C/Frameworks"

cp -R "$ROOT/bin/"* "$C/Resources/"
rm -f "$C/Resources/linux.txt" "$C/Resources/windows.txt"
mv "$C/Resources/"*.ttf "$C/Resources/Fonts/"
mv "$C/Resources/wxPSeInt" "$C/MacOS/pseint"
cp "$ROOT/dist/Info.plist" "$C/Info.plist"
# Castellano: con es.lproj los dialogos nativos (Abrir, Guardar, Imprimir) salen en el idioma
# del sistema, y el catalogo de wxWidgets traduce sus textos estandar (Si/No/Cancelar...)
mkdir -p "$C/Resources/es.lproj"
WXMO="$(ls "$(brew --prefix)"/share/locale/es/LC_MESSAGES/wxstd-*.mo 2>/dev/null | head -1)"
[ -n "$WXMO" ] && cp "$WXMO" "$C/Resources/es.lproj/"
cp "$ROOT/bin/imgs/icon.icns" "$C/Resources/pseint.icns"
# Version: la del codigo original (wxPSeInt/version.h) + el numero de entrega propia
# (FORK_BUILD en wxPSeInt/fork_info.h). Ej: 20220506.1 -> "20220506-mac-arm64.1"
VERSION="$(awk '/#define VERSION/{print $3}' "$ROOT/wxPSeInt/version.h")"
FORK_BUILD="$(awk -F'"' '/#define FORK_BUILD/{print $2}' "$ROOT/wxPSeInt/fork_info.h")"
# version minima real de macOS: la que exigen los binarios (las bibliotecas de Homebrew
# se compilan para el sistema en que se instalan)
MINOS="$(otool -l "$C/MacOS/pseint" | awk '/LC_BUILD_VERSION/{f=1} f&&/minos/{print $2; exit}')"
/usr/libexec/PlistBuddy -c "Set :CFBundleVersion $VERSION.$FORK_BUILD" \
	-c "Set :CFBundleShortVersionString $VERSION.$FORK_BUILD" \
	-c "Set :LSMinimumSystemVersion ${MINOS:-11.0}" "$C/Info.plist"
cp "$ROOT/dist/license.txt" "$C/Resources/license.txt"

# --- empaquetar dylibs no-sistema (todo lo que no viene de /usr/lib o /System) ---
is_external() { [[ "$1" != /usr/lib/* && "$1" != /System/* && "$1" != @* ]]; }

LIST=("$C/MacOS/pseint")
for f in psterm pseval psdrawE psdraw3 pseint psexport updatem; do
	[ -f "$C/Resources/$f" ] && LIST+=("$C/Resources/$f")
done

while [ ${#LIST[@]} -gt 0 ]; do
	NEXT=()
	for FILE in "${LIST[@]}"; do
		chmod u+w "$FILE"
		while read -r DEP; do
			if [[ "$DEP" == @rpath/* ]]; then
				# dependencias de Homebrew referenciadas via @rpath (ej: libsharpyuv)
				CAND="$(brew --prefix)/lib/${DEP#@rpath/}"
				[ -f "$CAND" ] || continue
				DEP_SRC="$CAND"
			else
				is_external "$DEP" || continue
				DEP_SRC="$DEP"
			fi
			# usar siempre el nombre real del archivo (sin symlinks): si no, la misma
			# biblioteca se copia dos veces (ej: libwx_baseu-3.3.dylib y
			# libwx_baseu-3.3.4.0.0.dylib) y se cargan dos copias de wxWidgets
			DEP_SRC="$(realpath "$DEP_SRC")"
			NAME="$(basename "$DEP_SRC")"
			if [[ "$FILE" == "$C/Frameworks/"* ]]; then NEW="@loader_path/$NAME"; else
				NEW="@executable_path/../Frameworks/$NAME"; fi
			install_name_tool -change "$DEP" "$NEW" "$FILE" 2>/dev/null
			if [ ! -f "$C/Frameworks/$NAME" ]; then
				cp "$DEP_SRC" "$C/Frameworks/$NAME"
				chmod u+w "$C/Frameworks/$NAME"
				install_name_tool -id "@rpath/$NAME" "$C/Frameworks/$NAME" 2>/dev/null
				NEXT+=("$C/Frameworks/$NAME")
			fi
		done < <(otool -L "$FILE" | tail -n +2 | awk '{print $1}')
	done
	LIST=("${NEXT[@]+"${NEXT[@]}"}")
done

# --- firma ad-hoc (dylibs primero, luego ejecutables, luego el bundle) ---
codesign --force --sign - "$C/Frameworks/"*.dylib
for f in "$C/Resources/"*; do
	[ -f "$f" ] && file "$f" | grep -q 'Mach-O' && codesign --force --sign - "$f"
done
codesign --force --sign - "$APP"
codesign --verify --deep --strict "$APP"

echo "Listo: $APP"
