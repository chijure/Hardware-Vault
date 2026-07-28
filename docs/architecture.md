# Arquitectura del MVP

Hardware Vault es una aplicación Win32 escrita en C++20. No requiere runtime, navegador embebido, servicio residente ni conexión de red.

El repositorio mantiene dos entradas de compilación equivalentes:

- `HardwareVault.sln` para trabajar directamente con Visual Studio.
- `CMakeLists.txt` y `CMakePresets.json` para compilaciones reproducibles mediante CMake.

Ambas incluyen los mismos archivos de `src/`; la lógica de la aplicación no está duplicada.

## Módulos

- `app`: interfaz y flujo guiado para el cliente final.
- `platform`: detección de hardware mediante WMI y APIs de Windows.
- `core`: modelo y reglas de comparación independientes de la interfaz.
- `storage`: archivos locales de revisión y lectura de la línea base.

## Formato de revisiones

Las revisiones `.hvs` usan un formato textual UTF-8 versionado. Los campos están separados por tabulaciones y los caracteres de control se codifican como porcentajes. `HVS1` identifica la primera versión.

El formato es deliberadamente pequeño y puede migrarse en versiones futuras. No debe considerarse resistente a modificaciones intencionadas hasta que se implemente una firma criptográfica.

## Privacidad

Los archivos permanecen en `%LOCALAPPDATA%\HardwareVault`. Las fotografías no forman parte todavía del MVP. Cuando se incorporen, se guardarán como archivos externos y se incluirán mediante una huella de integridad.
