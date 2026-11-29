# Validación de la alpha

## Diagnóstico separado v0.1.1

El diagnóstico descrito en [STORE_PROBE.md](STORE_PROBE.md) tiene un núcleo
independiente probado con memoria sintética. Los 24 tests de host pasan en
Windows: los 22 anteriores y dos suites nuevas, que incluyen 15 comparaciones
SHA-256 con hashlib y los casos de memoria indicados en sus fuentes.

El ELF de diagnóstico compila con LLVM 23.1.2 y el SDK público v0.50. Tanto el
verificador del proyecto como `llvm-readobj` confirman formato, segmentos,
alineación y dependencias previstas. Las tres regiones del perfil se revisaron
sobre el ELF privado y no contienen destinos de relocación dinámica. No se
incluyen bytes del juego en tests ni distribución. La correspondencia entre
esos estados y la pantalla de Tienda sigue pendiente de una prueba en consola.

El paquete separado incluye `verification/probe-build-info.json`,
`verification/probe-elf-report.json` y `verification/test-results.txt`.

## Continuación anterior

Continuación del desarrollo: se añadieron seis tests sintéticos del inspector
local de ELF, con 22 tests de host superados en total. Este inspector no añade
apertura de tienda ni altera el comportamiento del ELF v0.1.0 publicado.

## Resultado local

Host: Windows x64, LLVM clang 23.1.2 y SDK público PS5 v0.50.
Los 16 tests de `tests/test_store.py` pasan; el test del núcleo C incluye
5000 entradas arbitrarias deterministas para el parser y casos de UTF-8,
surrogates, claves duplicadas, límites, configuración y versión exacta.

Pruebas de integración: HTTP y catálogo real del proyecto, lectura fragmentada,
rechazo de métodos de escritura y rutas de disco, catálogo corrupto y recuperación,
parada por configuración y marcadores, configuración persistente y guardia
contra duplicados incluso usando otro directorio de datos.

El primer CI Linux detectó la aceptación de un INI momentáneamente vacío;
la corrección exige las cuatro claves y añade casos vacíos/parciales al núcleo.
La prueba se volvió a ejecutar localmente después de la corrección.

ELF enlazado sin errores con `-Wall -Wextra -Werror`, inspeccionado mediante
`tools/verify_elf.py` y `llvm-readobj`: ELF64, x86-64, ET_DYN, alineación 16384,
tres segmentos de carga, sin intérprete Linux y solo las tres dependencias
`.sprx` previstas. Estas herramientas inspeccionan el archivo, no lo ejecutan.

La UI se renderizó con Chrome headless contra el servidor C nativo y se verificó
la aparición de 28 tarjetas y del aviso de demo. Se comprobó la sintaxis del JS
con Node. La captura siguiente corresponde al **PC**, no a una PS5:

![Vista previa en PC del catálogo, sin integración con el juego](host-preview.png)

## CI y evidencia del paquete

[GitHub Actions](https://github.com/MarcPique/GTA-VI-Offline-Store-Enabler/actions/workflows/build.yml)
ejecuta el host Linux con ASan/UBSan, los mismos tests, descarga verificada del SDK,
cross compilation y empaquetado. Cada ejecución muestra su propio resultado;
consultar el commit asociado a la release.

El ZIP incluye `verification/test-results.txt`, `verification/elf-report.json`
y `verification/build-info.json`. El build-info identifica el compilador, SDK y
SHA-256 del ELF del paquete. No se afirma igualdad binaria entre LLVM 18 de CI y
LLVM 23 local. Los dos resultados son compilaciones independientes del mismo código.

`tools/package.py` verifica cada entrada con `INTEGRITY.json`. `tools/audit.py`
revisa el árbol publicado y ZIP para patrones de credenciales y extensiones de
archivos propietarios. Esta revisión automatizada no sustituye la procedencia
documentada: no se introdujeron archivos del juego en el proyecto.

## Sin verificar

No se ejecutó el ELF en PS5. No se probó el ABI de procesos en 13.60, la lectura
del sandbox del juego, WK Autoloader, coexistencia con VI-Patch/etaHEN/Americas,
entrada en la tienda original ni activación de contenido autorizado. El software
no tiene implementadas esas dos últimas funciones. El perfil 01.002.002 no se admite.
