#pragma once

#include <string>
#include <vector>

#include "contact.h"

namespace teledir {

struct FieldResult {
    bool ok = false;
    std::string value;  // canonical text, meaningful only when ok
    std::string error;  // reason, meaningful only when !ok
};

struct DateResult {
    bool ok = false;
    Date value;
    std::string error;
};

struct ContactIssue {
    std::string field;  // surname, name, email, phones
    std::string error;
};

FieldResult check_person_name(const std::string& raw);
FieldResult check_phone(const std::string& raw);
FieldResult check_email(const std::string& raw);
DateResult check_birth_date(const std::string& raw);

bool is_leap_year(int year);
int days_in_month(int year, int month);
Date today();

// whole contact check: required fields, at least one phone, all phones valid
std::vector<ContactIssue> check_contact(const Contact& contact);

std::string fold_case(const std::string& text);

std::string trim_spaces(const std::string& text);
std::string remove_spaces(const std::string& text);

} // namespace teledir
