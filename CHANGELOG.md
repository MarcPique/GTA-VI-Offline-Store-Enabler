# Changelog

## v0.1.1-diagnostic — 2026-11-29

- ELF separado que observa el estado del catálogo durante una prueba manual
  de Pausa → Tienda. No abre la pantalla, no activa packs y no cambia precios.
- Perfil derivado del ejecutable local 01.002.001: huellas SHA-256 sin código
  propietario; guardas de firmware, metadatos, código, punteros y tipo del objeto.
- Lecturas divididas por página, parada por marcador, límite de unos cuatro
  minutos y registro acotado de valores de estado sin datos de cuenta.
- Tests de memoria sintética y SHA-256 contrastado con Python hashlib.
- Ejecución física en consola pendiente. La release v0.1.0-alpha no se modifica.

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
