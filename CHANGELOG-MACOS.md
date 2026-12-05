# Cambios de la adaptación para macOS Apple Silicon

Cambios realizados por Gera Meraki sobre PSeInt 20220506 de Pablo Novara (commit `5ee1dc26`
del repositorio oficial). El detalle técnico de cada punto está en [PLAN-MACOS.md](PLAN-MACOS.md).

## 20220506-mac-arm64.2 — 2026-12-04

- Pantalla de inicio (splash): muestra la versión real de esta adaptación en lugar de la
  versión fija que traía la imagen (solo macOS).
- Ventana de ayuda: iconos nuevos en la barra, botones con respuesta visual y estado
  "activado" visible, texto guía en el buscador y búsqueda con Enter (solo macOS).
- Panel "Paso a paso": botones con icono y texto, animación al presionar e iconos
  atenuados cuando están deshabilitados (solo macOS).

## 20220506-mac-arm64.1 — 2026-12-04

### Compilación y empaquetado
- Nueva configuración `make ARCH=mac` (`configs/config.mac`): compilación nativa con clang y
  wxWidgets 3.3 de Homebrew.
- `dist/build-macos-app.sh`: genera `PSeInt.app` con sus bibliotecas incluidas y firma ad-hoc.
- `dist/build-macos-dmg.sh`: genera el instalador `.dmg`.
- Identificador propio del bundle y versión `20220506.<entrega>`.

### Interfaz principal (solo macOS)
- Corregidas las ventanas y paneles que no respondían a los clicks.
- Mejor contraste de textos y paneles; botones de comandos y operadores distinguibles, con
  resaltado al pasar el mouse y animación al presionar (`mxFlatButton.h`).
- Iconos de la barra de herramientas dibujados con SF Symbols (`osx_icons.mm`).
- Diálogos nativos y botones estándar en español.
- "Salir" y "Acerca de" ubicados en el menú de la aplicación.
- La ventana ya no crece en cada inicio.
- "Buscar actualizaciones" informa que es una compilación no oficial en lugar de consultar
  el sitio del proyecto original.
- Créditos de la adaptación en "Acerca de", debajo de los del autor original.

### Editor de diagramas de flujo
- Solo macOS: iconos nuevos en la barra, figuras en tarjetas con respuesta visual, zoom
  adaptado al trackpad, cierre del editor si la ventana principal termina.
- Todas las plataformas: corregido un cierre inesperado tras un click rápido sobre una
  figura (uso de memoria liberada), el aviso falso de "modificado", la tecla Shift que
  quedaba activa, Esc en la lista de subprocesos, acentos y ñ en las etiquetas, y un
  desbordamiento de un byte en el búfer de comunicación.

### Ayuda (todas las plataformas)
- `bin/help/comandos.hlp` reescrito: cada comando explica qué hace, qué completar, un
  ejemplo y su variante con Shift.
- Tooltip propio en cada botón del panel de comandos.
- El panel inferior conserva el título "Ayuda Rápida" al mostrar la ayuda de un comando.

### Pruebas
- `wxPSeInt/autotest.h`: mecanismo de pruebas automáticas, inactivo salvo que se defina
  la variable de entorno `PSEINT_AUTOTEST`.
