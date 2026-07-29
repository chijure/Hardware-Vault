#pragma once

#include <string>
#include <string_view>

namespace hv::i18n {

enum class Language { spanish, english };

enum class Id {
    app_title,
    app_subtitle,
    prepare_button,
    review_button,
    history_button,
    language_menu,
    spanish,
    english,
    help_menu,
    how_to_use_item,
    how_to_use_title,
    how_to_use_message,
    about_item,
    about_title,
    about_description,
    about_author,
    about_license,
    welcome,
    prepare_question,
    prepare_title,
    analyzing,
    analysis_failed,
    analysis_failed_title,
    save_failed,
    save_failed_title,
    baseline_saved_suffix,
    baseline_saved_message,
    baseline_saved_title,
    comparing,
    comparison_title,
    comparison_same_message,
    comparison_changes_message,
    open_folder_failed,
    identity_title,
    separator,
    computer_name,
    analysis_architecture,
    review_date,
    identified_elements,
    location,
    manufacturer,
    model,
    unique_identifier,
    unavailable,
    not_reported,
    features,
    confidence,
    data_notice,
    status_same,
    status_review,
    status_changed,
    initial_review,
    current_review,
    comparison_notice,
    no_changes,
    no_longer_found,
    appears_different,
    unique_id_mismatch,
    model_mismatch,
    new_component,
    confidence_high,
    confidence_medium,
    confidence_low,
    type_computer,
    type_cpu,
    type_memory,
    type_storage,
    type_board,
    type_bios,
    type_battery,
    type_graphics,
    quick_actions,
    report_section,
    privacy_note,
    ready_status,
    count
};

void initialize();
void set_language(Language language);
Language language();
const wchar_t* text(Id id);
const wchar_t* select(const wchar_t* spanish_text, const wchar_t* english_text);
std::wstring component_type(std::wstring_view stable_type);

}  // namespace hv::i18n
