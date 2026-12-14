cmake_minimum_required(VERSION 4.4)
project(Kavenegar VERSION 1.0.0 LANGUAGES CXX)

include(cmake/RequireReflection.cmake)
find_package(CURL 7.85 REQUIRED)

add_library(kavenegar STATIC)
add_library(Kavenegar::Sdk ALIAS kavenegar)
target_compile_features(kavenegar PUBLIC cxx_std_26)
target_compile_options(kavenegar PUBLIC -freflection)
set_target_properties(kavenegar PROPERTIES
    CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON
)
target_sources(kavenegar
    PUBLIC FILE_SET CXX_MODULES FILES
        src/kavenegar/json/json.cppm
        src/kavenegar/model/model.cppm
        src/kavenegar/transport/transport.cppm
        src/kavenegar/sdk/sdk.cppm
    PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
        src/kavenegar/codec/codec.cppm
        src/kavenegar/rest/rest.cppm
    PRIVATE
        src/kavenegar/json/json.cpp
        src/kavenegar/transport/curl_transport.cpp
        src/kavenegar/codec/codec.cpp
        src/kavenegar/rest/rest.cpp
        src/kavenegar/sdk/sdk.cpp
)
target_link_libraries(kavenegar PRIVATE CURL::libcurl)
if(UNIX)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(CURL_LINK QUIET IMPORTED_TARGET libcurl)
        if(TARGET PkgConfig::CURL_LINK)
            target_link_libraries(kavenegar PRIVATE PkgConfig::CURL_LINK)
        endif()
    endif()
endif()

option(KAVENEGAR_BUILD_DOCS "Generate API documentation with Doxygen" OFF)
if(KAVENEGAR_BUILD_DOCS)
    find_package(Doxygen REQUIRED)
    configure_file(docs/Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile @ONLY)
    add_custom_target(kavenegar_docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
        COMMENT "Generating Kavenegar public API documentation"
        VERBATIM)
endif()

include(CTest)
if(BUILD_TESTING)
    add_test(NAME kavenegar_architecture COMMAND ${CMAKE_COMMAND}
        -DROOT=${CMAKE_CURRENT_SOURCE_DIR} -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/architecture.cmake)
    foreach(test IN ITEMS sdk rest json reflection)
        add_executable(kavenegar_${test}_tests tests/${test}_tests.cpp)
        target_link_libraries(kavenegar_${test}_tests PRIVATE Kavenegar::Sdk)
        set_target_properties(kavenegar_${test}_tests PROPERTIES
            CXX_STANDARD 26 CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        add_test(NAME kavenegar_${test} COMMAND kavenegar_${test}_tests)
    endforeach()
endif()
