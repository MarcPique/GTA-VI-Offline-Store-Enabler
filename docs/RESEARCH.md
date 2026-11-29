# Investigación técnica — 2026-11-29

Las fuentes siguientes justifican decisiones concretas. Ninguna equivale a una
prueba del payload de este repositorio sobre una PS5 física.

## SDK y cargadores

1. [ps5-payload-dev/sdk v0.50](https://github.com/ps5-payload-dev/sdk/tree/4122b714c7e7a9449d403812b9d640bf7a55af3f).
   Fuente primaria: README, crt, wrappers Windows, script de enlace y LICENSE.
   Se descargó el SDK público de su release, verificando el digest publicado
   por GitHub. El código de inicialización incluye el caso FW `0x13600000`.
   Esto indica que el SDK contempla ese firmware, no que esta aplicación haya
   arrancado físicamente. `kernel_get_fw_version` procede del SDK y su resultado
   se muestra raw. No se inventó un offset de firmware.
2. [WK Autoloader](https://github.com/itsPLK/ps5-webkit-autoloader/tree/89b4f5fa0867ac25124ff424f3e78091a2305882).
   Fuente primaria: README. Documenta FW hasta 13.60, carpeta `ps5_autoloader`,
   prioridad USB sobre `/data`, una línea por ELF en `autoload.txt`, Payload
   Manager como alternativa y el elfldr integrado restringido a localhost.
   Release observada: v0.8.4. No se copió su código GPL ni su instalador.
3. [etaHEN](https://github.com/etaHEN/etaHEN/tree/dafa13b562ddb137a4b4a97b9aaa287c0c57cc9c).
   Fuente primaria: README/licencia GPLv3. Documenta herramientas, plugins,
   logs, configuración y Klog opcional. Su existencia no prueba que cualquier
   build sea compatible con 13.60. Este servicio no enlaza su SDK ni necesita
   sus funciones de gestión de derechos. No se instala ni modifica etaHEN.

## Identidad de GTA VI e integración

4. [VI-Patch](https://github.com/ZiZc3/VI-Patch/tree/5d3a128cacc9bbd4c5991434a594332a4b8749ee).
   Fuente primaria comunitaria: README y fuentes publicadas. Identifica
   `PPSA38500` / `01.002.001`; describe parches gráficos, clima y otras opciones.
   [Colección de Eizovoid](https://github.com/Eizovoid/gta-vi-ps5-patches)
   corrobora ese perfil. No es una identificación de todos los SKU/regiones.
   No se copió código de VI-Patch: no se asumió una licencia de reutilización
   por el mero hecho de poder leer el repositorio. No se aprovecharon sus offsets.
   No se encontró en las fuentes consultadas una API de tienda offline que
   sirviese como contrato verificable. Coexistencia pendiente de prueba física.
5. Americas Mod Menu: búsquedas por el nombre y `GTA6Menu` no localizaron una
   fuente primaria verificable con API y licencia reutilizable para este trabajo.
   El candidato [EddieTLOU/gta6menu](https://github.com/EddieTLOU/gta6menu) estaba
   vacío cuando se consultó mediante la API. Esto **no demuestra** que no exista
   código en otro lugar. Se encontraron informes de terceros sobre binarios,
   pero no se descargaron reuploads ni se usaron como base técnica.
6. [ABI comunitario de aplicación](https://github.com/PSBrew/kstuff-lite-ppr/blob/main/ps5-kstuff-ldr/src/shellui_patch.c).
   Fuente de la declaración de `sceKernelGetAppInfo` y la disposición pública
   de sus campos. Se declaró el ABI para una lectura de diagnóstico; no se
   copió la implementación de patching. Su ABI y los permisos de sysctl requieren
   prueba física; una discrepancia se informa como fallo de observación.
7. [PS5LM, historial de cambios](https://github.com/cobanov/PS5LM/blob/main/CHANGELOG.md)
   y [ProsperoStore, plan técnico](https://github.com/darkxex/ProsperoStore/blob/main/PLAN.md)
   documentan sandboxes `/mnt/sandbox/<TITLEID>_<slot>` y metadatos de aplicación.
   El proyecto intenta leer el param de un único app0 montado; no presume que
   el sandbox siempre sea accesible. No se copian recursos de esos proyectos.

## Catálogo, ofertas y autorización

8. [Rockstar Support: plataformas, ediciones y versiones](https://support.rockstargames.com/articles/4QfG4FmZCf5W1gS8jy4UVT/grand-theft-auto-vi-platform-editions-and-versions).
   Fuente oficial primaria para Vintage Vice City Pack, ampliación Ultimate y
   componentes del pack de reserva. La promoción de compra antes del 20 de
   noviembre es histórica: no se marca como una oferta vigente al 29 de noviembre.
9. [Rockstar: ediciones](https://www.rockstargames.com/VI/editions).
   Fuente oficial para los nombres de la colección Ultimate. Se observó una
   diferencia: Support denomina un extra PTT Youngin$ Compound y la página
   de ediciones lo muestra como Illegal Goods Store. Se deja la discrepancia
   documentada; no se inventa un content ID que los equipare.
10. [Rockstar: GTA+ en VI](https://www.rockstargames.com/VI/gta-plus).
    Fuente oficial para vehículo/garaje y ventajas de ventas, transporte y
    descuentos. Sus condiciones exigen membresía activa e Internet para acceder
    y reclamar beneficios. Mostrar una referencia offline no elimina ese requisito.

Se usa una **instantánea fechada** de 27 fichas oficiales más un ejemplo original.
No se tiene acceso a la consola para inventariar packs activos, ni a PSN/Rockstar
para consultar derechos. No se afirma que un pack esté instalado o autorizado.
El funcionamiento interno del menú de pausa no se ha podido reconstruir: no se
facilitaron el ejecutable, metadatos de ejecución ni un entorno de depuración.
La ruta viable fue construir la UI alternativa independiente. La activación real
de artículos autorizados y la UI dentro del juego permanecen pendientes.

## Consultas y credibilidad

Consultas utilizadas: `PS5 Payload SDK github`, `etaHEN WK Autoloader PS5 13.60`,
`"GTA VI" "01.002.001" "PPSA38500"`, `"VI-Patch" GTA github`,
`"Americas Mod Menu" github`, `"Americas" "GTA VI" "github.com"`,
`GTA VI official packs Vintage Vice City Ultimate Edition GTA+ Rockstar`,
`site:github.com PS5 "param.json" "/mnt/sandbox/" "contentVersion"`.

Consultado el [índice de conocimiento de universal-modder](https://github.com/rehan-remade/universal-modder/blob/main/knowledge/INDEX.md)
como orientación; no se tomó una nota como validación de esta tienda.
Fuentes oficiales de Rockstar y árboles de código concretos tienen prioridad.
Informes anónimos y resultados de búsqueda no sustentan compatibilidad física.
No se necesitó recuperar foros muertos ni descargar adjuntos de terceros.
No hay capturas que acrediten ejecución en consola. Las posibles capturas de la
UI de host solo acreditan su renderizado en un navegador de PC.
