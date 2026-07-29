# Hardware Vault

<p align="center">
  <img src="resources/hardware-vault-icon.png" alt="Hardware Vault icon" width="140" />
</p>

Aplicacion nativa para Windows que guarda una revision del hardware de tu equipo y compara cambios despues de una reparacion, mantenimiento o traslado.

## Lo fundamental

- Publico objetivo: usuarios finales (no tecnicos).
- Flujo principal: crear revision inicial -> crear revision posterior -> comparar resultados.
- Deteccion actual: CPU, RAM, almacenamiento, placa base, BIOS, bateria y graficos.
- Almacenamiento local: `%LOCALAPPDATA%\HardwareVault`.
- Idiomas: espanol e ingles.

## Estado del proyecto

MVP en desarrollo (`v0.0.10`).

## Compilacion rapida

### Visual Studio

1. Abre `HardwareVault.sln`.
2. Selecciona configuracion (`Debug` o `Release`) y plataforma (`Win32`, `x64`, `ARM64`).
3. Ejecuta el proyecto `HardwareVault`.

### CMake

```powershell
cmake --preset x64
cmake --build --preset x64-release
```

Tambien hay presets para `x86` y `arm64` en `CMakePresets.json`.

## Documentacion completa

- Vision, alcance y roadmap completo: [docs/README.full.md](docs/README.full.md)
- Arquitectura tecnica: [docs/architecture.md](docs/architecture.md)
- Definicion de MVP: [docs/mvp.md](docs/mvp.md)

## Licencia

GNU GPL v3.0 o posterior. Consulta [LICENSE](LICENSE).
