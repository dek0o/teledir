#pragma once

#include <string>
#include <vector>

namespace teledir {

enum class PhoneKind { Work, Home, Office };

const char* to_text(PhoneKind kind);
bool from_text(const std::string& text, PhoneKind& kind);

struct Phone {
    PhoneKind kind = PhoneKind::Work;
    std::string number;
};

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;

    bool empty() const { return year == 0 || month == 0 || day == 0; }
    std::string iso() const;
    std::string human() const;
};

static_assert(sizeof(Date) == 3 * sizeof(int), "Date must stay three integers, the file format depends on it");

struct Contact {
    long long id = 0;
    std::string surname;
    std::string name;
    std::string patronymic;
    std::string address;
    Date birth;
    std::string email;
    std::vector<Phone> phones;

    // first phone for the table, empty if there are none
    std::string first_phone() const;
};

} // namespace teledir
