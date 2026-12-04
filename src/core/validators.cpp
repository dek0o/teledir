#include "validators.h"

#include <cstdio>
#include <ctime>
#include <regex>

namespace teledir {

namespace {

const std::size_t kMaxFieldBytes = 256;

const std::string& cyrillic_letter() {
    // U+0410..U+043F, U+0440..U+044F, plus Ё and ё which sit outside both ranges
    static const std::string pattern =
        "(?:[\\xD0\\x90-\\xD0\\xBF]|[\\xD1\\x80-\\xD1\\x8F]|\\xD0\\x81|\\xD1\\x91)";
    return pattern;
}

bool starts_with_letter(const std::string& text) {
    if (text.empty()) {
        return false;
    }
    const unsigned char first = static_cast<unsigned char>(text.front());
    if ((first >= 'A' && first <= 'Z') || (first >= 'a' && first <= 'z')) {
        return true;
    }
    return first == 0xD0 || first == 0xD1;  // a Cyrillic letter begins with one of these two bytes
}

bool is_leap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

} // namespace

bool is_leap_year(int year) {
    return is_leap(year);
}

int days_in_month(int year, int month) {
    static const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && is_leap(year)) {
        return 29;
    }
    return lengths[month - 1];
}

Date today() {
    Date current;
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    current.year = local.tm_year + 1900;
    current.month = local.tm_mon + 1;
    current.day = local.tm_mday;
    return current;
}

std::string trim_spaces(const std::string& text) {
    const std::string blanks = " \t\r\n";
    const std::size_t first = text.find_first_not_of(blanks);
    if (first == std::string::npos) {
        return std::string();
    }
    const std::size_t last = text.find_last_not_of(blanks);
    return text.substr(first, last - first + 1);
}

std::string remove_spaces(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (const char ch : text) {
        if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
            result.push_back(ch);
        }
    }
    return result;
}

FieldResult check_person_name(const std::string& raw) {
    FieldResult result;
    const std::string value = trim_spaces(raw);

    if (value.empty()) {
        result.error = "empty";
    } else if (value.size() > kMaxFieldBytes) {
        result.error = "too long";
    } else {
        static const std::regex allowed(
            "^(?:" + cyrillic_letter() + "|[A-Za-z0-9 -])+$");
        const bool format_ok = std::regex_match(value, allowed);
        // checked separately: starts with a letter, no hyphen at the edges
        const bool edge_ok = starts_with_letter(value) && value.back() != '-' && value.back() != ' ';

        if (!format_ok) {
            result.error = "letters, digits, hyphen and space only";
        } else if (!edge_ok) {
            result.error = "must start with a letter and not end with a hyphen";
        } else {
            result.ok = true;
            result.value = value;
        }
    }
    return result;
}

FieldResult check_phone(const std::string& raw) {
    FieldResult result;
    if (raw.empty()) {
        result.error = "empty";
    } else if (raw.size() > kMaxFieldBytes) {
        result.error = "too long";
    } else {
        static const std::regex allowed(
            "^(?:\\+7|8)(?:\\([0-9]{3}\\)[0-9]{3}-[0-9]{2}-[0-9]{2}"
            "|\\([0-9]{3}\\)[0-9]{7}"
            "|[0-9]{10})$");
        if (std::regex_match(raw, allowed)) {
            result.ok = true;
            result.value = raw;  // keep the phone as entered
        } else {
            result.error = "expected +7 or 8, then ten digits, optionally grouped as 123-45-67";
        }
    }
    return result;
}

FieldResult check_email(const std::string& raw) {
    FieldResult result;
    const std::string value = remove_spaces(raw);
    if (value.empty()) {
        result.error = "empty";
    } else if (value.size() > kMaxFieldBytes) {
        result.error = "too long";
    } else {
        static const std::regex allowed(
            "^[A-Za-z0-9]+(?:\\.[A-Za-z0-9]+)*@[A-Za-z0-9]+(?:\\.[A-Za-z0-9]+)+$");
        if (std::regex_match(value, allowed)) {
            result.ok = true;
            result.value = value;
        } else {
            result.error = "expected letters, digits and dots, then @, then a domain with a dot";
        }
    }
    return result;
}

DateResult check_birth_date(const std::string& raw) {
    DateResult result;
    const std::string value = trim_spaces(raw);
    static const std::regex shape("^([0-9]{2})\\.([0-9]{2})\\.([0-9]{4})$");
    std::smatch parts;

    if (value.empty()) {
        result.error = "empty";
    } else if (!std::regex_match(value, parts, shape)) {
        result.error = "expected DD.MM.YYYY";
    } else {
        const int day = std::stoi(parts[1].str());
        const int month = std::stoi(parts[2].str());
        const int year = std::stoi(parts[3].str());
        const int last_day = days_in_month(year, month);
        const Date current = today();

        if (month < 1 || month > 12) {
            result.error = "month must be 1..12";
        } else if (day < 1 || day > last_day) {
            result.error = "no such day in that month";
        } else if (year > current.year || (year == current.year && (month > current.month
                       || (month == current.month && day >= current.day)))) {
            result.error = "birth date must be earlier than today";
        } else {
            result.ok = true;
            result.value.year = year;
            result.value.month = month;
            result.value.day = day;
        }
    }
    return result;
}

std::vector<ContactIssue> check_contact(const Contact& contact) {
    std::vector<ContactIssue> issues;
    if (contact.surname.empty()) {
        issues.push_back({"surname", "required"});
    }
    if (contact.name.empty()) {
        issues.push_back({"name", "required"});
    }
    if (contact.email.empty()) {
        issues.push_back({"email", "required"});
    }
    if (contact.phones.empty()) {
        issues.push_back({"phones", "at least one phone is required"});
    }
    for (const Phone& phone : contact.phones) {
        if (!check_phone(phone.number).ok) {
            issues.push_back({"phones", "a phone number does not match the accepted shapes"});
            break;
        }
    }
    return issues;
}

std::string fold_case(const std::string& text) {
    std::u32string points;
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        char32_t point = lead;
        int extra = 0;
        if (lead < 0x80) {
            extra = 0;
        } else if ((lead & 0xE0) == 0xC0) {
            point = lead & 0x1F;
            extra = 1;
        } else if ((lead & 0xF0) == 0xE0) {
            point = lead & 0x0F;
            extra = 2;
        } else {
            point = lead & 0x07;
            extra = 3;
        }
        for (int k = 1; k <= extra && i + k < text.size(); ++k) {
            const unsigned char next = static_cast<unsigned char>(text[i + k]);
            point = (point << 6) | (next & 0x3F);
        }
        // fold: ASCII, Cyrillic А-Я, and Ё which sits outside the range
        if (point >= U'A' && point <= U'Z') {
            point = point + 0x20;
        } else if (point >= 0x0410 && point <= 0x042F) {
            point = point + 0x20;
        } else if (point == 0x0401) {
            point = 0x0451;
        }
        points.push_back(point);
        i += static_cast<std::size_t>(extra) + 1;
    }

    std::string folded;
    for (const char32_t point : points) {
        if (point < 0x80) {
            folded.push_back(static_cast<char>(point));
        } else if (point < 0x800) {
            folded.push_back(static_cast<char>(0xC0 | (point >> 6)));
            folded.push_back(static_cast<char>(0x80 | (point & 0x3F)));
        } else if (point < 0x10000) {
            folded.push_back(static_cast<char>(0xE0 | (point >> 12)));
            folded.push_back(static_cast<char>(0x80 | ((point >> 6) & 0x3F)));
            folded.push_back(static_cast<char>(0x80 | (point & 0x3F)));
        } else {
            folded.push_back(static_cast<char>(0xF0 | (point >> 18)));
            folded.push_back(static_cast<char>(0x80 | ((point >> 12) & 0x3F)));
            folded.push_back(static_cast<char>(0x80 | ((point >> 6) & 0x3F)));
            folded.push_back(static_cast<char>(0x80 | (point & 0x3F)));
        }
    }
    return folded;
}

} // namespace teledir
