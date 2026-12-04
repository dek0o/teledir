#include "phonebook.h"

#include "validators.h"

#include <algorithm>

namespace teledir {

namespace {

bool contains(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    return fold_case(haystack).find(fold_case(needle)) != std::string::npos;
}

bool matches_phones(const std::vector<Phone>& phones, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    for (const Phone& phone : phones) {
        if (contains(phone.number, needle)) {
            return true;
        }
    }
    return false;
}

bool before_or_equal(const Date& left, const Date& right) {
    if (left.year != right.year) {
        return left.year < right.year;
    }
    if (left.month != right.month) {
        return left.month < right.month;
    }
    return left.day < right.day;
}

std::string phone_of(const Contact& contact) {
    return contact.first_phone();
}

std::string by_field(const Contact& contact, SortField field) {
    switch (field) {
    case SortField::Surname:
        return contact.surname;
    case SortField::Name:
        return contact.name;
    case SortField::Patronymic:
        return contact.patronymic;
    case SortField::Address:
        return contact.address;
    case SortField::Birth:
        return contact.birth.iso();
    case SortField::Email:
        return contact.email;
    case SortField::Phone:
        return phone_of(contact);
    }
    return contact.surname;
}

} // namespace

const char* to_text(SortField field) {
    switch (field) {
    case SortField::Surname:
        return "surname";
    case SortField::Name:
        return "name";
    case SortField::Patronymic:
        return "patronymic";
    case SortField::Address:
        return "address";
    case SortField::Birth:
        return "birth";
    case SortField::Email:
        return "email";
    case SortField::Phone:
        return "phone";
    }
    return "surname";
}

bool from_text(const std::string& text, SortField& field) {
    static const SortField order[] = {SortField::Surname, SortField::Name, SortField::Patronymic,
                                      SortField::Address, SortField::Birth, SortField::Email,
                                      SortField::Phone};
    for (const SortField candidate : order) {
        if (text == to_text(candidate)) {
            field = candidate;
            return true;
        }
    }
    return false;
}

bool Filter::empty() const {
    return surname.empty() && name.empty() && patronymic.empty() && address.empty()
        && birth.empty() && email.empty() && phone.empty();
}

PhoneBook::PhoneBook(ContactRepository& repository) : repository_(repository) {}

void PhoneBook::reload() {
    contacts_ = repository_.load_all();
}

const Contact* PhoneBook::find(long long id) const {
    for (const Contact& contact : contacts_) {
        if (contact.id == id) {
            return &contact;
        }
    }
    return nullptr;
}

Contact PhoneBook::add(const Contact& contact) {
    const Contact stored = repository_.insert(contact);
    contacts_.push_back(stored);
    return stored;
}

void PhoneBook::update(const Contact& contact) {
    repository_.update(contact);
    for (Contact& stored : contacts_) {
        if (stored.id == contact.id) {
            stored = contact;
            break;
        }
    }
}

void PhoneBook::remove(long long id) {
    repository_.remove(id);
    contacts_.erase(std::remove_if(contacts_.begin(), contacts_.end(),
                                   [id](const Contact& contact) { return contact.id == id; }),
                    contacts_.end());
}

std::vector<Contact> PhoneBook::visible(SortField field, bool ascending, const Filter& filter) const {
    std::vector<Contact> rows;
    rows.reserve(contacts_.size());
    for (const Contact& contact : contacts_) {
        const bool keep = contains(contact.surname, filter.surname)
            && contains(contact.name, filter.name)
            && contains(contact.patronymic, filter.patronymic)
            && contains(contact.address, filter.address)
            && contains(contact.birth.human(), filter.birth)
            && contains(contact.email, filter.email)
            && matches_phones(contact.phones, filter.phone);
        if (keep) {
            rows.push_back(contact);
        }
    }

    std::sort(rows.begin(), rows.end(), [field, ascending](const Contact& left, const Contact& right) {
        bool less;
        if (field == SortField::Birth) {
            less = before_or_equal(left.birth, right.birth);
            if (left.birth.empty() != right.birth.empty()) {
                less = left.birth.empty();  // empty date goes first
            }
        } else {
            less = fold_case(by_field(left, field)) < fold_case(by_field(right, field));
        }
        return ascending ? less : !less;
    });

    return rows;
}

} // namespace teledir
