#include "core/comparison.h"
#include "i18n/i18n.h"
#include "platform/windows_inventory.h"
#include "storage/repository.h"
#include "version.h"
#include "../../resources/resource.h"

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
constexpr int kSpanishLanguage = 1101;
constexpr int kEnglishLanguage = 1102;
constexpr int kHowToUseCommand = 1200;
constexpr int kAboutCommand = 1201;

HWND g_title = nullptr;
HWND g_subtitle = nullptr;
HWND g_prepare = nullptr;
HWND g_review = nullptr;
HWND g_history = nullptr;
HWND g_status = nullptr;
HWND g_quick_actions = nullptr;
HWND g_report_title = nullptr;
HWND g_privacy = nullptr;
HWND g_footer = nullptr;
HFONT g_title_font = nullptr;
HFONT g_body_font = nullptr;
HFONT g_section_font = nullptr;
HFONT g_small_font = nullptr;
HBRUSH g_background = nullptr;
HBRUSH g_card_background = nullptr;

constexpr COLORREF kBackgroundColor = RGB(242, 245, 249);
constexpr COLORREF kCardColor = RGB(255, 255, 255);
constexpr COLORREF kHeaderColor = RGB(25, 74, 138);
constexpr COLORREF kPrimaryColor = RGB(29, 105, 190);
constexpr COLORREF kPrimaryDarkColor = RGB(20, 77, 142);
constexpr COLORREF kTextColor = RGB(31, 42, 55);
constexpr COLORREF kMutedColor = RGB(95, 107, 122);

const wchar_t* tr(hv::i18n::Id id) { return hv::i18n::text(id); }

void set_status(const std::wstring& text) {
    SetWindowTextW(g_status, text.c_str());
    UpdateWindow(g_status);
}

void show_about(HWND owner) {
    std::wstring message = std::wstring(L"Hardware Vault ") + HV_VERSION_STRING +
                           L"\n\n" + tr(hv::i18n::Id::about_description) +
                           L"\n\n" + tr(hv::i18n::Id::about_author) +
                           L"\n\n" + tr(hv::i18n::Id::about_license) +
                           L"\n\nCopyright © 2026 chijure (Juan Reategui Solis)";
    MessageBoxW(owner, message.c_str(), tr(hv::i18n::Id::about_title),
                MB_OK | MB_ICONINFORMATION);
}

void show_how_to_use(HWND owner) {
    MessageBoxW(owner, tr(hv::i18n::Id::how_to_use_message),
                tr(hv::i18n::Id::how_to_use_title), MB_OK | MB_ICONINFORMATION);
}

std::wstring snapshot_summary(const hv::Snapshot& snapshot) {
    std::wostringstream text;
    text << tr(hv::i18n::Id::identity_title) << L"\r\n";
    text << tr(hv::i18n::Id::separator) << L"\r\n";
    text << tr(hv::i18n::Id::computer_name) << L": " << snapshot.computer_name << L"\r\n";
    text << tr(hv::i18n::Id::analysis_architecture) << L": " << snapshot.architecture << L"\r\n";
    text << tr(hv::i18n::Id::review_date) << L": " << snapshot.created_at << L"\r\n";
    text << tr(hv::i18n::Id::identified_elements) << L": " << snapshot.components.size() << L"\r\n\r\n";
    for (const auto& component : snapshot.components) {
        text << L"[ " << hv::i18n::component_type(component.type) << L" ]\r\n";
        if (!component.slot.empty()) text << tr(hv::i18n::Id::location) << L": " << component.slot << L"\r\n";
        text << tr(hv::i18n::Id::manufacturer) << L": "
             << (component.manufacturer.empty() ? tr(hv::i18n::Id::not_reported) : component.manufacturer.c_str()) << L"\r\n";
        text << tr(hv::i18n::Id::model) << L": "
             << (component.model.empty() ? tr(hv::i18n::Id::not_reported) : component.model.c_str()) << L"\r\n";
        text << tr(hv::i18n::Id::unique_identifier) << L": "
             << (component.serial.empty() ? tr(hv::i18n::Id::unavailable) : component.serial.c_str()) << L"\r\n";
        if (!component.details.empty()) text << tr(hv::i18n::Id::features) << L": " << component.details << L"\r\n";
        text << tr(hv::i18n::Id::confidence) << L": " << hv::component_confidence(component) << L"\r\n";
        text << L"----------------------------------------\r\n\r\n";
    }
    text << tr(hv::i18n::Id::data_notice);
    return text.str();
}

void prepare_computer(HWND owner) {
    const int answer = MessageBoxW(
        owner, tr(hv::i18n::Id::prepare_question), tr(hv::i18n::Id::prepare_title),
        MB_ICONINFORMATION | MB_OKCANCEL);
    if (answer != IDOK) return;

    EnableWindow(g_prepare, FALSE);
    EnableWindow(g_review, FALSE);
    set_status(tr(hv::i18n::Id::analyzing));

    const hv::CollectionResult collected = hv::collect_windows_inventory();
    if (!collected.success) {
        set_status(std::wstring(tr(hv::i18n::Id::analysis_failed)) + collected.error);
        MessageBoxW(owner, collected.error.c_str(), tr(hv::i18n::Id::analysis_failed_title), MB_ICONERROR);
    } else {
        std::wstring error;
        if (!hv::save_baseline(collected.snapshot, error)) {
            set_status(std::wstring(tr(hv::i18n::Id::save_failed)) + error);
            MessageBoxW(owner, error.c_str(), tr(hv::i18n::Id::save_failed_title), MB_ICONERROR);
        } else {
            set_status(snapshot_summary(collected.snapshot) + tr(hv::i18n::Id::baseline_saved_suffix));
            MessageBoxW(owner, tr(hv::i18n::Id::baseline_saved_message),
                        tr(hv::i18n::Id::baseline_saved_title), MB_ICONINFORMATION | MB_OK);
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
            text << tr(hv::i18n::Id::status_same) << L"\r\n";
            break;
        case hv::ComparisonStatus::review:
            text << tr(hv::i18n::Id::status_review) << L"\r\n";
            break;
        case hv::ComparisonStatus::changed:
            text << tr(hv::i18n::Id::status_changed) << L"\r\n";
            break;
    }
    text << L"\r\n" << tr(hv::i18n::Id::initial_review) << L": " << baseline.created_at;
    text << L"\r\n" << tr(hv::i18n::Id::current_review) << L": " << current.created_at << L"\r\n\r\n";
    for (const auto& message : comparison.messages) {
        text << L"• " << message << L"\r\n";
    }
    text << L"\r\n" << tr(hv::i18n::Id::comparison_notice);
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
    set_status(tr(hv::i18n::Id::comparing));
    const hv::CollectionResult collected = hv::collect_windows_inventory();
    if (!collected.success) {
        set_status(std::wstring(tr(hv::i18n::Id::analysis_failed)) + collected.error);
        MessageBoxW(owner, collected.error.c_str(), tr(hv::i18n::Id::analysis_failed_title), MB_ICONERROR);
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
                        ? tr(hv::i18n::Id::comparison_same_message)
                        : tr(hv::i18n::Id::comparison_changes_message),
                    tr(hv::i18n::Id::comparison_title), icon | MB_OK);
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
        MessageBoxW(owner, tr(hv::i18n::Id::open_folder_failed), L"Hardware Vault", MB_ICONERROR);
    }
}

void layout(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    const int margin = 34;
    const int button_gap = 12;
    const int button_width = (width - (margin * 2) - (button_gap * 2)) / 3;

    MoveWindow(g_title, margin, 18, width - margin * 2, 38, TRUE);
    MoveWindow(g_subtitle, margin, 57, width - margin * 2, 30, TRUE);
    MoveWindow(g_quick_actions, margin, 122, width - margin * 2, 26, TRUE);
    MoveWindow(g_prepare, margin, 156, button_width, 48, TRUE);
    MoveWindow(g_review, margin + button_width + button_gap, 156, button_width, 48, TRUE);
    MoveWindow(g_history, margin + (button_width + button_gap) * 2, 156, button_width, 48, TRUE);
    MoveWindow(g_report_title, margin, 224, width - margin * 2, 28, TRUE);
    MoveWindow(g_status, margin, 258, width - margin * 2, height - 338, TRUE);
    MoveWindow(g_privacy, margin, height - 64, width - margin * 2 - 180, 24, TRUE);
    MoveWindow(g_footer, width - margin - 170, height - 64, 170, 24, TRUE);
}

void draw_action_button(const DRAWITEMSTRUCT& item) {
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool primary = item.CtlID == kPrepareButton;

    RECT rect = item.rcItem;
    COLORREF fill = primary ? (pressed ? kPrimaryDarkColor : kPrimaryColor)
                            : (pressed ? RGB(226, 234, 244) : kCardColor);
    COLORREF border = primary ? fill : RGB(185, 199, 216);
    COLORREF foreground = primary ? RGB(255, 255, 255) : kPrimaryDarkColor;
    if (disabled) {
        fill = RGB(226, 230, 235);
        border = RGB(206, 212, 220);
        foreground = RGB(130, 140, 152);
    }

    HBRUSH fill_brush = CreateSolidBrush(fill);
    HPEN border_pen = CreatePen(PS_SOLID, 1, border);
    const auto old_brush = SelectObject(item.hDC, fill_brush);
    const auto old_pen = SelectObject(item.hDC, border_pen);
    RoundRect(item.hDC, rect.left, rect.top, rect.right, rect.bottom, 10, 10);
    SelectObject(item.hDC, old_brush);
    SelectObject(item.hDC, old_pen);
    DeleteObject(fill_brush);
    DeleteObject(border_pen);

    wchar_t label[128]{};
    GetWindowTextW(item.hwndItem, label, 128);
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, foreground);
    SelectObject(item.hDC, g_body_font);
    if (pressed) OffsetRect(&rect, 0, 1);
    DrawTextW(item.hDC, label, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if ((item.itemState & ODS_FOCUS) != 0) {
        InflateRect(&rect, -5, -5);
        DrawFocusRect(item.hDC, &rect);
    }
}

void refresh_language(HWND window) {
    SetWindowTextW(window, tr(hv::i18n::Id::app_title));
    SetWindowTextW(g_title, L"Hardware Vault");
    SetWindowTextW(g_subtitle, tr(hv::i18n::Id::app_subtitle));
    SetWindowTextW(g_prepare, tr(hv::i18n::Id::prepare_button));
    SetWindowTextW(g_review, tr(hv::i18n::Id::review_button));
    SetWindowTextW(g_history, tr(hv::i18n::Id::history_button));
    SetWindowTextW(g_quick_actions, tr(hv::i18n::Id::quick_actions));
    SetWindowTextW(g_report_title, tr(hv::i18n::Id::report_section));
    SetWindowTextW(g_privacy, tr(hv::i18n::Id::privacy_note));
    const std::wstring footer = std::wstring(L"Hardware Vault ") + HV_VERSION_STRING;
    SetWindowTextW(g_footer, footer.c_str());
    set_status(tr(hv::i18n::Id::welcome));

    HMENU menu = GetMenu(window);
    if (menu != nullptr) {
        ModifyMenuW(menu, 0, MF_BYPOSITION | MF_POPUP,
                    reinterpret_cast<UINT_PTR>(GetSubMenu(menu, 0)), tr(hv::i18n::Id::language_menu));
        HMENU language_menu = GetSubMenu(menu, 0);
        ModifyMenuW(language_menu, kSpanishLanguage, MF_BYCOMMAND | MF_STRING,
                    kSpanishLanguage, tr(hv::i18n::Id::spanish));
        ModifyMenuW(language_menu, kEnglishLanguage, MF_BYCOMMAND | MF_STRING,
                    kEnglishLanguage, tr(hv::i18n::Id::english));
        CheckMenuRadioItem(language_menu, kSpanishLanguage, kEnglishLanguage,
                           hv::i18n::language() == hv::i18n::Language::spanish
                               ? kSpanishLanguage : kEnglishLanguage,
                           MF_BYCOMMAND);
        HMENU help_menu = GetSubMenu(menu, 1);
        ModifyMenuW(menu, 1, MF_BYPOSITION | MF_POPUP,
                    reinterpret_cast<UINT_PTR>(help_menu), tr(hv::i18n::Id::help_menu));
        ModifyMenuW(help_menu, kHowToUseCommand, MF_BYCOMMAND | MF_STRING,
                    kHowToUseCommand, tr(hv::i18n::Id::how_to_use_item));
        ModifyMenuW(help_menu, kAboutCommand, MF_BYCOMMAND | MF_STRING,
                    kAboutCommand, tr(hv::i18n::Id::about_item));
        DrawMenuBar(window);
    }
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
        case WM_CREATE: {
            g_title = CreateWindowW(L"STATIC", L"Hardware Vault", WS_CHILD | WS_VISIBLE,
                                    0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_subtitle = CreateWindowW(
                L"STATIC", L"Comprueba de forma sencilla si los componentes de tu equipo cambiaron.",
                WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_quick_actions = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                             0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_report_title = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                            0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_privacy = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                      0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_footer = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_RIGHT,
                                     0, 0, 0, 0, window, nullptr, nullptr, nullptr);
            g_prepare = CreateWindowW(L"BUTTON", L"Preparar mi equipo",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                      0, 0, 0, 0, window,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kPrepareButton)), nullptr, nullptr);
            g_review = CreateWindowW(L"BUTTON", L"Revisar equipo devuelto",
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                     0, 0, 0, 0, window,
                                     reinterpret_cast<HMENU>(static_cast<INT_PTR>(kReviewButton)), nullptr, nullptr);
            g_history = CreateWindowW(L"BUTTON", L"Ver mis revisiones",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                                      0, 0, 0, 0, window,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kHistoryButton)), nullptr, nullptr);
            g_status = CreateWindowExW(
                WS_EX_STATICEDGE, L"EDIT",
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
            g_section_font = CreateFontW(-18, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                         OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                         DEFAULT_PITCH, L"Segoe UI");
            g_small_font = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                       DEFAULT_PITCH, L"Segoe UI");
            SendMessageW(g_title, WM_SETFONT, reinterpret_cast<WPARAM>(g_title_font), TRUE);
            for (HWND control : {g_subtitle, g_prepare, g_review, g_history, g_status}) {
                SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_body_font), TRUE);
            }
            for (HWND control : {g_quick_actions, g_report_title}) {
                SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_section_font), TRUE);
            }
            for (HWND control : {g_privacy, g_footer}) {
                SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_small_font), TRUE);
            }
            HMENU menu = CreateMenu();
            HMENU language_menu = CreatePopupMenu();
            AppendMenuW(language_menu, MF_STRING, kSpanishLanguage, tr(hv::i18n::Id::spanish));
            AppendMenuW(language_menu, MF_STRING, kEnglishLanguage, tr(hv::i18n::Id::english));
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(language_menu),
                        tr(hv::i18n::Id::language_menu));
            HMENU help_menu = CreatePopupMenu();
            AppendMenuW(help_menu, MF_STRING, kHowToUseCommand, tr(hv::i18n::Id::how_to_use_item));
            AppendMenuW(help_menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(help_menu, MF_STRING, kAboutCommand, tr(hv::i18n::Id::about_item));
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help_menu),
                        tr(hv::i18n::Id::help_menu));
            SetMenu(window, menu);
            refresh_language(window);
            return 0;
        }
        case WM_SIZE:
            layout(window);
            return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
            info->ptMinTrackSize.x = 760;
            info->ptMinTrackSize.y = 600;
            return 0;
        }
        case WM_DRAWITEM:
            if (wparam == kPrepareButton || wparam == kReviewButton || wparam == kHistoryButton) {
                draw_action_button(*reinterpret_cast<DRAWITEMSTRUCT*>(lparam));
                return TRUE;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(window, &paint);
            RECT client{};
            GetClientRect(window, &client);
            HBRUSH header = CreateSolidBrush(kHeaderColor);
            RECT header_rect{0, 0, client.right, 106};
            FillRect(dc, &header_rect, header);
            DeleteObject(header);
            HPEN accent = CreatePen(PS_SOLID, 3, kPrimaryColor);
            const auto old_pen = SelectObject(dc, accent);
            MoveToEx(dc, 34, 252, nullptr);
            LineTo(dc, client.right - 34, 252);
            SelectObject(dc, old_pen);
            DeleteObject(accent);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_COMMAND:
            switch (LOWORD(wparam)) {
                case kPrepareButton: prepare_computer(window); return 0;
                case kReviewButton: review_returned_computer(window); return 0;
                case kHistoryButton: open_history(window); return 0;
                case kSpanishLanguage:
                    hv::i18n::set_language(hv::i18n::Language::spanish);
                    refresh_language(window);
                    return 0;
                case kEnglishLanguage:
                    hv::i18n::set_language(hv::i18n::Language::english);
                    refresh_language(window);
                    return 0;
                case kAboutCommand:
                    show_about(window);
                    return 0;
                case kHowToUseCommand:
                    show_how_to_use(window);
                    return 0;
            }
            break;
        case WM_CTLCOLORSTATIC: {
            auto dc = reinterpret_cast<HDC>(wparam);
            const HWND control = reinterpret_cast<HWND>(lparam);
            if (control == g_title || control == g_subtitle) {
                SetTextColor(dc, RGB(255, 255, 255));
                SetBkMode(dc, TRANSPARENT);
                return reinterpret_cast<LRESULT>(GetStockObject(NULL_BRUSH));
            }
            if (control == g_status) {
                SetTextColor(dc, kTextColor);
                SetBkColor(dc, kCardColor);
                return reinterpret_cast<LRESULT>(g_card_background);
            }
            SetTextColor(dc, control == g_privacy || control == g_footer ? kMutedColor : kTextColor);
            SetBkColor(dc, kBackgroundColor);
            return reinterpret_cast<LRESULT>(g_background);
        }
        case WM_DESTROY:
            DeleteObject(g_title_font);
            DeleteObject(g_body_font);
            DeleteObject(g_section_font);
            DeleteObject(g_small_font);
            DeleteObject(g_background);
            DeleteObject(g_card_background);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    hv::i18n::initialize();
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    g_background = CreateSolidBrush(kBackgroundColor);
    g_card_background = CreateSolidBrush(kCardColor);

    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_HARDWARE_VAULT));
    window_class.hIconSm = window_class.hIcon;
    window_class.hbrBackground = g_background;
    window_class.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&window_class)) return 1;

    const HWND window = CreateWindowExW(
        0, kWindowClass, tr(hv::i18n::Id::app_title),
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 980, 720,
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
