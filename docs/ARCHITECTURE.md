# Arquitectura y límites

`json.c`: parser original con límite de 256 KiB, 12 000 tokens, 24 niveles,
validación UTF-8/escapes y rechazo de claves duplicadas incluso si se escapan.
`core.c`: esquema del catálogo, configuración, lectura acotada y comparación exacta
de Title ID/versión. Sin funciones de compra, licencia o activación.

`platform.c`: adaptador separado por plataforma. En host nunca simula una PS5.
En PS5 usa `sysctl(KERN_PROC_PROC)` y el ABI público comunitario de
`sceKernelGetAppInfo` para identificar el título. Lee `contentVersion` y `titleId`
del `param.json` de un único sandbox montado. No lee ni escribe la memoria del
juego. La asociación de sandbox/PID y el ABI aún necesitan prueba física; los
metadatos no prueban una firma del ejecutable. No se consulta appmeta instalado
para hacer pasar una versión instalada por la que está ejecutándose.

`main.c`: servidor HTTP secuencial de lectura con sockets estándar del SDK.
Solo `GET /`, `GET /api/status` y `GET /api/catalog`. No sirve rutas del disco,
no instala archivos y no crea un endpoint de ejecución. Peticiones limitadas a
4096 bytes; timeouts de recepción/envío y límite temporal de lectura. El servicio
es de diagnóstico local; no está diseñado como servidor público de alta carga.

Puerto fijo de exclusión `127.0.0.1:47995`, sin reutilización; puerto HTTP separado
y configurable. Un conflicto de puerto se informa igual que una posible instancia
duplicada; no se mata ningún proceso. El kernel libera el socket al terminar.

Configuración escrita en temporal y reemplazada; la sustitución evita un archivo
parcial, pero no se promete durabilidad frente a pérdida de alimentación. Recarga
en cada ciclo. Un error de configuración detiene el servicio. Parada por señal,
`STOP`, `DISABLE` o `enabled=0`, liberando recursos propios. Logs con fecha epoch y
rotación al arrancar si el log supera 1 MiB. El log de una ejecución larga crece;
no se promete una cuota estricta durante la ejecución.

La UI se integra como bytes en el ELF; no hay recursos web externos. Usa
`textContent` para datos del catálogo y una política CSP. Filtros persistidos en
el navegador; configuración en disco de la consola. La red local no necesita WAN.

## Integración futura, pendiente

Para acceder al contenido autorizado hacen falta una API local documentada de
inventario y una ruta de acceso que respete las licencias existentes. Ninguna
ficha JSON, declaración del usuario ni existencia de archivos equivaldrá a un
derecho verificado. Hasta entonces `game_integration` permanece `false`.

Para incorporar la versión 01.002.002 se añadirá un perfil separado y pruebas
del adaptador. No basta con relajar `version_allowed`; nunca se trasladarán
offsets o firmas sin evidencia de esa compilación. Actualmente no hay offsets.

Si se descubre una integración que necesite parches temporales, deberá exigir
identidad exacta del ejecutable, exclusión con otros mods, verificación previa de
bytes, transacción reversible y comparación antes de restaurar. Esta alpha no
instala hooks, por lo que no anuncia un restaurador de parches que no existen.
