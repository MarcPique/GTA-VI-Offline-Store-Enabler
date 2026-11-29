# Changelog

## En desarrollo

- Investigación de integración con la tienda real, todavía sin función de
  apertura ni cambio de precios dentro del juego.
- Inspector local de ELF/metadatos de la copia del usuario, de solo lectura,
  con seis tests sintéticos adicionales. No modifica el ELF v0.1.0 publicado.

## v0.1.0-alpha — 2026-11-29

- Primer ELF real del catálogo independiente y diagnóstico para el perfil
  PPSA38500 / 01.002.001; objetivo de firmware 13.60.
- 28 fichas, búsqueda, filtros, modo demo £0 claramente identificado.
- Parser JSON acotado, validación del catálogo, INI persistente, recarga y parada.
- Protección contra instancias duplicadas, logs y diagnóstico PS5 sin hooks del juego.
- Scripts de compilación y empaquetado, fuentes originales MIT, avisos GPL del SDK.
- Tests automáticos nativos y GitHub Actions con sanitizadores y cross compilation.
- Limitación explícita: sin activación de contenido, sin tienda del menú de pausa,
  sin escaneo de licencias y sin prueba física en consola.
