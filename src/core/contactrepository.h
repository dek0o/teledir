#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "contact.h"

namespace teledir {

class StorageError : public std::runtime_error {
public:
    explicit StorageError(const std::string& reason) : std::runtime_error(reason) {}
};

class ContactRepository {
public:
    virtual ~ContactRepository() = default;

    virtual std::vector<Contact> load_all() = 0;

    virtual Contact insert(const Contact& contact) = 0;

    virtual void update(const Contact& contact) = 0;

    virtual void remove(long long id) = 0;
};

} // namespace teledir
