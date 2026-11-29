# GTA VI Offline Store Enabler

**v0.1.0-alpha: catálogo offline de referencia y diagnóstico. No habilita artículos
en GTA VI y no sustituye la tienda del menú de pausa. No probado en una PS5 física.**

Objetivo exclusivo inicial: PS5 13.60, `PPSA38500`, GTA VI `01.002.001`.
El nombre del proyecto describe su objetivo; esta primera alpha entrega la base
funcional independiente que se pudo construir y verificar sin acceso a la consola
ni a los archivos del juego. No hay offsets de GTA VI ni llamadas inventadas.

**v0.1.1-diagnostic:** se ha identificado el PKG local y preparado un
[ELF separado de observación del catálogo](docs/STORE_PROBE.md), ligado por
huellas a esa compilación. Lee estados mientras entras manualmente en Tienda.
No abre esa pantalla ni cambia sus precios; su ejecución en PS5 está pendiente.

## Qué incluye

- Payload ELF real compilado con el SDK público v0.50, x86-64, ELF64 ET_DYN.
- Interfaz web alternativa local con búsqueda, filtros y 28 fichas: 27 referencias
  oficiales y un pack original gratuito de metadatos comunitarios.
- Vintage Vice City Pack, Ultimate Edition Upgrade y beneficios GTA+ documentados
  en la instantánea de investigación de 2026-11-29.
- Precio visual £0 únicamente con el aviso DEMO. Sin comprar ni conceder contenido.
- Catálogo JSON editable, límites de tamaño, validación de esquema y rechazo de
  identificadores duplicados o versiones diferentes.
- Configuración INI persistente, recarga de modo demo, desactivación y parada.
- Protección de instancia mediante un puerto local fijo; registro de errores.
- Adaptador PS5 que intenta observar procesos por Title ID y lee metadatos montados
  para comprobar la versión exacta. Si faltan permisos o hay ambigüedad, lo informa.
- Tests del núcleo y servidor nativos, CI con ASan/UBSan y compilación PS5.

## Estado de compatibilidad

| Parte | Estado real |
| --- | --- |
| Núcleo C, catálogo, configuración, HTTP y parada | Verificados en host Windows; verificación Linux en Actions |
| Formato ELF y dependencias | Verificados estructuralmente, además de inspección con LLVM |
| FW 13.60 | Objetivo contemplado por el SDK fijado; ejecución física pendiente |
| WK Autoloader | Formato y disposición preparados conforme a su documentación; carga física pendiente |
| Detección de proceso, Title ID y versión en PS5 | Implementada; sin verificar en consola |
| Tienda del menú de pausa | Pendiente: no existe un adaptador verificado disponible para este trabajo |
| Activación de contenido autorizado | Pendiente: sin API local verificable; no se simulan derechos |
| Escaneo de packs instalados y licencias | No implementado; disponibilidad indicada como desconocida |
| Beneficios GTA+ sin conexión | Solo fichas informativas; Rockstar exige conexión y membresía para reclamarlos |
| Packs comunitarios | Extensión del catálogo de metadatos; instalación de recursos en el juego pendiente |
| VI-Patch / Americas | Coexistencia sin hooks propios prevista, sin prueba conjunta; no se afirma compatibilidad |
| GTA VI 01.002.002 | Rechazado por el perfil inicial; sin offsets reutilizados |

El reconocimiento de un Title ID no prueba que se ejecute la versión esperada.
El diagnóstico no convierte una coincidencia de metadatos en validación física.

## Instalar

Ver [INSTALL.md](INSTALL.md) para la disposición del ZIP y WK Autoloader.
Configuración y logs: `/data/gta-vi-offline-store/`.
Interfaz alternativa: `http://IP_DE_LA_PS5:47996/` desde un dispositivo de la misma
red local. La red puede estar aislada de Internet; el proyecto no contacta PSN,
Rockstar ni ningún servidor externo durante su ejecución.

## Compilar y probar

Linux/WSL con una distribución operativa:

```sh
sudo apt-get update
sudo apt-get install clang-18 lld-18 python3 make
python3 tools/build.py --target host --cc clang-18 --sanitize
python3 -m unittest discover -s tests -v
python3 tools/fetch_sdk.py
python3 tools/build.py --sdk build/sdk/ps5-payload-sdk --cc clang-18 --ld ld.lld-18
```

O bien `PS5_PAYLOAD_SDK=<ruta absoluta> ./build.sh --cc clang-18 --ld ld.lld-18`.
El Makefile delega en los mismos scripts. `python3 tools/verify_elf.py
build/GTA-VI-Offline-Store-01.002.001.elf` comprueba la estructura del resultado.

En Windows, instalar LLVM y Visual Studio Build Tools con el SDK de Windows.
Desde un Developer Command Prompt x64, usar `python` en lugar de `python3`.
`python tools/build.py --target host --cc "C:\Program Files\LLVM\bin\clang.exe"`
compila el servidor de pruebas. Para PS5, pasar `--sdk`, `--cc` y `--ld` con rutas
absolutas. No se requiere WSL para compilar el ELF.

Vista previa en PC:

```sh
./build/offline-store --root .
```

En Windows es `build\offline-store.exe --root .`. Abrir `http://127.0.0.1:47996`.
Los diagnósticos del host se identifican expresamente como vista previa.

## Configurar y ampliar

`config.ini`: `enabled=0|1`, `demo=0|1`, `allow_lan=0|1`, `port=1024..65535`.
Las cuatro claves son obligatorias. Los archivos incompletos, nombres desconocidos,
valores inválidos y claves duplicadas detienen el servicio.
El cambio de puerto/interfaz exige reiniciar; demo se recarga en ejecución.
El puerto local `47995` está reservado para la protección de instancia, incluso si
se cambia el puerto HTTP.

Para añadir un pack comunitario gratuito, añadir una ficha al array `items` de
`catalog.json` usando [examples/community-pack.json](examples/community-pack.json).
Se admiten metadatos bajo MIT o CC0-1.0, `access=reference_only` e identificadores
únicos. Validar con `build/offline-store --root . --check-catalog`.
No se ejecutan scripts ni se instalan recursos del juego. Los filtros se recuerdan
en el almacenamiento local del navegador; demo/configuración residen en la consola.

## Diagnóstico, seguridad y desarrollo siguiente

El objetivo de integración dentro del juego y el inspector privado preparado se
documentan en [docs/GAME_INTEGRATION.md](docs/GAME_INTEGRATION.md). Para continuar
se necesitan observaciones de consola o acceso local a la copia del usuario.

Ver [docs/VALIDATION.md](docs/VALIDATION.md), [docs/DIAGNOSTICS.md](docs/DIAGNOSTICS.md), [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
y [docs/RESEARCH.md](docs/RESEARCH.md). No hay escritura en procesos, ejecutables,
archivos del juego ni partidas. Al salir se liberan los sockets; no hay parches
que restaurar. El runtime estándar del SDK sí realiza su inicialización habitual
de payload: este proyecto no añade modificaciones del juego o de sus licencias.

Los enlaces a fuentes explican la procedencia de las fichas, no prueban qué packs
posee el usuario. El snapshot puede quedar desactualizado. No se presenta una lista
offline como un escaneo en tiempo real de ofertas o derechos de acceso.

## Licencia

Código original MIT; ELF combinado con el runtime del SDK GPLv3+. Incluye sus
fuentes correspondientes en el ZIP. Ver [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
Proyecto independiente desarrollado con asistencia de Codex (GPT-6), sin afiliación
con Sony, Rockstar Games o Take-Two Interactive.
