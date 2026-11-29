# Objetivo siguiente: tienda dentro del juego

El usuario ha fijado como objetivo abrir la tienda del menú de pausa y mostrar
packs a £0, con prueba física por su parte. Se mantiene el alcance original:
modo de demostración explícito y acceso únicamente a contenido autorizado,
sin falsificar licencias ni conceder extras comerciales no adquiridos.

**La alpha v0.1.0 no implementa esa integración. Este documento y el inspector
local no cambian el comportamiento de su ELF publicado.**

## Evidencia nueva

Se consultó [OnlyMoisties/gta6-native-db](https://github.com/OnlyMoisties/gta6-native-db)
en el commit `82a6c32c5fa9bb39e67dfa47c2b1237f1292a91b` (2026-11-29).
La base contiene referencias de catálogo e inventario, pero los candidatos de
tienda se califican como probables. No se ha identificado una llamada confirmada
que abra la tienda de packs del menú de pausa. Una función de ofertas de las
tiendas del mundo puede ser distinta de la pantalla de extras comerciales.
No se reutilizan código, wrappers ni tablas de ese repositorio sin una licencia
verificada; el proyecto solo documenta la existencia y los límites de esa pista.

[Leonida Forge](https://github.com/leonidaforge/leonida-forge) es otra herramienta
pública de investigación de formatos. Su capacidad de inspección de archivos no
constituye por sí misma una API de apertura de tienda ni una integración probada.

## Inspector local preparado

`tools/inspect_game.py` trabaja sobre un volcado local de la copia del usuario:

```sh
python tools/inspect_game.py --game-root "RUTA_LOCAL_DEL_JUEGO" --output work/game-inspection.json
```

Exige `sce_sys/param.json` con PPSA38500 / 01.002.001 y un `eboot.bin` ELF64 x86-64
sin contenedor. Si el usuario ya dispone de un ELF separado de su copia, puede
indicar `--elf RUTA_ELF`. La herramienta no descifra ni extrae ejecutables.

Lee identidad y SHA-256, verifica los segmentos de carga y localiza una lista
fija de marcadores de investigación en ASCII/UTF-16. No exporta bytes de código,
cadenas circundantes, recursos, rutas personales ni claves. No modifica el juego,
no invoca funciones y no propone offsets de parche. Los informes quedan en `work/`,
fuera de la publicación; el programa rechaza escribir dentro del directorio del
juego o sobrescribir un archivo existente.

Los tests usan ejecutables sintéticos. No demuestran que se haya inspeccionado
un GTA VI real. La presencia de una palabra no identifica una función. Los
conteos son coincidencias de codificación, que pueden solaparse: UTF-16 LE/BE
puede producir candidatos separados por un byte en un área rodeada de ceros.
El informe conserva esta ambigüedad en vez de elegir una dirección supuesta.

## Datos pendientes para el siguiente paso

1. Qué ocurre en Pausa → Tienda sin Internet: error exacto, lista vacía o fichas
   ya visibles. Esto permite distinguir el fallo de entrada de un fallo de carga.
2. Ruta local del volcado propio, si existe; no subirlo a GitHub ni enviarlo como
   adjunto. Si solo hay consola, usar primero el diagnóstico de la alpha y sus
   logs para decidir una captura adicional concreta.

El siguiente ELF que anuncie abrir la tienda deberá incluir una ruta derivada
de evidencia de 01.002.001, comprobaciones previas del código, parada/restauración
y logs que distingan intento, resultado observado y confirmación del usuario.
No se construirá una supuesta integración ejecutando direcciones probables.
