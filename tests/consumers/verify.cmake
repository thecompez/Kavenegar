cmake_minimum_required(VERSION 4.4)
foreach(var IN ITEMS ROOT BUILD COMPILER CONFIG)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "Missing ${var}")
    endif()
endforeach()

function(run)
    execute_process(COMMAND ${ARGV} RESULT_VARIABLE result COMMAND_ECHO STDOUT)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Independent consumer command failed (${result}): ${ARGV}")
    endif()
endfunction()

# No build-tree exports, in-tree headers, or build-tree BMIs are consumed.
set(work "${BUILD}/package-consumers")
file(REMOVE_RECURSE "${work}")
file(MAKE_DIRECTORY "${work}/source")
run("${CMAKE_COMMAND}" --install "${BUILD}" --prefix "${work}/original" --config "${CONFIG}")
file(RENAME "${work}/original" "${work}/relocated")
if(EXISTS "${work}/original")
    message(FATAL_ERROR "Installation was not relocated")
endif()
# Audit the intentional installed surface independently of successful linking.
file(GLOB_RECURSE installed_headers RELATIVE "${work}/relocated" "${work}/relocated/*.hpp")
file(GLOB_RECURSE installed_modules RELATIVE "${work}/relocated" "${work}/relocated/*.cppm")
list(LENGTH installed_headers header_count)
list(LENGTH installed_modules module_count)
if(NOT header_count EQUAL 4 OR NOT module_count EQUAL 5)
    message(FATAL_ERROR "Unexpected installed header/module count: ${installed_headers}; ${installed_modules}")
endif()
foreach(path IN LISTS installed_modules)
    if(path MATCHES "/(codec|rest)/")
        message(FATAL_ERROR "Private module installed: ${path}")
    endif()
endforeach()
file(COPY "${ROOT}/tests/consumers/CMakeLists.txt"
          "${ROOT}/tests/consumers/module_peer.cpp"
          "${ROOT}/tests/consumers/multi_tu.cpp"
          "${ROOT}/tests/consumers/import_order.cpp"
          "${ROOT}/tests/sdk_tests.cpp"
          "${ROOT}/tests/rest_tests.cpp"
          "${ROOT}/tests/json_tests.cpp"
          "${ROOT}/tests/reflection_tests.cpp"
     DESTINATION "${work}/source")
foreach(mode IN ITEMS modules wrappers include-only multi-tu)
    run("${CMAKE_COMMAND}" -S "${work}/source" -B "${work}/${mode}" -G Ninja
        "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_BUILD_TYPE=${CONFIG}"
        "-DCMAKE_PREFIX_PATH=${work}/relocated" "-DMODE=${mode}"
        -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF)
    run("${CMAKE_COMMAND}" --build "${work}/${mode}" --parallel 2)
    run("${CMAKE_CTEST_COMMAND}" --test-dir "${work}/${mode}" --output-on-failure --no-tests=error)
endforeach()
# Build the published examples as a separate consumer of the relocated package.
file(COPY "${ROOT}/examples/" DESTINATION "${work}/examples-source")
run("${CMAKE_COMMAND}" -S "${work}/examples-source" -B "${work}/examples" -G Ninja
    "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_BUILD_TYPE=${CONFIG}"
    "-DCMAKE_PREFIX_PATH=${work}/relocated"
    -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF)
run("${CMAKE_COMMAND}" --build "${work}/examples" --parallel 2)
run("${CMAKE_CTEST_COMMAND}" --test-dir "${work}/examples" --output-on-failure --no-tests=error)
# Negative package discovery: a non-advertised exact version must be rejected.
file(MAKE_DIRECTORY "${work}/negative")
file(WRITE "${work}/negative/CMakeLists.txt"
    "cmake_minimum_required(VERSION 4.4)\nproject(Negative LANGUAGES CXX)\nfind_package(Kavenegar 1.0.0 EXACT CONFIG REQUIRED)\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${work}/negative" -B "${work}/negative-build"
    -G Ninja "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_PREFIX_PATH=${work}/relocated"
    RESULT_VARIABLE rejected OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(rejected EQUAL 0 OR NOT errors MATCHES "1\\.0\\.0")
    message(FATAL_ERROR "Unsupported package version was not rejected with a useful diagnostic")
endif()
# An incompatible libstdc++ ABI and an unknown component must be rejected at discovery.
file(WRITE "${work}/negative/CMakeLists.txt"
    "cmake_minimum_required(VERSION 4.4)\nproject(Negative LANGUAGES CXX)\nfind_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Modules)\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${work}/negative" -B "${work}/negative-abi"
    -G Ninja "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_PREFIX_PATH=${work}/relocated"
    "-DCMAKE_CXX_FLAGS=-D_GLIBCXX_USE_CXX11_ABI=0"
    RESULT_VARIABLE rejected OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(rejected EQUAL 0 OR NOT errors MATCHES "libstdc[+][+] C[+][+]11 ABI")
    message(FATAL_ERROR "Unsupported libstdc++ ABI was not rejected: ${output}\n${errors}")
endif()
file(WRITE "${work}/negative/CMakeLists.txt"
    "cmake_minimum_required(VERSION 4.4)\nproject(Negative LANGUAGES CXX)\nfind_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Textual)\n")
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${work}/negative" -B "${work}/negative-component"
    -G Ninja "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_PREFIX_PATH=${work}/relocated"
    RESULT_VARIABLE rejected OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(rejected EQUAL 0 OR NOT errors MATCHES "Unsupported Kavenegar component")
    message(FATAL_ERROR "Unsupported independently textual component was not rejected: ${output}\n${errors}")
endif()
message(STATUS "Relocated installed-package consumers and negative version/ABI/component checks passed")
