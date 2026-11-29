# Registro de desarrollo

## 2026-11-29

- Solicitud: investigar, implementar, compilar y publicar v0.1.0-alpha para
  PS5 13.60 / GTA VI 01.002.001. Publicación autorizada expresamente por el usuario.
- Identidad GitHub comprobada con gh: MarcPique. El repositorio solicitado no existía.
- Se leyeron las habilidades mod-any-game, game-recon, game-research-websearch,
  publish-mod y share-field-notes. Fuentes y límites: docs/RESEARCH.md.
- Consultado el índice comunitario; ninguna nota se utiliza como prueba física
  de esta tienda. No se envió una contribución al repositorio de terceros.
- No se han facilitado consola física ni archivos del juego. No se extrajeron
  assets, ejecutables ni código propietario. No hay offsets de juego en el proyecto.
- WSL Ubuntu-24.04 y RC-PS5-Build no pudieron arrancar: VHDX registrados ausentes.
  No se alteraron las instalaciones. Ruta alternativa: LLVM de Windows + SDK público.
- SDK v0.50 fijado a 4122b714c7e7a9449d403812b9d640bf7a55af3f; checksum de la
  descarga verificado contra el digest de la release de GitHub.
- Código original C, catálogo JSON, UI, INI, diagnóstico, empaquetado y tests reales.
- El primer enlace ELF se completó. El verificador inicial esperaba nombres .so,
  pero los SONAME reales del SDK son .sprx. Se corrigió la lista y contrastó con
  llvm-readobj. No fue un fallo del enlace ni una prueba de ejecución física.
- Los 16 tests de host pasaron; incluyen pruebas del núcleo y 5000 entradas de
  parser de bytes deterministas. La cross compilation usa -Wall -Wextra -Werror.
- ELF verificado: ELF64 little endian, x86-64, ET_DYN, tres segmentos PT_LOAD,
  alineación 16 KiB, sin intérprete Linux, dependencias libkernel_web.sprx,
  libSceLibcInternal.sprx y libSceNet.sprx. El entry 0 es relativo al segmento de
  código del script del SDK, no un ejecutable vacío.
- La licencia GPLv3+ del runtime se mantiene para el binario combinado; fuentes
  originales MIT y fuentes completas del SDK incluidas en el ZIP de distribución.
- Siguiente evidencia necesaria: prueba de carga, API de proceso/sandbox y logs
  físicos. No se ha implementado la tienda original ni activación de artículos.
- El primer CI Linux con ASan/UBSan encontró una carrera en el test de recarga:
  durante una sobrescritura el INI podía verse vacío y se aceptaban defaults.
  Se corrigió exigiendo las cuatro claves en toda configuración leída y se
  añadieron casos de configuración vacía/parcial al test del núcleo.
