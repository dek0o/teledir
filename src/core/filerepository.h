#pragma once

#include <string>
#include <vector>

#include "contactrepository.h"

namespace teledir {

class FileRepository : public ContactRepository {
public:
    explicit FileRepository(std::string path);

    std::vector<Contact> load_all() override;
    Contact insert(const Contact& contact) override;
    void update(const Contact& contact) override;
    void remove(long long id) override;

    const std::string& path() const { return path_; }

private:
    void write_all(const std::vector<Contact>& contacts);

    std::string path_;
    std::vector<Contact> contacts_;
    long long next_id_ = 1;
    bool loaded_ = false;
};

} // namespace teledir
