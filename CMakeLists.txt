cmake_minimum_required(VERSION 3.20)

project(HardwareVault VERSION 0.0.10 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Hardware Vault MVP currently supports Windows only.")
endif()

add_executable(hardware-vault WIN32
    src/app/main.cpp
    src/core/comparison.cpp
    src/i18n/i18n.cpp
    src/platform/windows_inventory.cpp
    src/storage/repository.cpp
    resources/hardware-vault.rc
)

target_compile_features(hardware-vault PRIVATE cxx_std_20)
target_compile_definitions(hardware-vault PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_include_directories(hardware-vault PRIVATE src)

if(MSVC)
    target_compile_options(hardware-vault PRIVATE /W4 /permissive- /EHsc /utf-8)
    # The application manifest is embedded by resources/hardware-vault.rc.
    target_link_options(hardware-vault PRIVATE /SUBSYSTEM:WINDOWS /MANIFEST:NO)
endif()

target_link_libraries(hardware-vault PRIVATE
    comctl32
    ole32
    oleaut32
    shell32
    wbemuuid
)

install(TARGETS hardware-vault RUNTIME DESTINATION .)

include(CTest)
if(BUILD_TESTING)
    add_executable(hardware-vault-tests
        tests/comparison_tests.cpp
        src/core/comparison.cpp
        src/i18n/i18n.cpp
    )
    target_compile_features(hardware-vault-tests PRIVATE cxx_std_20)
    target_compile_definitions(hardware-vault-tests PRIVATE UNICODE _UNICODE NOMINMAX)
    target_include_directories(hardware-vault-tests PRIVATE src)
    if(MSVC)
        target_compile_options(hardware-vault-tests PRIVATE /W4 /permissive- /EHsc /utf-8)
    endif()
    add_test(NAME comparison-tests COMMAND hardware-vault-tests)
endif()
