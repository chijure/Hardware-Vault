# Contribuir a Hardware Vault

Gracias por ayudar a construir una herramienta comprensible para clientes finales.

## Principios

- Explica los resultados sin asumir conocimientos técnicos.
- No acuses de robo o manipulación: muestra evidencia y nivel de confianza.
- Mantén la aplicación local, ligera y sin telemetría.
- Evita dependencias cuando una API estable de Windows resuelva el problema.
- Conserva compatibilidad con x86, x64 y ARM64.

## Preparar el proyecto

Necesitas Windows 10 u 11, Git, CMake 3.20 o posterior y las herramientas de C++ de Visual Studio con soporte para las arquitecturas que quieras compilar.

```powershell
cmake --preset x64
cmake --build --preset x64-release
```

Los presets `x86` y `arm64` siguen el mismo proceso.

## Antes de enviar un cambio

1. Compila al menos la arquitectura en la que trabajaste.
2. Ejecuta las pruebas disponibles.
3. Comprueba que no se agregaron archivos personales ni revisiones `.hvs`.
4. Describe qué cambia desde la perspectiva del usuario final.

## Reportar fallos de detección

No publiques números de serie completos ni información personal. Indica la versión de Windows, la arquitectura y el tipo de componente afectado, ocultando identificadores sensibles.

