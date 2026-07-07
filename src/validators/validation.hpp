#pragma once
#include <string>
#include <regex>
#include <vector>
#include <cctype>

namespace validation {

inline bool validate_username(const std::string& value, std::string& error) {
    if (value.empty()) { error = "Username is required"; return false; }
    if (value.size() > 64) { error = "Username must be at most 64 characters"; return false; }
    return true;
}

inline bool validate_email(const std::string& value, std::string& error) {
    if (value.empty()) { error = "Email is required"; return false; }
    if (value.size() > 255) { error = "Email must be at most 255 characters"; return false; }
    static const std::regex pattern(R"(^[^@\s]+@[^@\s]+\.[^@\s]+$)");
    if (!std::regex_match(value, pattern)) { error = "Invalid email format"; return false; }
    return true;
}

inline bool validate_phone(const std::string& value, std::string& error) {
    if (value.size() > 32) { error = "Phone must be at most 32 characters"; return false; }
    return true;
}

inline bool validate_password(const std::string& value, std::string& error) {
    if (value.size() < 8) { error = "Password must be at least 8 characters"; return false; }
    if (value.size() > 20) { error = "Password must be at most 20 characters"; return false; }

    bool has_upper = false, has_lower = false, has_digit = false;
    for (unsigned char c : value) {
        if (std::isupper(c)) has_upper = true;
        if (std::islower(c)) has_lower = true;
        if (std::isdigit(c)) has_digit = true;
    }
    if (!has_upper) { error = "Password must contain at least one uppercase letter"; return false; }
    if (!has_lower) { error = "Password must contain at least one lowercase letter"; return false; }
    if (!has_digit) { error = "Password must contain at least one digit"; return false; }
    return true;
}

inline bool validate_role(const std::string& value, std::string& error) {
    if (value.empty() || value == "individual" || value == "logistics_partner" || value == "business_account") {
        return true;
    }
    error = "Invalid role. Allowed: individual, logistics_partner, business_account";
    return false;
}

inline bool validate_company_name(const std::string& value, std::string& error) {
    if (value.empty()) { error = "Company name is required for business_account role"; return false; }
    if (value.size() > 256) { error = "Company name must be at most 256 characters"; return false; }
    return true;
}

inline bool validate_inn(const std::string& value, std::string& error) {
    if (value.empty()) return true;
    if (value.size() != 10 && value.size() != 12) { error = "INN must be 10 or 12 digits"; return false; }
    for (char c : value) {
        if (!std::isdigit(static_cast<unsigned char>(c))) { error = "INN must contain only digits"; return false; }
    }
    return true;
}

inline bool validate_metadata(const std::string& value, std::string& error) {
    if (value.empty()) return true;
    if (value.size() > 4096) { error = "Metadata must be at most 4KB"; return false; }
    return true;
}

} // namespace validation
