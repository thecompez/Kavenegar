cmake_minimum_required(VERSION 4.4)
project(Kavenegar VERSION 1.0.0 LANGUAGES CXX)

include(cmake/RequireReflection.cmake)
include(cmake/RequirePublicAbi.cmake)
if(NOT KAVENEGAR_LIBSTDCXX_ABI)
    message(FATAL_ERROR "Kavenegar requires the default libstdc++ C++11 ABI (_GLIBCXX_USE_CXX11_ABI=1).")
endif()
find_package(CURL 7.85 REQUIRED)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# One static implementation archive; headers are its only public declaration owner.
add_library(kavenegar_core STATIC)
add_library(Kavenegar::Headers ALIAS kavenegar_core)
set_target_properties(kavenegar_core PROPERTIES
    EXPORT_NAME Headers
    CXX_STANDARD 26 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON)
target_compile_features(kavenegar_core PUBLIC cxx_std_26)
target_compile_options(kavenegar_core PUBLIC -freflection)
target_sources(kavenegar_core
    PUBLIC FILE_SET public_headers TYPE HEADERS
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include"
        FILES
        include/kavenegar/client.hpp
        include/kavenegar/model.hpp
        include/kavenegar/json.hpp
        include/kavenegar/transport.hpp
    PRIVATE FILE_SET internal_modules TYPE CXX_MODULES FILES
        src/kavenegar/compat/compat.cppm
        src/kavenegar/codec/codec.cppm
        src/kavenegar/rest/rest.cppm
    PRIVATE
        src/kavenegar/json/json.cpp
        src/kavenegar/transport/curl_transport.cpp
        src/kavenegar/codec/codec.cpp
        src/kavenegar/rest/rest.cpp
        src/kavenegar/sdk/sdk.cpp)
target_include_directories(kavenegar_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_link_libraries(kavenegar_core PRIVATE CURL::libcurl)

# Preserve the existing module-facing target. It re-exports, never implements,
# the public entities; consumers build compatible BMIs from installed sources.
add_library(kavenegar STATIC)
add_library(Kavenegar::Sdk ALIAS kavenegar)
set_target_properties(kavenegar PROPERTIES
    EXPORT_NAME Sdk
    CXX_STANDARD 26 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF
    CXX_SCAN_FOR_MODULES ON)
target_compile_features(kavenegar PUBLIC cxx_std_26)
target_compile_options(kavenegar PUBLIC -freflection)
target_link_libraries(kavenegar PUBLIC Kavenegar::Headers)
target_include_directories(kavenegar PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_sources(kavenegar PUBLIC FILE_SET CXX_MODULES FILES
    src/kavenegar/json/json.cppm
    src/kavenegar/model/model.cppm
    src/kavenegar/transport/transport.cppm
    src/kavenegar/sdk/sdk.cppm)

# Use one upstream curl target; the package resolves the same target.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/include" PREFIX "Public Headers"
    FILES include/kavenegar/client.hpp include/kavenegar/model.hpp
          include/kavenegar/json.hpp include/kavenegar/transport.hpp)
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "SDK Sources"
    FILES src/kavenegar/compat/compat.cppm
          src/kavenegar/codec/codec.cppm src/kavenegar/codec/codec.cpp
          src/kavenegar/rest/rest.cppm src/kavenegar/rest/rest.cpp
          src/kavenegar/json/json.cppm src/kavenegar/json/json.cpp
          src/kavenegar/model/model.cppm src/kavenegar/transport/transport.cppm
          src/kavenegar/transport/curl_transport.cpp
          src/kavenegar/sdk/sdk.cppm src/kavenegar/sdk/sdk.cpp)

set(package_directory "${CMAKE_INSTALL_LIBDIR}/cmake/Kavenegar")
install(TARGETS kavenegar_core EXPORT KavenegarHeaderTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    FILE_SET public_headers DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(TARGETS kavenegar EXPORT KavenegarModuleTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    FILE_SET CXX_MODULES DESTINATION "${CMAKE_INSTALL_DATADIR}/kavenegar/modules")
install(EXPORT KavenegarHeaderTargets
    NAMESPACE Kavenegar:: DESTINATION "${package_directory}")
install(EXPORT KavenegarModuleTargets
    NAMESPACE Kavenegar:: DESTINATION "${package_directory}"
    CXX_MODULES_DIRECTORY modules)
configure_package_config_file(cmake/KavenegarConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/KavenegarConfig.cmake"
    INSTALL_DESTINATION "${package_directory}")
write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/KavenegarConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY ExactVersion)
install(FILES cmake/RequirePublicAbi.cmake
    "${CMAKE_CURRENT_BINARY_DIR}/KavenegarConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/KavenegarConfigVersion.cmake"
    DESTINATION "${package_directory}")
install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/Kavenegar")

option(KAVENEGAR_BUILD_DOCS "Generate API documentation with Doxygen" OFF)
if(KAVENEGAR_BUILD_DOCS)
    find_package(Doxygen REQUIRED COMPONENTS doxygen dot)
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
