# HandBrake-Adw

Interfaz GTK4 + libadwaita para HandBrake en Linux, basada en el diseño de
`ESTILO PROPUESTO/HandBrake con libadwaita-project`. El motor (libhb) y toda la
lógica de ghb **no cambian**: los widgets conservan sus ids, tipos y señales;
solo se reorganizaron y se les dio estilo.

- Nombre: **HandBrake-Adw**
- Binario: **`ghb-adw`**
- App ID: `fr.handbrake.HandBrakeAdw`
- Requiere: GTK ≥ 4.14 y libadwaita ≥ 1.7

## Compilar y ejecutar

```bash
./configure --enable-gtk --launch-jobs=0 --launch
```

```bash
./build/gtk/src/ghb-adw
```

Tras cambiar solo la interfaz, basta con recompilarla:

```bash
ninja -C build/gtk
```

La configuración (preajustes, preferencias, cola) se guarda en la misma carpeta que
ghb (`~/.config/ghb`), así que ambos programas comparten preajustes.

## Qué cambió

| Fase | Pantalla del diseño | Cambio |
|---|---|---|
| 1 | Inicio / Convertir | `AdwApplication`, `AdwApplicationWindow`, pantalla de inicio (Añadir videos / Carpeta / Disco), editor con vista previa y panel lateral (`AdwOverlaySplitView` + `AdwNavigationView`), menú principal en la barra de título, avisos con `AdwToast`, tema claro/oscuro con `AdwStyleManager` |
| 2 | Ajustes de video / Menú de codificador | Página Video en filas (codificador, fps, calidad RF/tasa de bits, preset de velocidad, tune, perfil, nivel, opciones extra) |
| 3 | Dimensiones | Tarjeta origen → salida, grupos Resolución, Pantalla, Orientación, Recorte y Bordes |
| 4 | Filtros de video | Grupos Entrelazado, Limpieza y Color |
| 5 | Ajustes de audio | Lista de pistas + editor de la pista seleccionada integrado (antes era un diálogo). Lo mismo para Subtítulos |
| 6 | Varios clips | Lista de clips a la izquierda cuando la fuente tiene varios títulos/archivos. Selector «Todos los clips / Solo este»: en «Todos», los ajustes se aplican a todos los clips y el botón «Convertir N clips» los pone todos en la cola y empieza (igual que «Añadir todo» con ajustes sincronizados); en «Solo este», cada clip conserva sus ajustes y Convertir / A la cola actúan solo sobre el seleccionado |
| 7 | Conversión en curso | «Convertir» / «Parar», pausa visible solo al codificar, botón Cola en la barra inferior con el progreso |
| 8 | Vista previa y recorte | Reproductor de video (GTK + GStreamer; decodifica con FFmpeg vía gst-libav) con botón ▶ central. Barra de recorte con miniaturas, nombres de capítulos y asas: en modo Capítulos las asas se ajustan a los capítulos; en Segundos/Fotogramas son libres. «Fragmento … a … (…)», «Usar todo» y «Ajuste preciso» (los campos numéricos originales). Si GStreamer no puede abrir la fuente (discos), se muestran las vistas previas de libhb |

Diseño adaptable (puntos de corte de `AdwBreakpoint`):

- Más de 1080 px: lista de clips fija a la izquierda (con «Añadir» del mismo ancho) y panel de ajustes a la derecha.
- 861–1080 px: la lista de clips se pliega; se abre con el botón ▥ de la barra superior.
- 521–860 px: también se pliega el panel de ajustes (botón a la derecha de la barra superior; se cierra con la flecha ‹ «Volver al video» o con Esc).
- 520 px o menos: además se oculta la etiqueta «Cuando termine». La fila del rango baja sus controles a una segunda línea cuando no caben.

Otros detalles:

- Dimensiones: tarjeta «Original → Salida» con el interruptor «Cambiar dimensiones». Desactivado (por defecto), la salida conserva la resolución, el aspecto de píxel, el encuadre y la orientación del original, también al cambiar de preajuste (sin límite de resolución, anamórfico automático, sin recorte, sin bordes, sin rotar ni voltear). Activado, aparecen el preajuste y todas las opciones de resolución, recorte y bordes. La posición se recuerda (preferencia `AdwChangeDimensions`).

- Sin sonidos al importar: el reproductor está silenciado salvo cuando se pulsa ▶, y la «campana de error» de GTK está desactivada. El único aviso sonoro es la notificación de fin de conversión (Preferencias → notificar al terminar).

- Lista de clips con botón ⊗ en cada clip: lo quita de la lista y de «Convertir N clips» / «A la cola» (el resultado del escaneo no cambia; al volver a abrir la fuente reaparece).
- La lista de clips tiene su propia barra superior con «Añadir» a todo su ancho; el nombre del video va completo (en varias líneas si hace falta) y centrado sobre el video.

- La vista previa se encoge en ventanas bajas para que la barra inferior no se corte.
- Sin botón de «ventana de vista previa» en la barra superior (el reproductor la sustituye); sigue en el menú ☰ → Ver.

- Botones de convertir apilados: «Convertir» a todo el ancho y debajo «A la cola» (un solo botón dividido con su menú).
- El botón de la cola muestra el número de trabajos pendientes en el texto («Cola 3»).

- Cada fila de «Contenido» muestra un resumen corto (p. ej. «H.264 (x264), 30 FPS»).
- El selector de preajuste está al inicio de la página Dimensiones (categoría arriba, nombre debajo).
- Filtros se abre desde la página Video (con su resumen), no desde «Contenido».
- Los títulos de fila reutilizan las traducciones existentes (se les quitan los «:» al cargar).
- Traducciones al español añadidas en `po/es.po` para los textos nuevos.
- Las ventanas secundarias (Cola, Preajustes, Registro, Preferencias, Vista previa) son las originales de ghb, ahora con el estilo de libadwaita.

## Archivos principales tocados

- `src/adw-preview.c`, `src/ghb-trim-bar.c`: reproductor y barra de recorte.
- `src/ui/ghb.ui`: nueva estructura de la ventana principal y de cada página.
- `src/ui/custom.css`: estilos de HandBrake-Adw (al final del archivo).
- `src/application.c`: AdwApplication, menú del botón Disco, limpieza de títulos de fila, tamaño inicial.
- `src/callbacks.c`: cambio inicio ↔ editor, avisos, resúmenes por sección, lista de clips.
- `src/audiohandler.c`, `src/subtitlehandler.c`: edición de pistas integrada.
- `src/queuehandler.c`, `src/presets.c`, `src/ghb-button.c`, `src/color-scheme.c`.
- `meson.build`, `src/meson.build`, `data/`, `icons/meson.build`: nombre, binario y dependencias.

## Codificación por hardware AMD/Intel (VAAPI)

VAAPI viene activado por defecto en Linux (`make/configure.py`: `--enable-vaapi` es el
valor por defecto en Linux/FreeBSD). Encoders: H.264, H.265, AV1, VP8 y VP9 (vaapi),
con los drivers libres de Mesa (radeonsi, AMD) o Intel (iHD/i965); no requiere AMF.

- FFmpeg interno compilado con `--enable-vaapi --disable-xlib` (solo DRM, sin X11).
- `gtk/meson.build`: opción `vaapi` → enlaza `libva` y `libva-drm`.
- `presets.c`: `vaapi_` cuenta como encoder por hardware (oculta preajustes oficiales
  si el encoder no está disponible).
- `libhb/vaapi_common.c`: el aviso "sin dispositivo VAAPI" se registra una sola vez.
- AppImage: lleva `libva` y busca los drivers del sistema vía `LIBVA_DRIVERS_PATH`
  (rutas de Arch, Fedora/openSUSE y Debian/Ubuntu).

Los encoders solo aparecen si el driver soporta codificación (`vainfo` debe listar
`VAEntrypointEncSlice`). El driver VAAPI de NVIDIA solo decodifica; ahí se usa NVENC.
En Windows no existe VAAPI: AMD usa AMF (incluido en el driver), Intel QSV y NVIDIA NVENC.

## AppImage

`gtk/appimage/build-appimage.sh` compila, instala en `build/appimage/AppDir` y genera
`dist/HandBrake-Adw-x86_64.AppImage` (~100 MB). Incluye GTK4, libadwaita, GStreamer con
los plugins del reproductor (libav, matroska, mp4, parsers H.264/H.265…), traducciones,
esquemas GSettings y el tema de iconos Adwaita. Usa del sistema: glibc, Mesa/EGL/Vulkan
(y los drivers de NVENC/QSV/VCN), X11/xcb, fontconfig/freetype y ALSA.

El runtime type2 se extrae de un AppImage existente (`RUNTIME_FROM`, por defecto
`~/.local/bin/PatchyLinux.AppImage`) o se pasa como primer argumento.

Al abrirse, el AppImage instala `~/.local/share/applications/fr.handbrake.HandBrakeAdw.desktop`
y su icono (para que GNOME/KDE muestren el logo en el dock); se actualiza si el AppImage
cambia de ruta. Se desactiva con `HANDBRAKE_ADW_NO_INTEGRATE=1`.

Limitación: al compilarse en Arch requiere **glibc ≥ 2.44**. Para distros más antiguas
hay que compilar dentro de un contenedor con una distro base más vieja (o usar Flatpak).

## Pendiente / ideas

- Cola integrada en la ventana principal como hoja inferior (el diseño «Conversión en curso»); hoy abre la ventana de cola original.
- Interruptores (`GtkSwitch`) en lugar de casillas: requiere añadir soporte de `GtkSwitch` en `settings.c`.
- Iconos simbólicos propios para no depender del tema de iconos del sistema.
