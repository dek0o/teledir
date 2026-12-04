#pragma once

#include <QDialog>

#include "contact.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace teledir {

class ContactDialog : public QDialog {
    Q_OBJECT

public:
    explicit ContactDialog(QWidget* parent = nullptr);

    void set_contact(const Contact& contact);
    Contact contact() const { return contact_; }

public slots:
    void accept() override;

private:
    void add_phone_row(teledir::PhoneKind kind, const QString& number);
    void remove_selected_phone();

    QLineEdit* surname_ = nullptr;
    QLineEdit* name_ = nullptr;
    QLineEdit* patronymic_ = nullptr;
    QLineEdit* address_ = nullptr;
    QLineEdit* birth_ = nullptr;
    QLineEdit* email_ = nullptr;
    QTableWidget* phones_ = nullptr;
    QLabel* errors_ = nullptr;
    Contact contact_;
};

} // namespace teledir
