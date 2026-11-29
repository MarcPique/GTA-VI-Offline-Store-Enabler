# Instalación de v0.1.0-alpha

**Es un catálogo de referencia con diagnóstico. No activa contenido ni modifica la
tienda del juego. El ELF está compilado; su ejecución en PS5 13.60 está pendiente
de una prueba física. No se ha probado su carga con WK Autoloader.**

Necesitas tu configuración de jailbreak y cargador ELF ya operativa. Esta release
no instala exploits, etaHEN ni otros cargadores.

## Verificar la descarga

Descargar el ZIP y `SHA256SUMS.txt` de la misma release. En Linux:

```sh
sha256sum -c SHA256SUMS.txt
```

El archivo de sumas también incluye el ELF y las instrucciones independientes;
descargar los tres archivos para comprobar todas las entradas. En PowerShell,
usar `Get-FileHash -Algorithm SHA256 <archivo>` y comparar el valor correspondiente.
`INTEGRITY.json` dentro del ZIP contiene las sumas de todos los archivos incluidos.

## WK Autoloader, configuración manual

Las rutas siguen la documentación de
[itsPLK/ps5-webkit-autoloader](https://github.com/itsPLK/ps5-webkit-autoloader#how-to-use).

1. Extraer el ZIP en el PC. Copiar estos dos archivos, usando el FTP o el gestor de
   archivos que ya tengas operativo, a la PS5:

   ```text
   /data/gta-vi-offline-store/catalog.json
   /data/gta-vi-offline-store/config.ini
   ```

   Son los archivos de `data/gta-vi-offline-store/` del ZIP. No copiar sus fuentes
   al directorio de instalación del juego.

2. Copiar `ps5_autoloader/GTA-VI-Offline-Store-01.002.001.elf` a
   `/data/ps5_autoloader/`, o a `ps5_autoloader/` en la raíz de un USB admitido
   por tu configuración de Autoloader.

3. Añadir a tu `autoload.txt` existente una línea:

   ```text
   GTA-VI-Offline-Store-01.002.001.elf
   ```

   El ZIP contiene `autoload.example.txt` como referencia. No reemplazar a ciegas
   la cadena de payloads que ya tienes configurada. Si hay configuración en USB,
   tiene prioridad sobre `/data/ps5_autoloader` según el cargador documentado.

4. Ejecutar WK Autoloader. Alternativamente, cargar el ELF desde Payload Manager
   ya instalado. El Autoloader documenta que su elfldr integrado solo escucha en
   localhost: enviar directamente desde el PC puede requerir otro elfldr ya
   configurado. No se presupone que el puerto 9021 esté expuesto.

5. En un móvil/PC de la misma red aislada, abrir `http://IP_DE_LA_PS5:47996/`.
   `allow_lan=1` permite esa lectura. Con `allow_lan=0` solo escucha en loopback.
   No hay autenticación ni acciones de modificación en HTTP; no exponer el puerto
   a Internet. No se necesita PSN ni iniciar sesión en Rockstar para consultar fichas.

6. Para comprobar la detección, iniciar tu copia de GTA VI `01.002.001` y mirar el
   diagnóstico. Se actualiza en la interfaz cada 15 segundos y en el log cada 30.
   Una versión o permisos no reconocidos mantienen el catálogo independiente,
   con la integración del juego siempre desactivada en esta alpha.

La interfaz aparece en el navegador del dispositivo local, **no en la pantalla del
juego**. No se modifican las secciones del menú de pausa.

## Archivos locales

```text
/data/gta-vi-offline-store/config.ini
/data/gta-vi-offline-store/catalog.json
/data/gta-vi-offline-store/payload.log
/data/gta-vi-offline-store/STOP       # crear para parar
/data/gta-vi-offline-store/DISABLE    # crear para impedir ejecución
```

El payload crea el directorio y configuración predeterminada si puede; el catálogo
debe copiarse. Un catálogo ausente o inválido produce un error visible sin inventar
artículos. Si el directorio o log no se pueden escribir, el payload termina.

## Parar y desinstalar

Crear un archivo vacío `STOP` o `DISABLE` en ese directorio mediante el gestor ya
disponible. También puedes poner `enabled=0`. La parada ocurre tras finalizar la
petición actual y el siguiente ciclo del servidor. Para volver a arrancar, retirar
los marcadores y poner `enabled=1` antes de volver a cargar el ELF.

Para desinstalar, parar primero, retirar únicamente la línea del payload de
`autoload.txt` y su ELF. El directorio propio de configuración puede conservarse o
borrarse después. No hay modificaciones del juego que restaurar; no tocar partidas.

## Primera prueba física

No habilitar otros mods nuevos durante la primera prueba. Primero comprobar que
este servicio arranca y se detiene por sí solo; después evaluar la coexistencia
con VI-Patch en una prueba separada. No se afirma compatibilidad conjunta.
Recoger lo indicado en [docs/DIAGNOSTICS.md](docs/DIAGNOSTICS.md).
