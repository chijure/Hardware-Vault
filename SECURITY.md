# Seguridad

## Reportar una vulnerabilidad

No abras un issue público si el problema permite alterar revisiones, exponer números de serie, ejecutar código o elevar privilegios. Utiliza el canal privado de seguridad del repositorio cuando esté disponible.

Incluye la versión afectada, arquitectura, pasos mínimos para reproducir el problema y su posible impacto. No incluyas datos reales de clientes.

## Alcance del MVP

- La aplicación funciona como usuario normal y no instala controladores.
- Los registros se guardan localmente en `%LOCALAPPDATA%\HardwareVault`.
- El formato actual detecta corrupción básica, pero todavía no incorpora firma criptográfica.
- No se transmite telemetría ni inventario por Internet.

