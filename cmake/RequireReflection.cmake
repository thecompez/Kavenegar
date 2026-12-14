include(CheckCXXSourceCompiles)
include(CMakePushCheckState)

if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_VERSION VERSION_LESS "16.2")
    message(FATAL_ERROR "Kavenegar requires GCC 16.2+ with native C++26 reflection. No C++23 fallback is provided.")
endif()

cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_FLAGS "-std=c++26 -freflection")
check_cxx_source_compiles([=[
    #include <meta>
    #include <expected>
    #include <string_view>
    struct Name { char value[16]; };
    struct Probe { [[=Name{"wire"}]] int field; };
    enum class Route { Get [[=Name{"get"}]] };
    static_assert(std::meta::enumerators_of(^^Route).size() == 1);
    consteval auto verify() -> bool {
        Probe value{42};
        template for (constexpr auto member : std::define_static_array(
            std::meta::nonstatic_data_members_of(^^Probe,
                std::meta::access_context::unprivileged()))) {
            const auto annotations = std::meta::annotations_of_with_type(member, ^^Name);
            if (annotations.size() != 1) { return false; }
            const auto name = std::meta::extract<Name>(annotations.front());
            if (std::string_view{std::define_static_string(std::string_view{name.value})} != "wire" ||
                std::meta::identifier_of(member) != "field" || value.[:member:] != 42) {
                return false;
            }
        }
        return true;
    }
    static_assert(verify());
    int main() { std::expected<int, int> value{0}; return *value; }
]=] KAVENEGAR_REFLECTION_AND_ANNOTATIONS)
cmake_pop_check_state()

if(NOT KAVENEGAR_REFLECTION_AND_ANNOTATIONS)
    message(FATAL_ERROR "The selected compiler/library cannot compile and link the required C++26 reflection probe.")
endif()
