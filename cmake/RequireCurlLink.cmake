# Qualify the installed C API provider using real out-of-line symbols.
include(CheckCXXSourceCompiles)
include(CMakePushCheckState)
cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_LIBRARIES CURL::libcurl)
unset(KAVENEGAR_CURL_LINKS CACHE)
check_cxx_source_compiles([=[
    #include <curl/curl.h>
    int main() {
        const auto* version = curl_version_info(CURLVERSION_NOW);
        auto* handle = curl_easy_init();
        if (handle) { curl_easy_cleanup(handle); }
        return version ? 0 : 1;
    }
]=] KAVENEGAR_CURL_LINKS)
cmake_pop_check_state()
if(NOT KAVENEGAR_CURL_LINKS)
    message(FATAL_ERROR "Kavenegar: CURL::libcurl cannot link with this toolchain. Select a compatible installed libcurl package.")
endif()
