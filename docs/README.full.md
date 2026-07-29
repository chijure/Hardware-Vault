# Hardware Vault

Aplicación para registrar los componentes de una computadora y comprobar si fueron reemplazados, retirados o modificados después de una reparación, mantenimiento o traslado.

## El problema

Cuando una laptop o PC se entrega a un servicio técnico, muchas veces no existe un inventario confiable de sus piezas. Al recibirla nuevamente puede ser difícil saber si conserva la misma memoria RAM, batería, almacenamiento u otros componentes.

Hardware Vault busca resolver este problema creando una **foto del hardware** en un momento determinado. Después, la aplicación puede realizar un nuevo análisis, comparar ambos registros y mostrar cualquier cambio detectado.

## Público objetivo

Hardware Vault está pensado principalmente para **clientes finales**, no para técnicos, administradores de sistemas ni departamentos de soporte.

Sus usuarios pueden ser personas que:

- Van a entregar una laptop o PC a un servicio técnico.
- Enviarán el equipo a otra sede, ciudad o propietario.
- Compraron una computadora usada y quieren registrar cómo la recibieron.
- Desean comprobar de forma sencilla qué cambió después de una reparación.
- No conocen términos técnicos como SMBIOS, WMI, NVMe o SPD.

La aplicación debe explicar los resultados con palabras cotidianas y ayudar al usuario a tomar una decisión, sin exigir conocimientos de hardware.

## Objetivo

Dar al propietario del equipo una forma sencilla de:

- Conocer los componentes instalados actualmente.
- Guardar un inventario antes de entregar el equipo a otra persona o local.
- Comparar el estado del equipo antes y después de una reparación.
- Conservar evidencias como números de serie, fotografías y comprobantes.
- Recibir alertas cuando un componente desaparezca o cambie.

## Funcionalidades principales

### Registro de equipos

- Nombre o alias del equipo.
- Marca, modelo y número de serie.
- Propietario y ubicación actual.
- Fotografías externas del equipo.

### Inventario de componentes

La aplicación podrá registrar, cuando el sistema operativo proporcione la información:

- Procesador.
- Memoria RAM: capacidad, fabricante, modelo y número de serie.
- Discos HDD, SSD o NVMe: capacidad, modelo y número de serie.
- Batería: fabricante, modelo, número de serie, capacidad y nivel de desgaste.
- Tarjeta gráfica.
- Placa base y BIOS.
- Adaptadores de red y otros dispositivos relevantes.

También se podrán agregar componentes manualmente y adjuntar fotografías cuando no sea posible detectarlos por software.

### Historial de revisiones

Cada análisis generará una revisión con:

- Fecha y hora.
- Lista de componentes detectados.
- Datos identificativos disponibles.
- Fotografías y notas del usuario.
- Motivo de la revisión, por ejemplo: entrega a servicio técnico, devolución o traslado.

### Comparación de cambios

La aplicación comparará dos revisiones y clasificará los resultados:

- **Sin cambios:** el componente coincide.
- **Modificado:** cambió la capacidad, el modelo u otro dato.
- **Reemplazado:** el número de serie o identificador es diferente.
- **Retirado:** el componente ya no aparece.
- **Agregado:** se detectó un componente nuevo.
- **No verificable:** no existen datos suficientes para confirmar su identidad.

## Flujo de uso esperado

1. El usuario abre la aplicación sin crear una cuenta.
2. Selecciona **Preparar mi equipo para entregarlo**.
3. La aplicación analiza el equipo y guía al usuario para tomar las fotografías importantes.
4. El usuario guarda o imprime el comprobante inicial.
5. Al recuperar el equipo, selecciona **Ya me devolvieron mi equipo**.
6. La aplicación realiza otro análisis y compara ambos registros automáticamente.
7. El usuario recibe un resultado sencillo y puede abrir los detalles si lo desea.
8. Si encuentra cambios inesperados, exporta un reporte para solicitar una explicación o presentar un reclamo.

## Experiencia para clientes finales

### Pantalla principal

La pantalla inicial tendrá pocas acciones y preguntas claras:

- **Preparar mi equipo para entregarlo**
- **Revisar un equipo que me devolvieron**
- **Ver mis revisiones anteriores**

No mostrará tablas técnicas, sensores o códigos de hardware al iniciar.

### Resultado de la comparación

El resultado utilizará tres estados fáciles de entender:

- 🟢 **Todo parece estar igual:** no se detectaron cambios importantes.
- 🟡 **Hay cambios que conviene revisar:** existen diferencias o datos que no pudieron confirmarse.
- 🔴 **Se detectaron componentes diferentes o ausentes:** el usuario debe revisar los detalles y consultar al responsable del servicio.

La aplicación evitará afirmar directamente que hubo robo o manipulación. Solo mostrará la evidencia disponible, su nivel de confianza y las explicaciones posibles.

### Lenguaje de la interfaz

| Término técnico | Texto para el usuario |
| --- | --- |
| Snapshot | Revisión guardada |
| Hardware inventory | Componentes de tu equipo |
| Serial number mismatch | El número identificador no coincide |
| Device missing | Este componente ya no fue encontrado |
| Insufficient data | No tenemos información suficiente para confirmarlo |
| NVMe/SATA drive | Unidad de almacenamiento |
| DIMM/SPD | Memoria RAM |
| Hash SHA-256 | Código de verificación |

Los términos técnicos estarán disponibles en una sección **Ver detalles avanzados**, pero no serán necesarios para completar el proceso.

### Orientación durante la revisión

La aplicación incluirá instrucciones visuales para:

- Conectar el cargador cuando sea necesario revisar la batería.
- Cerrar otras aplicaciones antes del análisis.
- Fotografiar el exterior, los sellos, daños existentes y etiquetas visibles.
- Indicar qué información no pudo ser leída automáticamente.
- Recordar que se retire o proteja la información personal antes de entregar el equipo.
- Guardar una copia del reporte fuera de la computadora que será entregada.

### Accesibilidad

- Interfaz disponible inicialmente en español.
- Texto legible y controles grandes.
- Estados comunicados con texto e iconos, no solamente mediante colores.
- Navegación completa con teclado.
- Compatibilidad con lectores de pantalla de Windows.
- Explicaciones breves y ayuda contextual, sin manual obligatorio.

## Producto mínimo viable (MVP)

La primera versión debería incluir:

- Registro de uno o varios equipos.
- Detección de procesador, RAM, almacenamiento, batería y placa base.
- Creación de revisiones fechadas.
- Comparación entre dos revisiones.
- Registro manual y carga de fotografías.
- Reporte exportable en PDF.
- Almacenamiento local para proteger la privacidad del usuario.

## Posibles mejoras

- Cuentas de usuario y respaldo cifrado en la nube.
- Firma digital o código QR para verificar que un reporte no fue alterado.
- Alertas por correo o notificaciones.
- Aplicación móvil complementaria para capturar fotografías y códigos de serie.
- Modo para talleres, con actas de recepción y entrega firmadas por ambas partes.
- Registro de temperatura, salud del disco y estado de la batería.
- Compatibilidad con Windows, Linux y macOS.

## Limitaciones importantes

No todos los componentes exponen un número de serie al sistema operativo y algunos datos pueden ser ocultados o modificados por el fabricante, los controladores o el firmware. Por esa razón, la aplicación no puede garantizar por sí sola que ninguna pieza física haya sido cambiada.

Para obtener una evidencia más sólida se recomienda combinar el análisis automático con fotografías claras, etiquetas, números de serie, comprobantes y, cuando sea apropiado, una inspección física realizada por una persona de confianza.

## Privacidad y seguridad

El inventario puede contener números de serie y otra información sensible del dispositivo. La aplicación deberá:

- Solicitar permiso antes de recopilar información.
- Explicar qué datos se guardan y para qué se utilizan.
- Mantener los registros localmente de forma predeterminada.
- Cifrar respaldos y datos sincronizados.
- Permitir eliminar y exportar toda la información del usuario.

## Idiomas

La aplicación incluye español e inglés dentro del mismo ejecutable. Detecta automáticamente el idioma de la interfaz de Windows y permite cambiarlo desde el menú **Idioma / Language**.

Las traducciones se compilan como tablas de cadenas nativas. No se incorporan frameworks, servicios ni archivos de idioma externos, manteniendo una distribución portable y un impacto mínimo sobre el tamaño del ejecutable.

## Propuesta técnica

### Plataforma inicial

El MVP será una aplicación de escritorio **nativa y portable para Windows 10 y 11**, inspirada en la rapidez y el bajo consumo de herramientas como CPU-Z. Una página web común no puede consultar libremente los números de serie y otros datos del hardware por las restricciones de seguridad del navegador.

Se publicarán tres compilaciones creadas desde el mismo código fuente:

- `hardware-vault-x86.exe`: Windows de 32 bits y Windows de 64 bits mediante WoW64.
- `hardware-vault-x64.exe`: Windows de 64 bits para procesadores Intel y AMD.
- `hardware-vault-arm64.exe`: Windows en ARM de forma nativa.

No existe un único ejecutable nativo que cubra las tres arquitecturas. La página de descargas indicará cuál corresponde a cada equipo y un pequeño archivo `checksums.txt` permitirá comprobar la integridad de las descargas.

### Tecnologías recomendadas

| Área | Tecnología | Motivo |
| --- | --- | --- |
| Lenguaje | C++20 | Genera ejecutables nativos pequeños para x86, x64 y ARM64, sin máquina virtual ni navegador incluido. |
| Interfaz | Win32 API + controles comunes | Interfaz nativa incluida en Windows, sin framework gráfico que aumente el tamaño. |
| Compilación | CMake + MSVC Build Tools | Un mismo proyecto y tres configuraciones de arquitectura reproducibles. |
| Detección en Windows | WMI/CIM, SMBIOS, SetupAPI y API de Windows | Combina fuentes oficiales del sistema y reduce la dependencia de herramientas externas. |
| Base de datos | [SQLite](https://www.sqlite.org/about.html) | Base de datos local, sin servidor, de un solo archivo y de dominio público. |
| Archivos adjuntos | Sistema de archivos local | Las fotografías y reportes se guardan en una carpeta administrada por la aplicación. |
| Reportes | HTML local imprimible a PDF | Evita incluir una biblioteca pesada o depender de un servicio externo. |
| Datos intercambiables | JSON | Permite exportar e importar revisiones en un formato abierto. |
| Pruebas | Catch2 o pruebas nativas con CTest | Herramientas gratuitas para probar la detección y la comparación. |
| Automatización | GitHub Actions | Compilación y pruebas automáticas para un repositorio público. |

No se utilizarán Electron, Tauri, .NET, Java ni un navegador embebido. Aunque son alternativas válidas, no cumplen tan bien el objetivo de producir una utilidad mínima y portable.

### Objetivos de rendimiento

Estos valores son metas que deberán verificarse en cada versión, no promesas antes de medir el prototipo:

- Descarga inferior a **5 MB** por arquitectura.
- Inicio visible en menos de **1 segundo** en un equipo promedio.
- Consumo en reposo inferior a **30 MB de RAM**.
- Cero servicios residentes y cero procesos en segundo plano al cerrar la aplicación.
- Versión portable que no requiera instalación.
- Análisis normal sin permisos de administrador siempre que Windows exponga los datos.
- Sin conexión a Internet para analizar, comparar o exportar revisiones.

Las fotografías no estarán dentro de la base de datos: se guardarán como archivos externos para evitar que el inventario crezca innecesariamente.

### Arquitectura

```text
┌─────────────────────────────────────────────┐
│ Interfaz nativa: Win32 API                  │
│ equipos · revisiones · comparación · reporte│
└──────────────────────┬──────────────────────┘
                       │ llamadas C++ internas
┌──────────────────────▼──────────────────────┐
│ Núcleo: C++20                               │
│ inventario · normalización · comparación    │
│ huellas SHA-256 · exportación · permisos    │
└──────────────┬───────────────────┬──────────┘
               │                   │
┌──────────────▼─────────┐ ┌───────▼──────────┐
│ Recolector de Windows  │ │ SQLite y archivos│
│ WMI/CIM + API nativa   │ │ datos y evidencias│
└────────────────────────┘ └──────────────────┘
```

La interfaz nunca consultará el hardware directamente. Solicitará un análisis al núcleo, que ejecutará los recolectores, normalizará el resultado y lo guardará como una revisión inmutable.

Todo el MVP funcionará en **modo usuario**, sin instalar controladores. Esto mantiene la aplicación pequeña, segura y compatible con ARM64. La lectura de información de muy bajo nivel —por ejemplo, ciertos datos SPD de la memoria— puede requerir acceso al kernel. Esa función no se incluirá hasta contar con un controlador abierto, auditado, compilado para cada arquitectura y firmado correctamente.

### Datos que se intentarán detectar en Windows

| Componente | Fuente principal | Campos relevantes |
| --- | --- | --- |
| Equipo | `Win32_ComputerSystemProduct` | fabricante, modelo, UUID y número identificador. |
| Procesador | `Win32_Processor` | nombre, fabricante, núcleos e identificador disponible. |
| Memoria RAM | `Win32_PhysicalMemory` | banco, capacidad, velocidad, fabricante, parte y serie. |
| Almacenamiento | `Win32_DiskDrive` y MSFT Storage | modelo, interfaz, capacidad y serie. |
| Placa base | `Win32_BaseBoard` | fabricante, producto, versión y serie. |
| BIOS | `Win32_BIOS` | fabricante, versión, fecha y serie. |
| Batería | WMI, CIM y API de energía | fabricante, química, capacidad de diseño, capacidad actual y serie disponible. |
| Gráficos | `Win32_VideoController` | nombre, memoria reportada y controlador. |
| Red | `Win32_NetworkAdapter` | nombre, fabricante, dirección MAC y estado. |

Para SMBIOS se utilizará `GetSystemFirmwareTable`; para enumerar dispositivos se utilizarán SetupAPI y Configuration Manager. Las instrucciones específicas de CPU estarán aisladas por arquitectura: CPUID en x86/x64 cuando corresponda y las API soportadas por Windows en ARM64. El programa nunca ejecutará una instrucción de otra arquitectura.

Los valores vacíos, genéricos o proporcionados por el fabricante se marcarán como **no verificables**. La ausencia de un número de serie no debe interpretarse automáticamente como manipulación.

### Modelo de datos inicial

```text
devices
  id, name, manufacturer, model, serial_number, created_at

inspections
  id, device_id, reason, notes, created_at, app_version, fingerprint

components
  id, inspection_id, type, manufacturer, model, serial_number,
  capacity, slot, attributes_json, confidence

attachments
  id, inspection_id, component_id, path, sha256, created_at

comparisons
  id, previous_inspection_id, current_inspection_id,
  result_json, created_at
```

Cada revisión almacenará una copia de los componentes encontrados en ese momento. No se sobrescribirán revisiones anteriores. Los adjuntos y el contenido normalizado de la revisión tendrán una huella SHA-256 para detectar modificaciones accidentales o posteriores; esta huella prueba integridad, pero no reemplaza una firma digital de confianza.

### Reglas de comparación

La comparación no debe depender únicamente del nombre visible del componente:

1. Coincidencia fuerte: tipo, número de serie y fabricante.
2. Coincidencia media: tipo, ranura, modelo, capacidad y fabricante.
3. Coincidencia débil: tipo, modelo y capacidad cuando no existe serie.
4. Revisión manual: datos contradictorios o insuficientes.

El resultado incluirá el nivel de confianza y los campos que originaron la alerta para reducir falsos positivos.

### Estructura propuesta del repositorio

```text
hardware-vault/
├── src/
│   ├── app/                 # ventanas y controles Win32
│   ├── collectors/          # WMI, SMBIOS, SetupAPI y batería
│   ├── cpu/                 # implementación x86, x64 y ARM64
│   ├── comparison/          # reglas de comparación
│   ├── database/            # SQLite y migraciones
│   ├── reports/             # JSON, HTML y exportación
│   └── security/            # hashes e integridad
├── resources/               # iconos y manifiestos pequeños
├── tests/
├── docs/
├── CMakeLists.txt
├── LICENSE
└── README.md
```

### Plan de desarrollo

#### Fase 1: prototipo

- Crear la ventana Win32, el proyecto CMake y la base SQLite.
- Consultar WMI, SMBIOS y SetupAPI y mostrar los datos sin guardarlos.
- Probar la detección en varios fabricantes de laptops.
- Medir tamaño, tiempo de inicio y memoria en x86, x64 y ARM64.

#### Fase 2: MVP

- Registrar equipos y guardar revisiones.
- Implementar comparación con niveles de confianza.
- Adjuntar fotografías y calcular sus huellas.
- Generar un reporte imprimible o PDF.
- Añadir exportación y respaldo local.

#### Fase 3: distribución

- Crear instaladores para Windows.
- Publicar también ejecutables portables para x86, x64 y ARM64.
- Automatizar pruebas y compilaciones.
- Publicar versiones y código fuente en GitHub.
- Documentar instalación, contribución y reporte de vulnerabilidades.

## Costos

El MVP puede desarrollarse y publicarse con un costo de **USD 0**:

- C++, CMake, SQLite y las herramientas de prueba son open source.
- Microsoft ofrece gratuitamente las herramientas necesarias para compilar proyectos open source en Windows.
- SQLite no necesita servidor ni pago de licencia.
- Visual Studio Code y Git tienen opciones gratuitas.
- GitHub permite alojar repositorios públicos y publicar versiones.
- La aplicación funciona localmente y no requiere hosting ni servicios en la nube.

### Costos opcionales futuros

- Certificado para firmar el instalador y reducir advertencias de Windows.
- Publicación en una tienda de aplicaciones.
- Dominio web propio.
- Almacenamiento y sincronización en la nube.
- Equipos físicos adicionales para pruebas.

Ninguno de estos gastos es necesario para construir, probar y distribuir las primeras versiones desde GitHub. Un instalador sin certificado puede mostrar una advertencia de reputación o de editor desconocido en Windows.

## Código abierto y licencia

Se propone publicar el proyecto bajo **GNU GPL v3.0 o posterior**. Esta licencia permite usar, estudiar, modificar y redistribuir la aplicación, y exige que las versiones derivadas que se distribuyan conserven las mismas libertades.

Además del archivo `LICENSE`, el repositorio deberá incluir:

- `CONTRIBUTING.md` con el proceso para contribuir.
- `CODE_OF_CONDUCT.md` con las normas de la comunidad.
- `SECURITY.md` para reportar vulnerabilidades de forma responsable.
- Avisos y licencias de las dependencias utilizadas.

Antes de incorporar una dependencia se revisará que su licencia sea compatible con GPL v3 y que el proyecto tenga mantenimiento activo. Los nombres, logotipos y fotografías también deben tener una licencia que permita su redistribución.

## Estado del proyecto

🛠️ **Versión 0.0.10 del MVP en desarrollo.** El repositorio ya contiene una aplicación Win32 nativa capaz de:

- Crear una revisión inicial antes de entregar el equipo.
- Detectar CPU, módulos de RAM, almacenamiento, placa base, BIOS, batería y gráficos mediante WMI.
- Guardar revisiones localmente en `%LOCALAPPDATA%\HardwareVault`.
- Analizar nuevamente el equipo y mostrar diferencias comprensibles.
- Abrir el historial local de revisiones.

Las fotografías, reportes PDF, firmas criptográficas y fuentes de detección adicionales pertenecen a las siguientes iteraciones.

## Compilar el MVP

### Requisitos

- Windows 10 u 11.
- Git.
- CMake 3.20 o posterior.
- Visual Studio Build Tools con **Desarrollo para el escritorio con C++**.
- Herramientas opcionales x86 y ARM64 para generar esas versiones.

### Abrir con Visual Studio

1. Abre [`HardwareVault.sln`](HardwareVault.sln) con Visual Studio Community 2026.
2. En la barra superior selecciona `Debug` o `Release`.
3. Selecciona la plataforma `Win32`, `x64` o `ARM64`.
4. Haz clic derecho sobre **HardwareVault** y elige **Establecer como proyecto de inicio**.
5. Presiona `F5` para depurar o `Ctrl+F5` para ejecutar sin depuración.

La solución también contiene **HardwareVault.Tests**. Puedes establecerlo temporalmente como proyecto de inicio para ejecutar las pruebas del comparador. Los ejecutables generados por Visual Studio se guardan en `build/vs/<plataforma>/<configuración>/`.

Visual Studio también puede abrir directamente la carpeta del repositorio y utilizar `CMakePresets.json`; ambos métodos compilan el mismo código fuente.

### x64

```powershell
cmake --preset x64
cmake --build --preset x64-release
```

### x86

```powershell
cmake --preset x86
cmake --build --preset x86-release
```

### ARM64

```powershell
cmake --preset arm64
cmake --build --preset arm64-release
```

El ejecutable estará dentro de `build/<arquitectura>/Release/`. ARM64 debe probarse finalmente en un equipo Windows en ARM real.

## Contribuciones

Las sugerencias y contribuciones son bienvenidas. Puedes proponer mejoras, reportar problemas o colaborar con el diseño y desarrollo del MVP.

## Licencia

Este proyecto se publicará bajo la licencia **GNU GPL v3.0 o posterior**. El archivo de licencia se añadirá junto con el primer código fuente.
