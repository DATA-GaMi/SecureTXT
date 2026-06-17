cmake_minimum_required(VERSION 3.16)
project(SecureTXT VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)

if (MSVC)
    add_compile_options(/utf-8)
endif()

set(SECURETXT_DIST_DIR "${CMAKE_BINARY_DIR}/dist/$<CONFIG>")
set(SECURETXT_PACKAGE_DIR "${CMAKE_SOURCE_DIR}/SecureTXT-$<CONFIG>")

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets Network)
find_package(OpenSSL REQUIRED)

add_library(SecureTxtCrypto SHARED
    src/Crypto/ICryptoProvider.h
    src/Crypto/CryptoProviderRegistry.h
    src/Crypto/CryptoProviderRegistry.cpp
    src/Crypto/AesCbcCryptoProvider.h
    src/Crypto/AesCbcCryptoProvider.cpp
    src/Crypto/AesCtrCryptoProvider.h
    src/Crypto/AesCtrCryptoProvider.cpp
    src/Crypto/ChaCha20CryptoProvider.h
    src/Crypto/ChaCha20CryptoProvider.cpp
    src/Crypto/ChaCha20Poly1305CryptoProvider.h
    src/Crypto/ChaCha20Poly1305CryptoProvider.cpp
    src/Services/EncryptedDocumentService.h
    src/Services/EncryptedDocumentService.cpp
)
target_include_directories(SecureTxtCrypto PUBLIC src)
target_link_libraries(SecureTxtCrypto PUBLIC Qt5::Core OpenSSL::SSL OpenSSL::Crypto)
set_target_properties(SecureTxtCrypto PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${SECURETXT_DIST_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
)

add_library(SecureTxtMcp SHARED
    src/Mcp/McpController.h
    src/Mcp/McpController.cpp
    src/Mcp/McpServer.h
    src/Mcp/McpServer.cpp
)
target_include_directories(SecureTxtMcp PUBLIC src)
target_link_libraries(SecureTxtMcp PUBLIC Qt5::Core Qt5::Network SecureTxtCrypto)
set_target_properties(SecureTxtMcp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${SECURETXT_DIST_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
)

add_executable(SecureTxtMcpServer
    src/mcp_server_main.cpp
)
target_include_directories(SecureTxtMcpServer PRIVATE src)
target_link_libraries(SecureTxtMcpServer PRIVATE Qt5::Core Qt5::Network SecureTxtMcp SecureTxtCrypto)
set_target_properties(SecureTxtMcpServer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${SECURETXT_DIST_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
)

add_executable(SecureTXT WIN32
    src/main.cpp
    src/SecureTXT.rc
    src/assets.qrc
    src/MainWindow.h
    src/MainWindow.cpp
    src/EditorPage.h
    src/EditorPage.cpp
    src/PasswordDialog.h
    src/PasswordDialog.cpp
    src/FindReplaceDialog.h
    src/FindReplaceDialog.cpp
    src/SettingsDialog.h
    src/SettingsDialog.cpp
    src/WelcomeDialog.h
    src/WelcomeDialog.cpp
    src/Services/AppSettings.h
    src/Services/AppSettings.cpp
)

target_include_directories(SecureTXT PRIVATE src)
target_link_libraries(SecureTXT
    PRIVATE
    Qt5::Widgets
    Qt5::Network
    SecureTxtCrypto
    SecureTxtMcp
)
set_target_properties(SecureTXT PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${SECURETXT_DIST_DIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/artifacts/$<CONFIG>"
)

if (WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt
        HINTS
            "${CMAKE_PREFIX_PATH}/bin"
            "C:/Qt/5.15.2/msvc2019_64/bin"
    )

    get_target_property(OPENSSL_SSL_IMPORT OpenSSL::SSL IMPORTED_LOCATION_RELEASE)
    if (NOT OPENSSL_SSL_IMPORT)
        get_target_property(OPENSSL_SSL_IMPORT OpenSSL::SSL IMPORTED_LOCATION)
    endif()

    get_target_property(OPENSSL_CRYPTO_IMPORT OpenSSL::Crypto IMPORTED_LOCATION_RELEASE)
    if (NOT OPENSSL_CRYPTO_IMPORT)
        get_target_property(OPENSSL_CRYPTO_IMPORT OpenSSL::Crypto IMPORTED_LOCATION)
    endif()

    if (OPENSSL_SSL_IMPORT)
        get_filename_component(OPENSSL_LIB_DIR "${OPENSSL_SSL_IMPORT}" DIRECTORY)
        get_filename_component(OPENSSL_ROOT_DIR "${OPENSSL_LIB_DIR}/../../../.." ABSOLUTE)
    endif()

    if (OPENSSL_CRYPTO_IMPORT AND NOT OPENSSL_ROOT_DIR)
        get_filename_component(OPENSSL_LIB_DIR "${OPENSSL_CRYPTO_IMPORT}" DIRECTORY)
            get_filename_component(OPENSSL_ROOT_DIR "${OPENSSL_LIB_DIR}/../../../.." ABSOLUTE)
    endif()

    find_file(OPENSSL_SSL_RUNTIME
        NAMES libssl-3-x64.dll libssl-1_1-x64.dll
        HINTS
            "${OPENSSL_ROOT_DIR}/bin"
            "C:/Program Files/OpenSSL-Win64/bin"
    )

    find_file(OPENSSL_CRYPTO_RUNTIME
        NAMES libcrypto-3-x64.dll libcrypto-1_1-x64.dll
        HINTS
            "${OPENSSL_ROOT_DIR}/bin"
            "C:/Program Files/OpenSSL-Win64/bin"
    )

    get_target_property(QT5_NETWORK_RUNTIME Qt5::Network IMPORTED_LOCATION_RELEASE)
    if (NOT QT5_NETWORK_RUNTIME)
        get_target_property(QT5_NETWORK_RUNTIME Qt5::Network IMPORTED_LOCATION)
    endif()

    if (WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET SecureTXT POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --release
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                "$<TARGET_FILE:SecureTXT>"
            COMMENT "Deploying Qt runtime for SecureTXT"
        )
    endif()

    if (OPENSSL_SSL_RUNTIME)
        add_custom_command(TARGET SecureTXT POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_SSL_RUNTIME}"
                "$<TARGET_FILE_DIR:SecureTXT>"
            COMMENT "Copying OpenSSL SSL runtime"
        )
    endif()

    if (OPENSSL_CRYPTO_RUNTIME)
        add_custom_command(TARGET SecureTXT POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_CRYPTO_RUNTIME}"
                "$<TARGET_FILE_DIR:SecureTXT>"
            COMMENT "Copying OpenSSL Crypto runtime"
        )
    endif()

    if (QT5_NETWORK_RUNTIME)
        add_custom_command(TARGET SecureTXT POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT5_NETWORK_RUNTIME}"
                "$<TARGET_FILE_DIR:SecureTXT>"
            COMMENT "Copying Qt5Network runtime"
        )
    endif()

    add_custom_command(TARGET SecureTXT POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:SecureTXT>/iconengines"
        COMMAND ${CMAKE_COMMAND} -E remove_directory "$<TARGET_FILE_DIR:SecureTXT>/imageformats"
        COMMAND ${CMAKE_COMMAND} -E remove -f "$<TARGET_FILE_DIR:SecureTXT>/Qt5Svg.dll"
        COMMENT "Pruning unused Qt plugins for SecureTXT"
    )

    add_custom_target(SecureTXTCleanDist ALL
        DEPENDS SecureTXT SecureTxtCrypto SecureTxtMcp SecureTxtMcpServer
        COMMAND ${CMAKE_COMMAND} -E echo "SecureTXT runtime output: ${SECURETXT_DIST_DIR}"
    )

    add_custom_target(SecureTXTPackage ALL
        DEPENDS SecureTXT SecureTxtCrypto SecureTxtMcp SecureTxtMcpServer
        COMMAND ${CMAKE_COMMAND} -E remove_directory "${SECURETXT_PACKAGE_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${SECURETXT_PACKAGE_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${SECURETXT_DIST_DIR}" "${SECURETXT_PACKAGE_DIR}"
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -Command "Remove-Item -Path '${SECURETXT_PACKAGE_DIR}\\*.detxt','${SECURETXT_PACKAGE_DIR}\\*.demd' -Force -ErrorAction SilentlyContinue"
        COMMAND ${CMAKE_COMMAND} -E echo "SecureTXT package output: ${SECURETXT_PACKAGE_DIR}"
    )
endif()
