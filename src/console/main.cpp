#include "contact.h"
#include "filerepository.h"
#include "phonebook.h"
#include "validators.h"

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace {

using teledir::Contact;
using teledir::Filter;
using teledir::Phone;
using teledir::PhoneBook;
using teledir::SortField;

std::string ask(const std::string& prompt) {
    std::cout << prompt;
    std::cout.flush();
    std::string line;
    if (!std::getline(std::cin, line)) {
        return std::string();
    }
    return line;
}

std::string ask_field(const std::string& prompt, const std::string& current,
                      const std::function<teledir::FieldResult(const std::string&)>& check) {
    for (;;) {
        const std::string raw = ask(prompt + (current.empty() ? "" : " [" + current + "]") + ": ");
        if (raw.empty()) {
            return current;
        }
        const teledir::FieldResult result = check(raw);
        if (result.ok) {
            return result.value;
        }
        std::cout << "  неверно: " << result.error << "\n";
    }
}

std::string ask_birth(const std::string& current) {
    for (;;) {
        const std::string raw = ask("  дата рождения ДД.ММ.ГГГГ"
                                    + (current.empty() ? std::string() : " [" + current + "]")
                                    + " (пусто = нет): ");
        if (raw.empty()) {
            return current;
        }
        const teledir::DateResult result = teledir::check_birth_date(raw);
        if (result.ok) {
            return result.value.human();
        }
        std::cout << "  неверно: " << result.error << "\n";
    }
}

void print_rows(const std::vector<Contact>& rows) {
    std::printf("%-4s %-16s %-14s %-16s %-22s %-12s %-24s %-22s %s\n", "id", "фамилия", "имя",
                "отчество", "адрес", "рождение", "email", "телефон", "тел.");
    for (const Contact& contact : rows) {
        std::printf("%-4lld %-16s %-14s %-16s %-22s %-12s %-24s %-22s %d\n", contact.id,
                    contact.surname.c_str(), contact.name.c_str(), contact.patronymic.c_str(),
                    contact.address.c_str(), contact.birth.human().c_str(), contact.email.c_str(),
                    contact.first_phone().c_str(), static_cast<int>(contact.phones.size()));
    }
    std::printf("всего: %d\n", static_cast<int>(rows.size()));
}

void print_list(PhoneBook& book, SortField field, bool ascending) {
    print_rows(book.visible(field, ascending, Filter{}));
}

bool ask_yes(const std::string& prompt) {
    const std::string answer = ask(prompt + " (д/н): ");
    return answer == "д" || answer == "y" || answer == "yes";
}

std::vector<Phone> ask_phones(const std::vector<Phone>& current) {
    if (!current.empty() && !ask_yes("изменить телефоны?")) {
        return current;
    }
    std::vector<Phone> phones;
    for (;;) {
        std::cout << "  вид (1 рабочий, 2 домашний, 3 служебный): ";
        const std::string kind_text = ask("");
        Phone phone;
        if (kind_text == "2") {
            phone.kind = teledir::PhoneKind::Home;
        } else if (kind_text == "3") {
            phone.kind = teledir::PhoneKind::Office;
        } else {
            phone.kind = teledir::PhoneKind::Work;
        }
        for (;;) {
            const std::string raw = ask("  номер: ");
            const teledir::FieldResult result = teledir::check_phone(raw);
            if (result.ok) {
                phone.number = result.value;
                break;
            }
            std::cout << "  неверно: " << result.error << "\n";
        }
        phones.push_back(phone);
        if (!ask_yes("ещё номер?")) {
            break;
        }
    }
    return phones;
}

void command_add(PhoneBook& book) {
    Contact contact;
    contact.surname = ask_field("фамилия", "", teledir::check_person_name);
    contact.name = ask_field("имя", "", teledir::check_person_name);
    contact.patronymic = ask_field("отчество (пусто = нет)", "", teledir::check_person_name);
    contact.address = ask("адрес (пусто = нет): ");
    contact.email = ask_field("email", "", teledir::check_email);
    const std::string birth = ask_birth("");
    if (!birth.empty()) {
        contact.birth = teledir::check_birth_date(birth).value;
    }
    contact.phones = ask_phones({});

    const std::vector<teledir::ContactIssue> issues = teledir::check_contact(contact);
    if (!issues.empty()) {
        std::cout << "контакт не сохранён:\n";
        for (const teledir::ContactIssue& issue : issues) {
            std::cout << "  " << issue.field << ": " << issue.error << "\n";
        }
        return;
    }
    const Contact stored = book.add(contact);
    std::cout << "сохранён id=" << stored.id << "\n";
}

void command_edit(PhoneBook& book, SortField field, bool ascending) {
    print_list(book, field, ascending);
    const std::string id_text = ask("id для правки (пусто = отмена): ");
    if (id_text.empty()) {
        return;
    }
    const Contact* existing = book.find(std::strtoll(id_text.c_str(), nullptr, 10));
    if (existing == nullptr) {
        std::cout << "нет такого id\n";
        return;
    }
    Contact contact = *existing;
    contact.surname = ask_field("фамилия", contact.surname, teledir::check_person_name);
    contact.name = ask_field("имя", contact.name, teledir::check_person_name);
    contact.patronymic = ask_field("отчество", contact.patronymic, teledir::check_person_name);
    const std::string address = ask("адрес [" + contact.address + "]: ");
    if (!address.empty()) {
        contact.address = address;
    }
    contact.email = ask_field("email", contact.email, teledir::check_email);
    const std::string birth = ask_birth(contact.birth.human());
    if (!birth.empty()) {
        const teledir::DateResult result = teledir::check_birth_date(birth);
        if (result.ok) {
            contact.birth = result.value;
        }
    }
    contact.phones = ask_phones(contact.phones);

    if (!teledir::check_contact(contact).empty()) {
        std::cout << "правка не сохранена: обязательные поля пусты\n";
        return;
    }
    book.update(contact);
    std::cout << "сохранено id=" << contact.id << "\n";
}

void command_remove(PhoneBook& book, SortField field, bool ascending) {
    print_list(book, field, ascending);
    const std::string id_text = ask("id для удаления (пусто = отмена): ");
    if (id_text.empty()) {
        return;
    }
    const long long id = std::strtoll(id_text.c_str(), nullptr, 10);
    if (!ask_yes("удалить id=" + std::to_string(id) + "?")) {
        return;
    }
    book.remove(id);
    std::cout << "удалено id=" << id << "\n";
}

void command_find(PhoneBook& book, SortField field, bool ascending) {
    Filter filter;
    filter.surname = ask("фамилия содержит: ");
    filter.name = ask("имя содержит: ");
    filter.patronymic = ask("отчество содержит: ");
    filter.address = ask("адрес содержит: ");
    filter.birth = ask("дата содержит: ");
    filter.email = ask("email содержит: ");
    filter.phone = ask("телефон содержит: ");
    print_rows(book.visible(field, ascending, filter));
}

bool command_sort(SortField& field, bool& ascending) {
    const std::string text = ask("поле (surname, name, patronymic, address, birth, email, phone): ");
    SortField chosen = field;
    if (!teledir::from_text(text, chosen)) {
        std::cout << "нет такого поля\n";
        return false;
    }
    field = chosen;
    ascending = !ask_yes("по убыванию?");
    std::cout << "сортировка: " << teledir::to_text(field) << (ascending ? " по возрастанию" : " по убыванию")
              << "\n";
    return true;
}

} // namespace

int main(int argc, char** argv) {

    std::string file = "contacts.tsv";
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--file" && i + 1 < argc) {
            file = argv[++i];
        } else if (argument == "--help") {
            std::cout << "teledir-console [--file contacts.tsv]\n";
            return 0;
        }
    }

    try {
        teledir::FileRepository repository(file);
        PhoneBook book(repository);
        book.reload();
        std::cout << "справочник: " << file << ", контактов: " << book.contacts().size() << "\n";

        SortField field = SortField::Surname;
        bool ascending = true;
        for (;;) {
            std::cout << "\n1 список  2 добавить  3 править  4 удалить  5 сортировка  6 поиск  0 выход\n";
            const std::string choice = ask("> ");
            if (choice == "0" || choice.empty()) {
                break;
            }
            try {
                if (choice == "1") {
                    print_list(book, field, ascending);
                } else if (choice == "2") {
                    command_add(book);
                } else if (choice == "3") {
                    command_edit(book, field, ascending);
                } else if (choice == "4") {
                    command_remove(book, field, ascending);
                } else if (choice == "5") {
                    command_sort(field, ascending);
                } else if (choice == "6") {
                    command_find(book, field, ascending);
                } else {
                    std::cout << "нет такого пункта\n";
                }
            } catch (const teledir::StorageError& error) {
                std::cout << "хранилище: " << error.what() << "\n";
            }
        }

        std::cout << "выход\n";
        return 0;
    } catch (const teledir::StorageError& error) {
        std::cerr << "не удалось открыть справочник: " << error.what() << "\n";
        return 1;
    }
}
