cmake_minimum_required(VERSION 4.4)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(KavenegarExamples LANGUAGES CXX)
    include(CTest)
    find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Modules)
endif()

foreach(example IN ITEMS offline live)
    add_executable(kavenegar_${example} ${example}.cpp)
    target_link_libraries(kavenegar_${example} PRIVATE Kavenegar::Sdk)
    set_target_properties(kavenegar_${example} PROPERTIES
        CXX_STANDARD 26 CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
endforeach()
if(BUILD_TESTING)
    add_test(NAME kavenegar_example_offline COMMAND kavenegar_offline)
endif()
