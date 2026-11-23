#include <string>
#include <concepts>
#include <type_traits>

template<typename T>
concept CharTypes = 

template <typename T>
concept MyIntegral = std::integral<T> && !std::same_as<std::remove_cv_t<T>, char> && !std::same_as<std::remove_cv_t<T>, unsigned char>;


template <MyIntegral T>
std::string format(const T& value) {
    if constexpr (std::same_as<T, bool>) {
        return value ? "true" : "false";
    } else {
        return std::to_string(value);
    }
}