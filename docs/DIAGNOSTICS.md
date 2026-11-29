# Prueba física y captura de diagnóstico

Estado inicial: **sin PS5 conectada a este trabajo y sin prueba física**.
Los tests nativos no validan permisos, ABI, visibilidad del sandbox, el cargador
ni estabilidad del runtime en 13.60.

1. Registrar modelo de PS5, firmware real, versión/commit de WK Autoloader,
   cargador ELF y, si se usa, build exacta de etaHEN. No confundir un firmware
   mostrado de forma personalizada con el real.
2. Anotar SHA-256 del ELF probado y configurar el catálogo/INI según INSTALL.md.
3. Cargar solo el servicio. Abrir la interfaz desde la LAN, comprobar 28 fichas,
   búsqueda, filtros y el aviso DEMO. Guardar `/api/status` como JSON.
4. Iniciar el juego objetivo. Esperar 30 segundos y guardar de nuevo el estado y
   `/data/gta-vi-offline-store/payload.log`. El log muestra el PID observado,
   coincidencia de metadatos, firmware raw y motivo de incompatibilidad/ausencia.
5. En una prueba separada, una versión distinta debe seguir sin integración;
   no instalar una actualización únicamente para hacer esta comprobación.
6. Enviar de nuevo el ELF: el segundo debe terminar sin interferir con el primero.
7. Poner `demo=0`, comprobar que desaparece £0, crear STOP y comprobar parada.
   Retirar STOP antes del siguiente inicio. Verificar inicio y salida del juego.
8. Solo después, probar coexistencia con VI-Patch y registrar su versión exacta.
   No deducir compatibilidad de que usen puertos distintos.

Si el ELF falla antes de crear el log, recoger el log del cargador. Si etaHEN ya
tiene Klog activado, su documentación contempla el servicio 9081; no se presupone
que esté disponible en tu build. No se cambian automáticamente ajustes de etaHEN.

Para continuar hacen falta los logs anteriores, código de error, pasos, estado
raw y, si es posible, una captura de la interfaz. No compartir credenciales,
claves, archivos propietarios, ejecutables del juego ni partidas completas.

`--diagnostic` genera una sola lectura JSON; en un host indica explícitamente
que no se han observado procesos ni firmware de PS5. Los `param.json` de los
tests son sintéticos. Que una fixture coincida no significa que se haya observado
un juego real.
