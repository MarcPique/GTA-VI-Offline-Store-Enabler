# Licencias y procedencia

El código original en `src`, `include`, `diagnostics`, `tools`, `tests`, `web` y los metadatos
comunitarios de ejemplo se ofrecen bajo MIT. Autor del proyecto: MarcPique.
Desarrollado con asistencia de Codex (GPT-6). No contiene recursos del juego.

El ELF **no se distribuye como un binario exclusivamente MIT**. Incluye `crt1.o`
y partes de `libc.a` del SDK público y se distribuye como obra combinada bajo
**GPL-3.0-or-later**. Las partes originales conservan su licencia MIT compatible.
Véase `licenses/SDK-GPL-3.0.txt`. Los archivos BSD incorporados por el SDK conservan
sus avisos dentro del archivo de fuentes correspondiente.

Dependencia: [ps5-payload-dev/sdk v0.50](https://github.com/ps5-payload-dev/sdk/tree/4122b714c7e7a9449d403812b9d640bf7a55af3f),
commit `4122b714c7e7a9449d403812b9d640bf7a55af3f`.
Copyright John Törnblom y los demás autores identificados en sus fuentes.
La política de licencias del SDK está en su README; no hay una excepción de enlace
asumida por este proyecto.

Cada ZIP de esta release contiene `third_party/sdk-source.tar.gz` con el árbol
completo de ese commit, sus licencias y scripts, junto con el código original
y las instrucciones de compilación de este proyecto. El SDK binario público
no se vuelve a empaquetar. `tools/fetch_sdk.py` lo descarga de la release fijada
y verifica el SHA-256 publicado por GitHub:

`2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2`.

Para reconstruir el runtime desde las fuentes, extraer el archivo de fuentes,
seguir su README y `Makefile` (`make DESTDIR=<directorio SDK> install` con LLVM
y las dependencias allí indicadas). Para reconstruir este proyecto, seguir el
README y `tools/build.py`. No se usa libc++ ni ningún recurso propietario del juego.
Las referencias `.sprx` son nombres de dependencias que aporta la consola;
no se distribuyen módulos de Sony.

VI-Patch, etaHEN, WK Autoloader y Americas se investigaron como referencias.
No se incorpora código ni binarios de esos proyectos al paquete. La lectura de
fuentes públicas no constituye permiso para copiar código sin licencia.

Los nombres de productos y artículos del catálogo identifican hechos y marcas
de sus propietarios; no se copian ilustraciones ni descripciones promocionales.
