#pragma once

#include <QMainWindow>

#include "phonebook.h"

class QLineEdit;
class QTableView;

namespace teledir {

class ContactTableModel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(PhoneBook& book, QWidget* parent = nullptr);

private slots:
    void filter_changed();
    void add_contact();
    void edit_contact();
    void delete_contact();

private:
    void apply_filter();
    void show_error(const QString& text);

    PhoneBook& book_;
    ContactTableModel* model_ = nullptr;
    QTableView* table_ = nullptr;
    QLineEdit* filter_surname_ = nullptr;
    QLineEdit* filter_name_ = nullptr;
    QLineEdit* filter_patronymic_ = nullptr;
    QLineEdit* filter_address_ = nullptr;
    QLineEdit* filter_birth_ = nullptr;
    QLineEdit* filter_email_ = nullptr;
    QLineEdit* filter_phone_ = nullptr;
};

} // namespace teledir
