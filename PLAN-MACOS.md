# PSeInt en macOS con Apple Silicon: auditoría y plan de corrección

Fecha: 2026-12-04 · Base: commit `5ee1dc26` del repositorio oficial (2022-07-19) · Equipo de prueba: macOS 27, arm64, wxWidgets 3.3.4 (Homebrew)

## 1. Cómo se probó

No fue posible ver la pantalla ni mover el ratón real, así que se agregó un **modo de prueba interno** (`wxPSeInt/autotest.h`). Solo se activa si existe la variable de entorno `PSEINT_AUTOTEST`; sin ella no hace nada. Permite, desde fuera, disparar menús y botones, escribir en el editor, enviar teclas y capturar cada ventana (incluido el lienzo OpenGL del diagrama de flujo).

Limitación: los eventos son sintéticos. Prueban la lógica de la aplicación, no el camino nativo del teclado y el ratón. Lo que depende de eso figura en la sección 4.

## 2. Errores encontrados y estado

| # | Problema | Causa | Corrección | Estado |
|---|----------|-------|------------|--------|
| 1 | La app no abría en chip M | `Info.plist` con clave inválida (`CFBundleExecutableFile` → `peint`) y binarios arm64 sin firmar | `dist/Info.plist` reescrito; firma ad-hoc en `dist/build-macos-app.sh` | Corregido y verificado |
| 2 | No compilaba con el toolchain actual | Cambios de API en wxWidgets 3.3 y `std::random_shuffle` eliminado en C++17 | `mxVarWindow.cpp`, `mxBacktrace.cpp`, `pseval/mxMainWindow.cpp`; nuevo `configs/config.mac` | Corregido y verificado |
| 3 | La ventana se veía pero no respondía a clics ni teclado | El empaquetado copiaba cada biblioteca de wxWidgets dos veces (dos nombres del mismo archivo) y se cargaban dos copias | `build-macos-app.sh` resuelve el nombre real antes de copiar | Corregido y verificado |
| 4 | Los paneles laterales (Operadores, Variables, Comandos, Paso a paso) aparecían un instante y desaparecían | Al terminar la animación se dejaba el tamaño mínimo en `-1`; wxWidgets 3.3 recalcula el panel y lo deja en 18 px de ancho | `mxMainWindow::ShowPanel` conserva el ancho final como mínimo y preferido | Corregido y verificado (199 px) |
| 5 | Interfaz ilegible con macOS en modo oscuro (texto verde/azul sobre fondo oscuro, iconos con recuadro negro) | wxWidgets 3.3 sigue el modo oscuro del sistema; la interfaz está diseñada para tema claro | `OSDep::AppInit` fuerza apariencia clara en los 5 programas; el tema oscuro propio del editor sigue disponible | Corregido y verificado |
| 6 | La terminal de ejecución usaba una fuente proporcional (columnas desalineadas) | Inconsolata solo se registraba para el ejecutable principal del bundle; la terminal es otro proceso | `OSDep::AppInit` registra la fuente con CoreText en cada proceso | Corregido y verificado |
| 7 | Barra de formas del editor de diagramas con fondo negro | En macOS la barra de herramientas es nativa y `GetBackgroundColour()` devuelve negro | `psdraw3/MainWindow.cpp` usa el color de fondo del sistema | Corregido y verificado |
| 8 | Dependencia `libsharpyuv` faltante en el bundle | Se referencia por `@rpath` y el script la ignoraba | `build-macos-app.sh` resuelve dependencias `@rpath` de Homebrew | Corregido y verificado |
| 9 | En el editor, el código quedaba en gris (casi invisible con fondo negro) salvo las líneas cercanas al cursor | El coloreado solo procesaba hasta la línea del cursor; al abrir, pegar o insertar estructuras el resto quedaba en el color "sin procesar" `#888888` | `mxSource::OnStyleNeeded` colorea hasta la posición que pide el evento; colores tenues (texto sin procesar, comentarios, números de línea) con más contraste en ambos temas | Corregido y verificado |
| 10 | Títulos de los paneles (Comandos, Variables, Operadores, Paso a paso) en gris claro sobre gris | Colores por defecto de wxAUI en macOS | `mxMainWindow.cpp` fija fondo claro y texto oscuro para los títulos | Corregido y verificado |
| 11 | Títulos de categoría del panel de operadores ("Op. Algebraicos"…) en gris tenue | macOS dibuja así los botones sin borde e ignora el color pedido | Resuelto con el botón propio del punto 13 (negrita, texto oscuro) | Corregido y verificado |
| 12 | Botones apilados (panel de comandos, operadores, Pausar/Avanzar del paso a paso) se veían como un solo bloque gris | macOS dibuja los botones como píldoras grises sin borde y estaban pegados | Separación entre botones en `mxUtils.cpp`, `mxOpersWindow.cpp` y `mxDebugWindow.cpp` (solo macOS) | Corregido; verificado en comandos y operadores |
| 13 | Al presionar un botón de los paneles no había ninguna señal visual | Los botones nativos, con ese tamaño y estilo, no muestran el estado presionado en macOS | Nuevo `wxPSeInt/mxFlatButton.h`: resalta con el mouse encima, se oscurece y hunde al presionar y hace un destello de ~180 ms al soltar. Se usa en comandos y operadores (solo macOS). De paso resuelve el punto 11 y el recorte de botones largos | Corregido; estados verificados con eventos simulados |
| 14 | Íconos de la barra principal anticuados y borrosos en Retina (PNG de 24×24) | Mapas de bits pequeños | `wxPSeInt/osx_icons.mm` dibuja SF Symbols del sistema en tiempo de ejecución (Ejecutar verde, Paso a paso naranja, Diagrama azul); si un símbolo no existe se usa el PNG original. Solo con `ARCH=mac` | Íconos generados y revisados (`dist/iconos-barra-macos.png`); falta verlos en la barra real |
| 15 | El editor de diagramas de flujo conservaba los íconos viejos en su barra y la barra de figuras era una tira de imágenes separadas solo por una línea | PNG de 24×24 y dibujo plano en OpenGL | `psdraw3/MainWindow.cpp` usa los mismos SF Symbols (`osx_icons.mm`, también compilado en `psdraw3/Makefile`) y agrega ayudas emergentes; `psdraw3/ShapesBar.cpp` dibuja cada figura en su propio botón redondeado, con resaltado al pasar el ratón y destello al presionar; rótulo nuevo y nítido para la barra retraída (`bin/imgs/flow/*/commands_mac.png`). Solo macOS | Barra de figuras verificada con capturas (reposo y resaltado); íconos revisados (`dist/iconos-diagrama-macos.png`); falta ver la barra real y el destello al hacer clic |
| 16 | Los diálogos nativos (Abrir, Guardar, Imprimir) y los botones de los mensajes salían en inglés (Yes/No/Cancel) con el sistema en español | La app no declaraba su idioma y no cargaba el catálogo de textos de wxWidgets | `dist/Info.plist` declara español; `build-macos-app.sh` incluye `es.lproj` con el catálogo; `OSDep::AppInit` carga las traducciones (sin tocar el formato de números) | Corregido y verificado (panel "Abrir", botones Sí/No/Cancelar, también en el editor de diagramas) |
| 17 | La ventana principal crecía ~52 px de alto en cada inicio | La barra de herramientas nativa se agrega después de fijar el tamaño guardado | `wxPSeInt/Application.cpp` vuelve a aplicar el tamaño guardado | Corregido y verificado (704 → 704) |
| 18 | Diagrama: un clic muy rápido sobre una figura de la barra (toque del trackpad) dejaba la figura pegada y la barra oculta; al presionar y arrastrar otra vez, el editor se cerraba solo | La barra se quedaba con el evento de soltar, y luego se usaba una entidad ya destruida (`to_set_mouse`) | `psdraw3/Events.cpp` procesa siempre el soltar con una entidad agarrada; `Entity::~Entity` limpia los punteros pendientes | Corregido y verificado (el mismo recorrido ya no falla) |
| 19 | Diagrama: un clic de más en la barra de figuras marcaba el diagrama como modificado (preguntaba por aplicar cambios sin haber cambiado nada) | Crear y descartar la figura contaba como cambio | `g_modified_lock` en `Events.cpp`, usado en `ShapesBar.cpp` y `Draw.cpp` | Corregido y verificado |
| 20 | Diagrama: el zoom saltaba con el trackpad (cada evento, incluso con desplazamiento 0 u horizontal, era un 10 %) | No se miraba cuánto ni en qué eje se desplazó | `Canvas::OnMouseWheel` ignora eventos vacíos y horizontales y hace el zoom proporcional | Corregido; verificado con eventos simulados, falta sentirlo con trackpad real |
| 21 | Diagrama: Shift podía quedar "trabado" (cada clic duplicaba bloques o iniciaba una selección) | Los modificadores se seguían solo por teclas sobre el lienzo; si se soltaba Shift en otra ventana no se enteraba | `Canvas::SyncModifiers` toma el estado del propio evento del ratón | Corregido y verificado |
| 22 | Diagrama: con la lista de subprocesos abierta, Esc cerraba todo el editor | `keyboard_cb` no consideraba la lista | Esc cierra solo la lista | Corregido y verificado |
| 23 | Diagrama: letras acentuadas y ñ podían no escribirse en los rótulos | wxWidgets informa esos caracteres solo como Unicode | `Canvas::OnChar` usa el carácter Unicode cuando hace falta | Corregido en código; falta probar con teclado real |
| 24 | Si wxPSeInt terminaba a la fuerza, el editor de diagramas quedaba abierto y huérfano | No vigilaba al proceso padre | `idle_func` cierra el editor si el padre desaparece (macOS); además se corrigió un desborde de 1 byte en `Comm.cpp` | Corregido y verificado |
| 25 | "Salir" figuraba con Alt+F4 y "Acerca de" fuera del menú de la aplicación | Convención de Windows | `wxApp::s_macExitMenuItemId` / `s_macAboutMenuItemId` | Aplicado; falta verlo en la barra de menú real |
| 26 | El panel inferior decía "Errores de Sintaxis" al mostrar la ayuda de un comando | El título se cambiaba antes de saber si había errores | `ShowRTResult` solo cambia el título cuando corresponde | Verificado en capturas |
| 27 | Las descripciones de los botones de comandos eran ambiguas | Textos originales muy breves | `bin/help/comandos.hlp` reescrito (qué hace, qué completar, ejemplo, variante con Shift) y tooltip propio por botón en `AddCommandButton` | Panel verificado en capturas; ejemplos ejecutados en el intérprete; tooltips no vistos (requieren mouse real) |
| 28 | La barra de la ventana de ayuda usaba iconos PNG de baja resolución y botones nativos sin estado visible | Botones `wxBitmapButton` con PNG de 20 px; el "activado" se indicaba con un color de fondo que macOS ignora | Botones `mxFlatButton` con SF Symbols, estado activado (`SetToggled`), texto guía y Enter en el buscador | Verificado en capturas |
| 29 | Los botones del panel "Paso a paso" no daban respuesta visual al presionarlos | Eran imágenes con el texto incluido sobre botones nativos | `mxFlatButton` con icono + texto (`SetContent`), iconos atenuados al deshabilitarse | Verificado: ciclo Primer Paso → Avanzar → Detener cambia textos e iconos |
| 30 | El splash mostraba "v20210609", que no era la versión del programa | El número está dibujado en la imagen | `mxSplashScreen::OnPaint` lo tapa y escribe `VERSION` + `FORK_TAG` (macOS) | Verificado en captura |

## 3. Funciones recorridas (resultado correcto)

- **Primer inicio:** ventana de bienvenida y elección de perfil; la configuración se guarda al salir y no vuelve a preguntar.
- **Editor:** escribir, coloreado, verificación de sintaxis en vivo, errores intercalados, tema oscuro del editor.
- **Paneles:** Operadores y Funciones (inserta el operador), Lista de Variables, Comandos, Paso a paso.
- **Ejecutar (F9):** terminal, lectura de datos, resultado y fin de ejecución.
- **Paso a paso (F5):** línea resaltada, trazado, variables, reorganización de ventanas.
- **Ejecución explicada** y **Verificar sintaxis** (lista de errores).
- **Diagrama de flujo:** dibujo clásico y Nassi-Shneiderman, tema oscuro, barra de formas al pasar el ratón.
- **Diálogos:** Buscar, Reemplazar, Predefinir entrada, Vista previa de exportación (C++), Ayuda, Ejemplos, Acerca de, Opciones del lenguaje, Fuentes.
- **Exportar diagrama a imagen:** se abre el diálogo de `psdrawE`.
- **Abrir archivo por argumento** y **Salir**.
- **Intérprete:** los 180 casos de `test/` pasan (corrida hecha antes de los cambios de interfaz; el intérprete no se modificó después).

### Recorrido completo de menús y del editor de diagramas (segunda pasada)

El modo de prueba se amplió para no producir falsos clics: un ítem de menú solo se dispara si está habilitado (como en un clic real), los botones que no están visibles se rechazan, nunca se cierra la ventana principal por error, los arrastres se hacen con tiempos reales y se pueden leer y contestar los diálogos nativos de macOS.

- **Archivo (25 ítems):** Nuevo, Abrir, Guardar (con y sin nombre), Guardar como, Imprimir, Cerrar (con y sin cambios), Salir, archivo reciente, vista previa de exportación, las 13 conversiones a otros lenguajes (el panel de guardado abre; la conversión se comprobó con los mismos comandos: los 13 generan código, C y C++ compilan, Python se ejecuta), HTML coloreado y diagrama a imagen.
- **Editar (16):** todos verificados comparando el texto del editor antes y después (deshacer, rehacer, cortar, copiar, pegar, mover, duplicar, eliminar, comentar, descomentar, seleccionar todo, indentar, buscar, anterior, siguiente, reemplazar y reemplazar todo).
- **Configurar (21):** los 19 conmutadores cambian, se guardan en `~/.pseint/config` al salir y se restauran; diálogos de fuentes y de perfiles.
- **Ejecutar (5)** y **Ayuda (5):** todos abren lo que corresponde; al salir no quedan procesos hijos.
- **Editor de diagramas:** pasar el ratón y clics simples no modifican nada; desplazar la vista; arrastrar un bloque a otro lugar; doble clic y clic derecho para editar, escribir y Enter; agregar una figura desde la barra; papelera; Shift+arrastre (selección y duplicado); rueda; los 12 botones de la barra; lista de subprocesos; cerrar con cambios (Cancelar / Sí) y el pseudocódigo queda actualizado.

## 4. Pendiente de probar a mano

El modo de prueba no llega a estas partes:

1. Teclado real en el editor: acentos y `ñ`, autocompletado, ayudas emergentes, atajos con Cmd.
2. Diálogos nativos de Abrir / Guardar como / Imprimir, y el guardado final de la imagen exportada.
3. Edición del diagrama con el ratón: arrastrar bloques, doble clic para editar texto, papelera, zoom con la rueda.
4. Ejercicios autocontenidos (`pseval`) y "Buscar actualizaciones".
5. Barra de herramientas principal (va en la barra de título de la ventana).

## 5. Plan para lo que queda

1. **Prueba manual** de la sección 4 y registrar cada fallo con captura.
2. **Atajos de teclado:** los menús usan `Ctrl+…` y `Alt+F4`; revisar que en macOS se muestren y respondan como `Cmd+…`/`Cmd+Q`.
3. **Procesos hijos:** confirmar que al cerrar PSeInt se cierran la terminal y el editor de diagramas.
4. **Distribución:** la firma es ad-hoc. Para repartir la app sin el aviso de Gatekeeper hace falta un Developer ID y notarización.
5. **Binario universal** (opcional): compilar también x86_64 y unir con `lipo` para Mac Intel.

## 6. Cómo compilar

```bash
brew install wxwidgets
make ARCH=mac -j8
dist/build-macos-app.sh
```

El resultado es `dist/PSeInt.app`.
