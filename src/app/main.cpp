#include "core/comparison.h"
#include "platform/windows_inventory.h"
#include "storage/repository.h"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>

#include <filesystem>
#include <sstream>
#include <string>

namespace {

constexpr wchar_t kWindowClass[] = L"HardwareVaultMainWindow";
constexpr int kPrepareButton = 1001;
constexpr int kReviewButton = 1002;
constexpr int kHistoryButton = 1003;

HWND g_title = nullptr;
HWND g_subtitle = nullptr;
HWND g_prepare = nullptr;
HWND g_review = nullptr;
HWND g_history = nullptr;
HWND g_status = nullptr;
HFONT g_title_font = nullptr;
HFONT g_body_font = nullptr;
HBRUSH g_background = nullptr;

void set_status(const std::wstring& text) {
    SetWindowTextW(g_status, text.c_str());
    UpdateWindow(g_status);
}

std::wstring snapshot_summary(const hv::Snapshot& snapshot) {
    std::wostringstream text;
    text << L"FICHA DE IDENTIDAD DEL EQUIPO\r\n";
    text << L"========================================\r\n";
    text << L"Nombre del equipo: " << snapshot.computer_name << L"\r\n";
    text << L"Arquitectura del análisis: " << snapshot.architecture << L"\r\n";
    text << L"Fecha de la revisión: " << snapshot.created_at << L"\r\n";
    text << L"Elementos identificados: " << snapshot.components.size() << L"\r\n\r\n";
    for (const auto& component : snapshot.components) {
        text << L"[ " << component.type << L" ]\r\n";
        if (!component.slot.empty()) text << L"Ubicación: " << component.slot << L"\r\n";
        text << L"Fabricante: " << (component.manufacturer.empty() ? L"No informado" : component.manufacturer) << L"\r\n";
        text << L"Modelo: " << (component.model.empty() ? L"No informado" : component.model) << L"\r\n";
        text << L"Identificador único: " << (component.serial.empty() ? L"No disponible" : component.serial) << L"\r\n";
        if (!component.details.empty()) text << L"Características: " << component.details << L"\r\n";
        text << L"Confianza: " << hv::component_confidence(component) << L"\r\n";
        text << L"----------------------------------------\r\n\r\n";
    }
    text << L"Los datos provienen de Windows y del firmware del fabricante. “No disponible” no significa que falte una pieza.";
    return text.str();
}

void prepare_computer(HWND owner) {
    const int answer = MessageBoxW(
        owner,
        L"Se guardará una revisión inicial de los componentes actuales.\n\n"
        L"Hazlo antes de entregar el equipo y conserva una copia fuera de esta computadora. ¿Continuar?",
        L"Preparar mi equipo", MB_ICONINFORMATION | MB_OKCANCEL);
    if (answer != IDOK) return;

    EnableWindow(g_prepare, FALSE);
    EnableWindow(g_review, FALSE);
    set_status(L"Analizando los componentes del equipo…\r\nEsto puede tardar unos segundos.");

    const hv::CollectionResult collected = hv::collect_windows_inventory();
    if (!collected.success) {
        set_status(L"No pudimos completar la revisión.\r\n\r\n" + collected.error);
        MessageBoxW(owner, collected.error.c_str(), L"No se pudo analizar el equipo", MB_ICONERROR);
    } else {
        std::wstring error;
        if (!hv::save_baseline(collected.snapshot, error)) {
            set_status(L"El análisis terminó, pero no se pudo guardar.\r\n\r\n" + error);
            MessageBoxW(owner, error.c_str(), L"No se pudo guardar", MB_ICONERROR);
        } else {
            set_status(snapshot_summary(collected.snapshot) +
                       L"\r\nLa revisión inicial quedó guardada. Ya puedes entregar el equipo.");
            MessageBoxW(
                owner,
                L"La revisión inicial quedó guardada correctamente.\n\n"
                L"Cuando recuperes el equipo, abre Hardware Vault y elige “Revisar un equipo que me devolvieron”.",
                L"Equipo preparado", MB_ICONINFORMATION | MB_OK);
        }
    }
    EnableWindow(g_prepare, TRUE);
    EnableWindow(g_review, TRUE);
}

std::wstring comparison_text(const hv::Snapshot& baseline, const hv::Snapshot& current,
                             const hv::ComparisonResult& comparison) {
    std::wostringstream text;
    switch (comparison.status) {
        case hv::ComparisonStatus::unchanged:
            text << L"TODO PARECE ESTAR IGUAL\r\n";
            break;
        case hv::ComparisonStatus::review:
            text << L"HAY CAMBIOS QUE CONVIENE REVISAR\r\n";
            break;
        case hv::ComparisonStatus::changed:
            text << L"SE DETECTARON DIFERENCIAS IMPORTANTES\r\n";
            break;
    }
    text << L"\r\nRevisión inicial: " << baseline.created_at;
    text << L"\r\nRevisión actual: " << current.created_at << L"\r\n\r\n";
    for (const auto& message : comparison.messages) {
        text << L"• " << message << L"\r\n";
    }
    text << L"\r\nHardware Vault muestra diferencias técnicas disponibles; no determina por sí solo su causa.";
    return text.str();
}

void review_returned_computer(HWND owner) {
    std::wstring error;
    const auto baseline = hv::load_baseline(error);
    if (!baseline) {
        set_status(error);
        MessageBoxW(owner, error.c_str(), L"Falta la revisión inicial", MB_ICONWARNING);
        return;
    }

    EnableWindow(g_prepare, FALSE);
    EnableWindow(g_review, FALSE);
    set_status(L"Comparando los componentes actuales con la revisión inicial…");
    const hv::CollectionResult collected = hv::collect_windows_inventory();
    if (!collected.success) {
        set_status(L"No pudimos completar la revisión.\r\n\r\n" + collected.error);
        MessageBoxW(owner, collected.error.c_str(), L"No se pudo analizar el equipo", MB_ICONERROR);
    } else {
        const hv::ComparisonResult comparison = hv::compare_snapshots(*baseline, collected.snapshot);
        std::wstring save_error;
        hv::save_review(collected.snapshot, save_error);
        set_status(comparison_text(*baseline, collected.snapshot, comparison));

        UINT icon = MB_ICONINFORMATION;
        if (comparison.status == hv::ComparisonStatus::review) icon = MB_ICONWARNING;
        if (comparison.status == hv::ComparisonStatus::changed) icon = MB_ICONEXCLAMATION;
        MessageBoxW(owner,
                    comparison.status == hv::ComparisonStatus::unchanged
                        ? L"No se detectaron cambios importantes en la información disponible."
                        : L"Se encontraron diferencias. Revisa la explicación mostrada en la ventana.",
                    L"Resultado de la comparación", icon | MB_OK);
    }
    EnableWindow(g_prepare, TRUE);
    EnableWindow(g_review, TRUE);
}

void open_history(HWND owner) {
    const auto folder = hv::data_directory() / L"revisiones";
    std::error_code error;
    std::filesystem::create_directories(folder, error);
    if (error || reinterpret_cast<INT_PTR>(ShellExecuteW(owner, L"open", folder.c_str(), nullptr, nullptr,
                                                         SW_SHOWNORMAL)) <= 32) {
        MessageBoxW(owner, L"No fue posible abrir la carpeta de revisiones.", L"Hardware Vault", MB_ICONERROR);
    }
}

void layout(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    const int margin = 28;
    const int button_gap = 12;
    const int button_width = (width - (margin * 2) - (button_gap * 2)) / 3;

    MoveWindow(g_title, margin, 22, width - margin * 2, 38, TRUE);
    MoveWindow(g_subtitle, margin, 62, width - margin * 2, 42, TRUE);
    MoveWindow(g_prepare, margin, 116, button_width, 46, TRUE);
    MoveWindow(g_review, margin + button_width + button_gap, 116, button_width, 46, TRUE);
    MoveWindow(g_history, margin + (button_width + button_gap) * 2, 116, button_width, 46, TRUE);
    MoveWindow(g_status, margin, 180, width - margin * 2, height - 206, TRUE);
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE: {
            g_title = CreateWindowW(L"STATIC", L"Hardware Vault", WS_CHILD | WS_VISIBLE,
                                    0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_subtitle = CreateWindowW(
                L"STATIC", L"Comprueba de forma sencilla si los componentes de tu equipo cambiaron.",
                WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_prepare = CreateWindowW(L"BUTTON", L"Preparar mi equipo", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                      0, 0, 0, 0, window,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPrepareButton)), nullptr, nullptr);
            g_review = CreateWindowW(L"BUTTON", L"Revisar equipo devuelto", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                     0, 0, 0, 0, window,
                                     reinterpret_cast<HMENU>(static_cast<INT_PTR>(kReviewButton)), nullptr, nullptr);
            g_history = CreateWindowW(L"BUTTON", L"Ver mis revisiones", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                      0, 0, 0, 0, window,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHistoryButton)), nullptr, nullptr);
            g_status = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT",
                L"Protege la identidad de tu equipo\r\n\r\n"
                L"1. Guarda una ficha antes de entregarlo.\r\n"
                L"2. Vuelve a analizarlo cuando te lo devuelvan.\r\n"
                L"3. Hardware Vault comparará los identificadores disponibles.\r\n\r\n"
                L"Pulsa “Preparar mi equipo” para crear la primera ficha.",
                WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                0, 0, 0, 0, window, nullptr, nullptr, nullptr);

            g_title_font = CreateFontW(-28, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                       DEFAULT_PITCH, L"Segoe UI");
            g_body_font = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                      DEFAULT_PITCH, L"Segoe UI");
            SendMessageW(g_title, WM_SETFONT, reinterpret_cast<WPARAM>(g_title_font), TRUE);
            for (HWND control : {g_subtitle, g_prepare, g_review, g_history, g_status}) {
                SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_body_font), TRUE);
            }
            return 0;
        }
        case WM_SIZE:
            layout(window);
            return 0;
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case kPrepareButton: prepare_computer(window); return 0;
                case kReviewButton: review_returned_computer(window); return 0;
                case kHistoryButton: open_history(window); return 0;
            }
            break;
        case WM_CTLCOLORSTATIC: {
            auto dc = reinterpret_cast<HDC>(wparam);
            SetBkColor(dc, RGB(248, 249, 251));
            return reinterpret_cast<LRESULT>(g_background);
        }
        case WM_DESTROY:
            DeleteObject(g_title_font);
            DeleteObject(g_body_font);
            DeleteObject(g_background);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    g_background = CreateSolidBrush(RGB(248, 249, 251));

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    window_class.hbrBackground = g_background;
    window_class.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&window_class)) return 1;

    const HWND window = CreateWindowExW(
        0, kWindowClass, L"Hardware Vault — Revisa tu equipo",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
        nullptr, nullptr, instance, nullptr);
    if (window == nullptr) return 1;

    ShowWindow(window, show_command);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
