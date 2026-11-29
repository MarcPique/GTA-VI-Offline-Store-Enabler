# Prueba física del catálogo — v0.1.1-diagnostic

**Este ELF es un diagnóstico: no abre la tienda ni activa packs.** Observa el
estado de un objeto de catálogo mientras el usuario entra manualmente en
Pausa → Tienda. La integración y los precios dentro del juego siguen pendientes.
No se ha ejecutado todavía en una PS5 física.

Perfil exclusivo: firmware 13.60, Title ID `PPSA38500`, juego `01.002.001`.
Los metadatos del PKG local confirman esa identidad; el diagnóstico vuelve a
comprobar los metadatos montados del juego que está ejecutándose.

## Cómo probar

1. Extrae el ZIP. Carga `ps5_autoloader/GTA-VI-Store-Probe-01.002.001.elf` con el
   mismo cargador ELF que utilizas en tu consola. Puedes ponerlo en la carpeta
   de payloads de WK Autoloader y seleccionarlo. No sustituye el ELF del catálogo
   web. Para esta prueba basta cargar únicamente el diagnóstico.
2. Abre GTA VI y llega al modo historia. Con el juego ya abierto, inicia el
   diagnóstico y vuelve al juego. No necesita conexión a Internet ni un servidor
   de GitHub. Toma una muestra aproximadamente cada dos segundos, durante unos
   cuatro minutos. El tiempo real puede aumentar por las operaciones del sistema.
3. Entra manualmente en **Pausa → Tienda**. Espera unos 15 segundos en el resultado,
   anota el texto exacto que aparece y sal de ese menú. Si puedes, repítelo una vez
   dentro del intervalo de captura.
4. Después del intervalo, recupera el archivo
   `/data/gta-vi-offline-store/store-probe.jsonl` mediante tu acceso habitual a
   archivos de la consola. Envía ese registro junto con el mensaje de pantalla
   y una descripción breve de qué pulsaste. No hacen falta credenciales PSN,
   licencias, partidas ni archivos del juego.

El registro se añade al final en cada ejecución. Se rechaza un registro previo
de más de 2 MiB. Conserva o renombra el anterior antes de repetir si alcanza ese
límite. Para detener la captura antes de tiempo, crea el archivo vacío
`/data/gta-vi-offline-store/STOP_PROBE`; se comprueba entre muestras. Retíralo antes
de una nueva prueba. No se activa automáticamente al iniciar la consola.

## Qué observa

Primero exige firmware, proceso y metadatos exactos. Después obtiene la base del
módulo principal con el SDK público y compara SHA-256 de tres regiones de código
de 64 bytes con el perfil derivado del ELF local. El perfil distribuido contiene
solo huellas y direcciones relativas; no contiene instrucciones del juego.

Si las tres huellas coinciden, lee dos punteros del catálogo. Antes de leer los
campos de estado exige la tabla virtual esperada y, al terminar, vuelve a
comprobar el puntero y la tabla. Descarta los valores si el objeto cambió durante
la muestra. Los campos `request_raw`, `secondary_raw` y `phase_raw` son números
sin interpretar: **no indican por sí solos éxito, compra ni propiedad de packs**.
Solo deben interpretarse cuando `result` sea `sampled`.

Los nombres de resultado distinguen perfil distinto, módulo no disponible,
catálogo no creado, error de lectura y objeto inestable. No se guarda un volcado
de memoria, direcciones absolutas, datos de cuenta ni una lista de derechos.

No hay escritura en memoria del juego, parches, hooks, invocaciones de natives,
compras ni cambios de licencias. El SDK ejecuta su inicialización habitual del
payload; esta prueba no valida por sí sola el cargador ni su entorno. El código
propio escribe únicamente su registro y usa un puerto de loopback reservado
(`47997`) como bloqueo contra duplicados, sin escuchar conexiones de red.

Cada lectura se divide en fragmentos contenidos en una página de 4 KiB. Esto
evita que una llamada a la rutina de copia del SDK atraviese límites de página.
Las comprobaciones de puntero y doble lectura reducen carreras de destrucción
del objeto, pero no suspenden el juego ni ofrecen una instantánea atómica.

## Compilar y comprobar

Con el SDK público v0.50 y LLVM instalados:

```sh
python3 tools/build.py --target host --cc clang-18 --sanitize
python3 -m unittest discover -s tests -v
python3 tools/fetch_sdk.py
python3 tools/build_probe.py --sdk build/sdk/ps5-payload-sdk --cc clang-18 --ld ld.lld-18
python3 tools/verify_elf.py build/GTA-VI-Store-Probe-01.002.001.elf > build/probe-elf-report.json
python3 tools/package_probe.py
```

El empaquetado exige también `build/test-results.txt`, obtenido al guardar la
salida de los tests. El ZIP incluye fuentes, perfil, evidencia de compilación y
el código fuente completo del SDK fijado. El binario enlazado se distribuye bajo
GPL-3.0-or-later; el código original conserva MIT. Véase
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md).

Los tests usan memoria sintética y comparan el SHA-256 con Python `hashlib`;
no ejecutan ni incluyen código propietario. Verifican división de lecturas,
rechazo del perfil y comportamiento ante errores y cambios del objeto. El ELF
se comprueba estructuralmente. **Ninguna de esas pruebas confirma su ejecución
en PS5 ni la correspondencia del objeto de catálogo con la pantalla de tienda.**
