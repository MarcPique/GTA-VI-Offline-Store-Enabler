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

## Continuación: objetivo de integración en el juego

- El usuario solicita abrir la tienda dentro de GTA VI y mostrar los packs a £0;
  se mantiene el modo demo y la prohibición original de modificar licencias.
- Se revisó una nueva base pública de natives del build objetivo. Sus referencias
  a ofertas de tienda son probables y no prueban cómo abrir el menú de packs.
  No se copió código ni tablas al proyecto. Referencia y commit en GAME_INTEGRATION.md.
- Se preparó un inspector privado de ELF/metadatos de la copia local del usuario,
  sin modificación, descifrado ni exportación de código. Sus tests son sintéticos.
- Se solicitó el comportamiento exacto de Pausa → Tienda sin Internet y si existe
  un volcado propio en este PC. Aún no hay un ELF que abra la tienda para anunciar
  como listo. La v0.1.0 publicada sigue siendo el catálogo independiente.
- Los seis tests sintéticos del inspector pasaron, y también los 16 tests
  originales: 22 tests de host superados. La ambigüedad de codificación UTF-16
  LE/BE se conserva explícitamente en el informe, sin adivinar direcciones.

## Paquete local aportado por el usuario

- Se localizó el PKG indicado por el usuario. Sus metadatos confirman PPSA38500 /
  01.002.001. El bloqueo anterior por falta del ejecutable queda resuelto.
- El lector público pkg-to-anyps5 v0.2.5 confirmó un PFS sin cifrar y obtuvo
  tres ejecutables y cuatro archivos seleccionados para análisis privado.
  No se modificó el paquete, no se descifró contenido y no se distribuyen copias.
- El inspector preparado se ejecutó sobre el ELF real obtenido; la identidad
  deriva de metadatos locales y aún no de una observación de consola.
- Ghidra 12.2 importó el ELF a base cero. Se analizaron referencias y límites de
  funciones de su tabla de unwind. Se distinguieron solicitudes de catálogo y
  derechos de acceso; esto aún no identifica la apertura de la pantalla del juego.
- Fuentes, huella del artefacto de análisis y límites en GAME_INTEGRATION.md.
  El diario técnico detallado y toda descompilación quedan fuera del repositorio.

## v0.1.1: diagnóstico específico de consola

- El seguimiento estático llegó al objeto de catálogo y su inicialización desde
  scripts, sin identificar todavía una entrada segura de apertura de Tienda.
- Se implementó un ELF separado de solo lectura con comprobaciones de metadatos,
  firmware y tres huellas de código antes de cada muestra. Los estados numéricos
  se registran sin presentarlos como éxito ni derechos de contenido.
- Las lecturas se dividen por página de 4 KiB; el objeto se comprueba antes y
  después de leer. No se suspende el proceso ni se promete una lectura atómica.
- El SHA-256 se contrastó con hashlib en 15 tamaños, incluidos límites de relleno
  y un millón de bytes. Memoria sintética cubre versiones de perfil distintas,
  errores de lectura, punteros inválidos, tabla distinta y objeto que cambia.
- Pasaron los 24 tests en Windows. El ELF PS5 compila con warnings como errores
  y pasa el verificador propio y LLVM. No se ha ejecutado todavía en consola.
- Se verificaron de nuevo los tres hashes sobre el artefacto privado y la ausencia
  de relocaciones dinámicas en esas regiones. Ningún archivo propietario se publica.
