# The published static SDK uses libstdc++'s C++11 ABI. Reject incompatible
# configurations rather than silently accepting a potentially broken link.
include(CheckCXXSourceCompiles)
include(CMakePushCheckState)
cmake_push_check_state(RESET)
unset(KAVENEGAR_LIBSTDCXX_ABI CACHE)
check_cxx_source_compiles([=[
    #include <string>
    #if !defined(__GLIBCXX__) || !defined(_GLIBCXX_USE_CXX11_ABI) || !_GLIBCXX_USE_CXX11_ABI
    #error Kavenegar requires the default libstdc++ C++11 ABI
    #endif
    int main() { return 0; }
]=] KAVENEGAR_LIBSTDCXX_ABI)
cmake_pop_check_state()
