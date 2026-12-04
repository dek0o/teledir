#include "filerepository.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace teledir {

namespace {

const char* kHeader = "#teledir 1";

std::string escape_field(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (const char ch : value) {
        switch (ch) {
        case '\\':
            result += "\\\\";
            break;
        case '\t':
            result += "\\t";
            break;
        case '\n':
            result += "\\n";
            break;
        case '\r':
            result += "\\r";
            break;
        default:
            result.push_back(ch);
            break;
        }
    }
    return result;
}

std::string unescape_field(const std::string& value) {
    std::string result;
    result.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\' || i + 1 >= value.size()) {
            result.push_back(value[i]);
            continue;
        }
        const char next = value[++i];
        switch (next) {
        case 't':
            result.push_back('\t');
            break;
        case 'n':
            result.push_back('\n');
            break;
        case 'r':
            result.push_back('\r');
            break;
        default:
            result.push_back(next);  // covers the escaped backslash itself
            break;
        }
    }
    return result;
}

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (const char ch : text) {
        if (ch == separator) {
            parts.push_back(current);
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    parts.push_back(current);
    return parts;
}

std::string join(const std::vector<std::string>& parts, char separator) {
    std::string result;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i != 0) {
            result.push_back(separator);
        }
        result += parts[i];
    }
    return result;
}

std::string phones_to_text(const std::vector<Phone>& phones) {
    std::vector<std::string> parts;
    parts.reserve(phones.size());
    for (const Phone& phone : phones) {
        parts.push_back(std::string(to_text(phone.kind)) + ":" + phone.number);
    }
    return join(parts, ';');
}

bool phones_from_text(const std::string& text, std::vector<Phone>& phones) {
    phones.clear();
    if (text.empty()) {
        return true;
    }
    for (const std::string& item : split(text, ';')) {
        const std::size_t colon = item.find(':');
        if (colon == std::string::npos) {
            return false;
        }
        Phone phone;
        if (!from_text(item.substr(0, colon), phone.kind)) {
            return false;
        }
        phone.number = item.substr(colon + 1);
        phones.push_back(phone);
    }
    return true;
}

} // namespace

FileRepository::FileRepository(std::string path) : path_(std::move(path)) {}

std::vector<Contact> FileRepository::load_all() {
    contacts_.clear();
    next_id_ = 1;
    loaded_ = true;

    if (!std::filesystem::exists(path_)) {
        return contacts_;
    }

    std::ifstream input(path_, std::ios::binary);
    if (!input) {
        throw StorageError("cannot open " + path_);
    }

    std::string line;
    int number = 0;
    bool header_seen = false;

    while (std::getline(input, line)) {
        ++number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();  // file saved on Windows
        }
        if (number == 1 && line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF) {
            line.erase(0, 3);  // byte order mark
        }
        if (line.empty()) {
            continue;
        }
        if (!header_seen) {
            if (line != kHeader) {
                throw StorageError("unknown file version in " + path_ + ": " + line);
            }
            header_seen = true;
            continue;
        }

        const std::vector<std::string> fields = split(line, '\t');
        Contact contact;
        bool ok = fields.size() == 8;
        if (ok) {
            contact.id = std::strtoll(fields[0].c_str(), nullptr, 10);
            contact.surname = unescape_field(fields[1]);
            contact.name = unescape_field(fields[2]);
            contact.patronymic = unescape_field(fields[3]);
            contact.address = unescape_field(fields[4]);
            const std::string birth = unescape_field(fields[5]);
            if (!birth.empty()) {
                contact.birth.year = std::atoi(birth.substr(0, 4).c_str());
                contact.birth.month = std::atoi(birth.substr(5, 2).c_str());
                contact.birth.day = std::atoi(birth.substr(8, 2).c_str());
            }
            contact.email = unescape_field(fields[6]);
            ok = phones_from_text(unescape_field(fields[7]), contact.phones);
        }
        for (const Contact& seen : contacts_) {
            if (seen.id == contact.id) {
                ok = false;  // duplicate id
            }
        }
        if (!ok) {
            continue;
        }
        contacts_.push_back(contact);
        next_id_ = std::max(next_id_, contact.id + 1);
    }

    return contacts_;
}

void FileRepository::write_all(const std::vector<Contact>& contacts) {
    const std::string temporary = path_ + ".tmp";
    std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
    if (!output) {
        throw StorageError("cannot write " + temporary);
    }
    output << kHeader << '\n';
    for (const Contact& contact : contacts) {
        output << contact.id << '\t'
               << escape_field(contact.surname) << '\t'
               << escape_field(contact.name) << '\t'
               << escape_field(contact.patronymic) << '\t'
               << escape_field(contact.address) << '\t'
               << escape_field(contact.birth.iso()) << '\t'
               << escape_field(contact.email) << '\t'
               << escape_field(phones_to_text(contact.phones)) << '\n';
    }
    output.flush();
    if (!output) {
        throw StorageError("cannot finish writing " + temporary);
    }
    output.close();

    std::error_code error;
    const std::string backup = path_ + ".bak";
    if (std::filesystem::exists(path_)) {
        std::filesystem::remove(backup, error);
        std::filesystem::rename(path_, backup, error);
        if (error) {
            throw StorageError("cannot move the old file to " + backup + ": " + error.message());
        }
    }
    std::filesystem::rename(temporary, path_, error);
    if (error) {
        throw StorageError("cannot replace " + path_ + ": " + error.message());
    }

}

Contact FileRepository::insert(const Contact& contact) {
    if (!loaded_) {
        load_all();
    }
    std::vector<Contact> candidate = contacts_;
    Contact stored = contact;
    stored.id = next_id_;
    candidate.push_back(stored);
    write_all(candidate);

    contacts_ = candidate;
    ++next_id_;
    return stored;
}

void FileRepository::update(const Contact& contact) {
    if (!loaded_) {
        load_all();
    }
    std::vector<Contact> candidate = contacts_;
    bool found = false;
    for (Contact& stored : candidate) {
        if (stored.id == contact.id) {
            stored = contact;
            found = true;
            break;
        }
    }
    if (!found) {
        throw StorageError("no contact with id " + std::to_string(contact.id));
    }
    write_all(candidate);
    contacts_ = candidate;
}

void FileRepository::remove(long long id) {
    if (!loaded_) {
        load_all();
    }
    std::vector<Contact> candidate;
    candidate.reserve(contacts_.size());
    for (const Contact& stored : contacts_) {
        if (stored.id != id) {
            candidate.push_back(stored);
        }
    }
    if (candidate.size() == contacts_.size()) {
        return;  // removing an absent id is not an error
    }
    write_all(candidate);
    contacts_ = candidate;
}

} // namespace teledir
