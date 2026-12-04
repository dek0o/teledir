#pragma once

#include <string>
#include <vector>

#include "contact.h"
#include "contactrepository.h"

namespace teledir {

enum class SortField { Surname, Name, Patronymic, Address, Birth, Email, Phone };

const char* to_text(SortField field);
bool from_text(const std::string& text, SortField& field);

struct Filter {
    std::string surname;
    std::string name;
    std::string patronymic;
    std::string address;
    std::string birth;
    std::string email;
    std::string phone;

    bool empty() const;
};

class PhoneBook {
public:
    explicit PhoneBook(ContactRepository& repository);

    void reload();

    const std::vector<Contact>& contacts() const { return contacts_; }
    const Contact* find(long long id) const;

    // changes are written to the storage first, then to the list in memory
    Contact add(const Contact& contact);
    void update(const Contact& contact);
    void remove(long long id);

    std::vector<Contact> visible(SortField field, bool ascending, const Filter& filter) const;

private:
    ContactRepository& repository_;
    std::vector<Contact> contacts_;
};

} // namespace teledir
