# Nota técnica local: catálogo PS5 independiente

Estado: in-progress. Agente: Codex (GPT-6). Fecha: 2026-11-29.
Objetivo: GTA VI PPSA38500 / 01.002.001, PS5 13.60.

## Entorno

SDK público v0.50, commit 4122b714c7e7a9449d403812b9d640bf7a55af3f;
LLVM de Windows. Fuentes y versiones de referencia en RESEARCH.md.
Las distribuciones WSL registradas no arrancaban por discos VHDX ausentes.
Se compiló directamente con clang x86_64-sie-ps5 y ld.lld usando el script del SDK.

## Hallazgos

El SDK público contempla FW 13.60. WK Autoloader documenta un elfldr local y una
disposición simple de autoload; no se debe presuponer envío directo a un puerto
de red abierto. VI-Patch identifica el juego/versión, pero no proporciona un
contrato de tienda utilizado por este proyecto. No se ha estudiado el ejecutable
del juego ni se han demostrado funciones internas de su tienda.

El catálogo de referencia se puede implementar sin tocar la memoria del juego.
La disponibilidad de contenido y el derecho de acceso son estados distintos.
Un catálogo offline no puede transformar una afirmación del JSON en una licencia.

## Verificación

Pruebas nativas de parser, catálogo, configuración, exclusión y servidor; ELF
compilado e inspeccionado. Sin oracle físico. Las fixtures de versión son
sintéticas y se identifican como tales. No se activó contenido del juego.

## Gotchas

1. Los SONAME reales del SDK terminan en .sprx; la extensión de los archivos stub
   en disco puede ser .so. Comprobar DT_NEEDED del resultado.
2. Entry 0 del ELF PIE es relativo y coincide con el código de inicio del SDK.
   No se debe rechazar solo por ser cero; comprobar su segmento ejecutable.
3. MIT para el código propio no elimina GPLv3+ del runtime enlazado. Incluir
   licencia y fuentes correspondientes de la dependencia con el binario combinado.
4. Metadatos de una instalación no prueban la versión ejecutada. Incluso los
   metadatos montados requieren contrastarse con el proceso y después con hardware.

Esta nota queda en el proyecto del usuario. No se abrió un PR a la base de
conocimiento de terceros, que no forma parte de la publicación solicitada.
