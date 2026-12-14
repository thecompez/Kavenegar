cmake_minimum_required(VERSION 3.30)
project(Kavenegar VERSION 1.0.0 LANGUAGES CXX)

find_package(CURL 7.85 REQUIRED)
add_library(kavenegar STATIC)
add_library(Kavenegar::Sdk ALIAS kavenegar)
target_compile_features(kavenegar PUBLIC cxx_std_23)
set_target_properties(kavenegar PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_sources(kavenegar
    PUBLIC FILE_SET CXX_MODULES FILES
        src/kavenegar/sdk.cppm
    PRIVATE
        src/kavenegar/json.cpp
        src/kavenegar/sdk.cpp
        src/kavenegar/curl_transport.cpp
)
target_link_libraries(kavenegar PRIVATE CURL::libcurl)
# Static curl packages may require additional transitive system libraries.
if(UNIX)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(CURL_LINK QUIET IMPORTED_TARGET libcurl)
        if(TARGET PkgConfig::CURL_LINK)
            target_link_libraries(kavenegar PRIVATE PkgConfig::CURL_LINK)
        endif()
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(test IN ITEMS sdk rest json)
        add_executable(kavenegar_${test}_tests tests/${test}_tests.cpp)
        target_link_libraries(kavenegar_${test}_tests PRIVATE Kavenegar::Sdk)
        set_target_properties(kavenegar_${test}_tests PROPERTIES
            CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
        add_test(NAME kavenegar_${test} COMMAND kavenegar_${test}_tests)
    endforeach()
endif()
