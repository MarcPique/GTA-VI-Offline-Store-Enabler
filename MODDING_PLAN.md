# Plan de modding: GTA VI Offline Store Enabler

- Plataforma objetivo: consola PS5 x86-64, firmware 13.60; host de desarrollo Windows.
- Juego objetivo: copia del usuario en consola, versión 01.002.001. No se ha
  facilitado instalación ni acceso al juego o a una PS5 física en este trabajo.
- Title ID: PPSA38500 corroborado por VI-Patch y otra colección pública; comprobación
  local implementada pero pendiente de prueba física. No se generaliza a regiones.
- Motor: no se ha inspeccionado el ejecutable; no se usa una versión del motor
  supuesta como fundamento de hooks.
- Alcance: historia/offline, sin modificar licencias, comprobaciones de propiedad
  ni datos de guardado. No hay cambio sobre archivos del juego o perfiles.
- Ruta elegida: SDK público v0.50 + servicio de catálogo independiente y diagnóstico.
- Motivo: faltan API/formatos verificados de la tienda e inventario autorizado.
- Cargador: disposición conforme a itsPLK WK Autoloader; ejecución pendiente.
- Datos propios: /data/gta-vi-offline-store. No se conoce ni se toca la ruta de partidas.
- Lab: pruebas nativas con directorios temporales; primera consola como se describe
  en docs/DIAGNOSTICS.md. Antes de futuros cambios de juego/partidas se necesitará
  copia de seguridad verificada de esos datos.
- Pendiente: oracle físico, ABI de aplicación, visibilidad del sandbox y una API
  local legítima para acceder al contenido ya autorizado. 01.002.002 queda fuera.
