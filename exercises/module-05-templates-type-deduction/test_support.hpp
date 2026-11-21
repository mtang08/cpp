#pragma once

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string_view>

inline void check_output(std::string_view label, std::string_view actual,
                         std::string_view expected) {
    if (actual != expected) {
        std::cerr << label << "\n  expected " << std::quoted(expected)
                  << "\n  received " << std::quoted(actual) << '\n';
        std::exit(EXIT_FAILURE);
    }
}
