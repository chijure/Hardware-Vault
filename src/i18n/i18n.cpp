#include "i18n/i18n.h"

#include <windows.h>

#include <array>

namespace hv::i18n {
namespace {

Language active_language = Language::spanish;

using Table = std::array<const wchar_t*, static_cast<std::size_t>(Id::count)>;

constexpr Table spanish = {
    L"Hardware Vault — Revisa tu equipo",
    L"Comprueba de forma sencilla si los componentes de tu equipo cambiaron.",
    L"Preparar mi equipo", L"Revisar equipo devuelto", L"Ver mis revisiones",
    L"Idioma", L"Español", L"English",
    L"Ayuda", L"Cómo usar Hardware Vault", L"Cómo usar Hardware Vault",
    L"1. Antes de entregar tu equipo, selecciona “Preparar mi equipo”.\n\n"
    L"2. Guarda una copia de la revisión fuera de esta computadora.\n\n"
    L"3. Cuando recuperes el equipo, selecciona “Revisar equipo devuelto”.\n\n"
    L"4. Revisa las diferencias y su nivel de confianza.\n\n"
    L"Importante: una diferencia técnica no demuestra por sí sola que una pieza fue reemplazada intencionalmente.",
    L"Acerca de Hardware Vault", L"Acerca de Hardware Vault",
    L"Una aplicación sencilla para registrar y comparar los componentes de tu equipo.",
    L"Autor: chijure (Juan Reategui Solis)",
    L"Software libre publicado bajo la licencia GNU GPL v3.0 o posterior.",
    L"Protege la identidad de tu equipo\r\n\r\n1. Guarda una ficha antes de entregarlo.\r\n2. Vuelve a analizarlo cuando te lo devuelvan.\r\n3. Hardware Vault comparará los identificadores disponibles.\r\n\r\nPulsa “Preparar mi equipo” para crear la primera ficha.",
    L"Se guardará una revisión inicial de los componentes actuales.\n\nHazlo antes de entregar el equipo y conserva una copia fuera de esta computadora. ¿Continuar?",
    L"Preparar mi equipo", L"Analizando los componentes del equipo…\r\nEsto puede tardar unos segundos.",
    L"No pudimos completar la revisión.\r\n\r\n", L"No se pudo analizar el equipo",
    L"El análisis terminó, pero no se pudo guardar.\r\n\r\n", L"No se pudo guardar",
    L"\r\nLa revisión inicial quedó guardada. Ya puedes entregar el equipo.",
    L"La revisión inicial quedó guardada correctamente.\n\nCuando recuperes el equipo, abre Hardware Vault y elige “Revisar un equipo que me devolvieron”.",
    L"Equipo preparado", L"Comparando los componentes actuales con la revisión inicial…",
    L"Resultado de la comparación", L"No se detectaron cambios importantes en la información disponible.",
    L"Se encontraron diferencias. Revisa la explicación mostrada en la ventana.",
    L"No fue posible abrir la carpeta de revisiones.",
    L"FICHA DE IDENTIDAD DEL EQUIPO", L"========================================",
    L"Nombre del equipo", L"Arquitectura del análisis", L"Fecha de la revisión", L"Elementos identificados",
    L"Ubicación", L"Fabricante", L"Modelo", L"Identificador único", L"No disponible", L"No informado",
    L"Características", L"Confianza",
    L"Los datos provienen de Windows y del firmware del fabricante. “No disponible” no significa que falte una pieza.",
    L"TODO PARECE ESTAR IGUAL", L"HAY CAMBIOS QUE CONVIENE REVISAR", L"SE DETECTARON DIFERENCIAS IMPORTANTES",
    L"Revisión inicial", L"Revisión actual",
    L"Hardware Vault muestra diferencias técnicas disponibles; no determina por sí solo su causa.",
    L"No se detectaron cambios importantes en los componentes disponibles.", L"Ya no se encontró",
    L"Parece diferente", L"el identificador único no coincide", L"cambió el fabricante o modelo disponible",
    L"Componente nuevo detectado",
    L"Alta — Windows proporcionó un identificador único", L"Media — se comparan fabricante y modelo",
    L"Baja — Windows no proporcionó suficientes identificadores",
    L"Identidad del equipo", L"Procesador", L"Memoria RAM", L"Almacenamiento", L"Placa base", L"BIOS",
    L"Batería", L"Gráficos",
    L"Acciones rápidas", L"Resultado del análisis",
    L"Tus revisiones permanecen guardadas localmente en este equipo.", L"Listo para proteger tu equipo"
};

constexpr Table english = {
    L"Hardware Vault — Check your computer",
    L"Easily check whether your computer components have changed.",
    L"Prepare my computer", L"Check returned computer", L"View my reviews",
    L"Language", L"Español", L"English",
    L"Help", L"How to use Hardware Vault", L"How to use Hardware Vault",
    L"1. Before handing over your computer, select “Prepare my computer”.\n\n"
    L"2. Keep a copy of the review outside this computer.\n\n"
    L"3. When the computer is returned, select “Check returned computer”.\n\n"
    L"4. Review the differences and their confidence level.\n\n"
    L"Important: a technical difference alone does not prove that a component was intentionally replaced.",
    L"About Hardware Vault", L"About Hardware Vault",
    L"A simple application for recording and comparing your computer's components.",
    L"Author: chijure (Juan Reategui Solis)",
    L"Free software released under the GNU GPL v3.0 or later.",
    L"Protect your computer's identity\r\n\r\n1. Save a report before handing it over.\r\n2. Scan it again when it is returned.\r\n3. Hardware Vault will compare the available identifiers.\r\n\r\nSelect “Prepare my computer” to create the first report.",
    L"An initial review of the current components will be saved.\n\nDo this before handing over the computer and keep a copy elsewhere. Continue?",
    L"Prepare my computer", L"Scanning the computer components…\r\nThis may take a few seconds.",
    L"We could not complete the review.\r\n\r\n", L"Computer scan failed",
    L"The scan finished, but it could not be saved.\r\n\r\n", L"Could not save",
    L"\r\nThe initial review was saved. Your computer is ready to be handed over.",
    L"The initial review was saved successfully.\n\nWhen the computer is returned, open Hardware Vault and select “Check returned computer”.",
    L"Computer prepared", L"Comparing current components with the initial review…",
    L"Comparison result", L"No important changes were found in the available information.",
    L"Differences were found. Review the explanation shown in the window.",
    L"The review folder could not be opened.",
    L"COMPUTER IDENTITY REPORT", L"========================================",
    L"Computer name", L"Scan architecture", L"Review date", L"Identified items",
    L"Location", L"Manufacturer", L"Model", L"Unique identifier", L"Unavailable", L"Not reported",
    L"Details", L"Confidence",
    L"The data comes from Windows and manufacturer firmware. “Unavailable” does not mean a component is missing.",
    L"EVERYTHING APPEARS UNCHANGED", L"THERE ARE CHANGES TO REVIEW", L"IMPORTANT DIFFERENCES WERE FOUND",
    L"Initial review", L"Current review",
    L"Hardware Vault reports available technical differences; it cannot determine their cause by itself.",
    L"No important component changes were found.", L"No longer found",
    L"Appears different", L"the unique identifier does not match", L"the available manufacturer or model changed",
    L"New component detected",
    L"High — Windows provided a unique identifier", L"Medium — manufacturer and model are compared",
    L"Low — Windows did not provide enough identifiers",
    L"Computer identity", L"Processor", L"Memory", L"Storage", L"Motherboard", L"BIOS", L"Battery", L"Graphics",
    L"Quick actions", L"Scan result", L"Your reviews remain stored locally on this computer.",
    L"Ready to protect your computer"
};

}  // namespace

void initialize() {
    const LANGID id = GetUserDefaultUILanguage();
    active_language = PRIMARYLANGID(id) == LANG_SPANISH ? Language::spanish : Language::english;
}

void set_language(Language value) { active_language = value; }
Language language() { return active_language; }

const wchar_t* text(Id id) {
    const auto index = static_cast<std::size_t>(id);
    return active_language == Language::spanish ? spanish[index] : english[index];
}

const wchar_t* select(const wchar_t* spanish_text, const wchar_t* english_text) {
    return active_language == Language::spanish ? spanish_text : english_text;
}

std::wstring component_type(std::wstring_view stable_type) {
    if (stable_type == L"Identidad del equipo") return text(Id::type_computer);
    if (stable_type == L"Procesador") return text(Id::type_cpu);
    if (stable_type == L"Memoria RAM") return text(Id::type_memory);
    if (stable_type == L"Almacenamiento") return text(Id::type_storage);
    if (stable_type == L"Placa base") return text(Id::type_board);
    if (stable_type == L"BIOS") return text(Id::type_bios);
    if (stable_type == L"Batería" || stable_type == L"Bateria") return text(Id::type_battery);
    if (stable_type == L"Gráficos" || stable_type == L"Graficos") return text(Id::type_graphics);
    return std::wstring(stable_type);
}

}  // namespace hv::i18n
