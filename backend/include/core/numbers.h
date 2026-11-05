#pragma once
#include "core/utilities.h"
#include <limits>

inline double parseNumber(const std::string& text) {
    const auto value = trim(text);
    size_t consumed = 0;
    double result;
    try { result = std::stod(value, &consumed); }
    catch (const std::exception&) { throw std::invalid_argument("Expected a finite number"); }
    if (consumed != value.size() || !std::isfinite(result))
        throw std::invalid_argument("Expected a finite number");
    return result;
}

inline int checkedInteger(double value) {
    if (!std::isfinite(value) || value != std::floor(value) ||
        value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
        throw std::invalid_argument("Expected an integer within the supported range");
    return static_cast<int>(value);
}
