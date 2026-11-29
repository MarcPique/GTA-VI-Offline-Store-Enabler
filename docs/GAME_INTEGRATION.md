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

## Paquete local identificado y análisis iniciado

El usuario indicó un paquete disponible en su PC. Se localizaron y leyeron sus
metadatos sin alterar el original: confirman `PPSA38500`, `01.002.001` y el
Content ID `EP1004-PPSA38500_00-GRANDTHEFTAUTO00`. Esto verifica la identidad de
los metadatos del paquete local, no la versión ejecutada físicamente en consola.

El contenedor FIH observado utiliza un PFS sin cifrar. Se usó la release oficial
[pkg-to-anyps5 v0.2.5](https://github.com/awake-devel/pkg-to-anyps5/releases/tag/v0.2.5),
verificada mediante su SHA-256, para obtener únicamente los ejecutables y cuatro
archivos seleccionados para investigación. La herramienta rechaza PFS y segmentos
SELF cifrados. No se descifró contenido ni se alteraron licencias. Todas las copias,
archivos extraídos y salidas de ingeniería inversa permanecen en trabajo privado,
fuera del repositorio y de los paquetes de distribución.

El ELF desempaquetado de análisis mide 195 234 072 bytes y tiene SHA-256
`b7127e0e71ee99ee9b12367d9bfb2e4f0d8b366d7d718b22eaddcf091dfea65a`.
Esta huella corresponde al artefacto de análisis generado por la herramienta;
no es la huella del PKG original ni una firma que identifique por sí sola un
proceso en ejecución después de las relocaciones.

Con Ghidra 12.2 y análisis estático dirigido se observó una ruta de solicitud
de catálogo con respuestas de productos y una ruta separada de consulta de
derechos. Es una pista del servicio de catálogo de plataforma; **todavía no se
ha demostrado que sea un punto de entrada seguro de Pausa → Tienda**. No se ha
inyectado código ni se ha llamado a esas funciones en una consola. No se publican
los ejecutables ni las salidas de descompilación.

Se siguieron referencias del propietario hasta una inicialización de catálogo
desde el sistema de scripts. Esto no demuestra que dicha inicialización abra
la pantalla: puede limitarse a preparar un servicio. Se identificaron tres
campos de estado sin asignarles todavía significados de éxito o disponibilidad.

El siguiente paso requiere relacionar esos estados con lo que aparece al entrar
manualmente en Pausa → Tienda. Se ha preparado el
[diagnóstico específico de consola](STORE_PROBE.md), que exige tres huellas de
código antes de leer los campos. Su perfil contiene hashes y direcciones
relativas derivadas del análisis, sin bytes propietarios. No invoca funciones
del juego ni altera estados de sesión o derechos. Ya no falta localizar el
paquete de esta compilación; falta esa observación física.

El siguiente ELF que anuncie abrir la tienda deberá incluir una ruta derivada
de evidencia de 01.002.001, comprobaciones previas del código, parada/restauración
y logs que distingan intento, resultado observado y confirmación del usuario.
No se construirá una supuesta integración ejecutando direcciones probables.
