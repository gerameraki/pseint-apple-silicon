# PSeInt para Mac con Apple Silicon

Versión de [PSeInt](http://pseint.sourceforge.net) que funciona de forma nativa en los Mac
con procesador Apple (M1, M2, M3, M4…).

PSeInt es una herramienta para aprender a programar: se escriben algoritmos en un
pseudolenguaje en español, se ejecutan paso a paso y se ven como diagramas de flujo.

> **Compilación no oficial.** PSeInt es obra de **Pablo Novara** y este repositorio no
> pertenece al proyecto original. Es una adaptación hecha por **Gera Meraki** para que el
> programa funcione bien en los Mac actuales.

## Descargar

### [⬇️ Descargar PSeInt para Mac (.dmg)](https://github.com/gerameraki/pseint-apple-silicon/releases/latest/download/PSeInt-20220506-mac-arm64.1.dmg)

Todas las versiones publicadas están en la página de
[descargas](https://github.com/gerameraki/pseint-apple-silicon/releases).

**Requisitos**

| | |
|---|---|
| Procesador | Apple Silicon (M1 o posterior). No funciona en Mac con Intel. |
| Sistema | macOS 27 o posterior |
| Espacio | 30 MB |

## Instalar

1. Abra el archivo `.dmg` que descargó.
2. Arrastre **PSeInt** sobre la carpeta **Aplicaciones**.
3. Abra PSeInt desde Aplicaciones.

### Si macOS no deja abrirlo

La primera vez aparecerá un aviso, porque la aplicación no está registrada con una cuenta
de desarrollador de Apple. Es normal y se resuelve una sola vez:

1. Cierre el aviso.
2. Vaya a **Ajustes del Sistema → Privacidad y seguridad**.
3. Baje hasta el mensaje sobre "PSeInt" y elija **Abrir igualmente**.

## Qué tiene de distinto

Respecto del PSeInt oficial, esta versión:

- **Funciona de forma nativa** en Apple Silicon, sin Rosetta.
- **Corrige la interfaz en macOS:** ventanas y paneles que no respondían a los clicks,
  textos con poco contraste y diálogos en inglés.
- **Tiene botones e iconos más claros,** nítidos en pantallas Retina y con respuesta visual
  al presionarlos.
- **Mejora el editor de diagramas de flujo:** figuras e iconos rediseñados, zoom con el
  trackpad y varios errores corregidos (entre ellos un cierre inesperado).
- **Explica mejor cada comando:** al insertar Escribir, Leer, Si-Entonces, Para, etc., el
  panel "Ayuda Rápida" dice qué hace, qué hay que completar y muestra un ejemplo.

El pseudolenguaje, los perfiles, los ejemplos y la exportación a otros lenguajes son los
mismos del PSeInt original.

La lista completa está en [CHANGELOG-MACOS.md](CHANGELOG-MACOS.md); el detalle técnico de
cada corrección, en [PLAN-MACOS.md](PLAN-MACOS.md).

## Limitaciones conocidas

- Solo funciona en macOS 27 o posterior y en procesadores Apple.
- No está notarizada por Apple, de ahí el aviso al abrirla por primera vez.
- No se actualiza sola: las versiones nuevas se publican en la página de
  [descargas](https://github.com/gerameraki/pseint-apple-silicon/releases).

## Reportar un problema

Si algo falla en esta versión para Mac, repórtelo en los
[issues de este repositorio](https://github.com/gerameraki/pseint-apple-silicon/issues),
no al autor original: él no hizo estos cambios.

Para consultas sobre PSeInt en general (el lenguaje, otras plataformas), el sitio oficial
es http://pseint.sourceforge.net.

## Compilar desde el código

Necesita las herramientas de línea de comandos de Xcode y wxWidgets de Homebrew:

```bash
xcode-select --install
brew install wxwidgets
```

Luego, desde la carpeta del repositorio:

```bash
make ARCH=mac -j8            # compila todos los módulos en bin/
dist/build-macos-app.sh      # genera dist/PSeInt.app, con sus bibliotecas y firmado
dist/build-macos-dmg.sh      # genera el instalador .dmg en dist/
```

Para publicar una versión nueva: incremente `FORK_BUILD` en `wxPSeInt/fork_info.h`,
anote los cambios en `CHANGELOG-MACOS.md` y repita los tres pasos.

La documentación original sobre el código está en [fuentes.txt](fuentes.txt).

### Ramas

| Rama | Contenido |
|---|---|
| `macos-apple-silicon` | Esta adaptación (rama principal) |
| `master` | Código oficial de PSeInt, sin cambios, tal como está en SourceForge |

El código base es PSeInt `20220506` (commit `5ee1dc26` del repositorio oficial
`git://git.code.sf.net/p/pseint/code`). El historial original se conserva completo.

## Créditos y licencia

- **PSeInt:** Copyleft 2003-2021, Pablo Novara (zaskar_84@yahoo.com.ar) —
  http://pseint.sourceforge.net
- **Adaptación para macOS Apple Silicon:** 2026, Gera Meraki (Gera.Meraki@gmail.com)
- Bibliotecas y recursos de terceros: ver [bin/help/about.html](bin/help/about.html).

Todo se distribuye bajo la licencia **GPL v2** ([texto completo](dist/license.txt)). Puede
usar, modificar y redistribuir este programa siempre que conserve estos créditos, indique
sus cambios y entregue el código fuente bajo la misma licencia.
