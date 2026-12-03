#include "test_support.hpp"
#include <string>
#include <concepts>
#include <string_view>
#include <type_traits>

/* my notes:
- support integral types (except char types), bool, string, string_view, vector/array of scalars (no nesting)
  - all other types fail to compile

*/

template<typename T>
concept CharTypes = 
    std::same_as<std::remove_cv_t<T>, char> &&
    std::same_as<std::remove_cv_t<T>, signed char> &&
    std::same_as<std::remove_cv_t<T>, unsigned char> &&
    std::same_as<std::remove_cv_t<T>, wchar_t> &&
    std::same_as<std::remove_cv_t<T>, char8_t> &&
    std::same_as<std::remove_cv_t<T>, char16_t> &&
    std::same_as<std::remove_cv_t<T>, char32_t>;

template<typename T>
concept StringTypes = 
    std::convertible_to<T, std::string>;

template<typename T>
concept SupportedType = (std::integral<T> && !CharTypes<T>) || StringTypes<T>;

template <typename T>
concept RangeType = 
    std::ranges::range<T> && SupportedType<std::ranges::range_value_t<T>>;

template <typename T>
    requires(SupportedType<T> || RangeType<T>)
std::string format(const T& value) {
    if constexpr (std::same_as<T, bool>) {
        return value ? "true" : "false";
    } else if constexpr (StringTypes<T>) {
        return value;
    } else if constexpr (RangeType<T>) {
        return format_range(value);
    } else {
        return std::to_string(value);
    }
}

template <RangeType T>
std::string format_range(const T& range) {
    std::string res = "[";
    for (auto it = range.begin(); it != range.end(); ++it) {
        res += *it + ", ";
    }
    res.pop_back();
    res.pop_back();
    res += "]";
    return res;
};

template<typename T>
concept CanFormat = requires(const T& value) {
    format(value);
};


int main() {
    int i = 10;
    check_output("int", format(i), "10");
    static_assert(!CanFormat<double>);
    static_assert(CanFormat<int>);
}