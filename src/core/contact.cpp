#include "contact.h"

#include <cstdio>

namespace teledir {

const char* to_text(PhoneKind kind) {
    switch (kind) {
    case PhoneKind::Work:
        return "work";
    case PhoneKind::Home:
        return "home";
    case PhoneKind::Office:
        return "office";
    }
    return "work";
}

bool from_text(const std::string& text, PhoneKind& kind) {
    if (text == "work") {
        kind = PhoneKind::Work;
        return true;
    }
    if (text == "home") {
        kind = PhoneKind::Home;
        return true;
    }
    if (text == "office") {
        kind = PhoneKind::Office;
        return true;
    }
    return false;
}

std::string Date::iso() const {
    if (empty()) {
        return std::string();
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
    return std::string(buffer);
}

std::string Date::human() const {
    if (empty()) {
        return std::string();
    }
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d.%02d.%04d", day, month, year);
    return std::string(buffer);
}

std::string Contact::first_phone() const {
    return phones.empty() ? std::string() : phones.front().number;
}

} // namespace teledir
