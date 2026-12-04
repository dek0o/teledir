#include "contactdialog.h"

#include "validators.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace teledir {

namespace {

QString reason(const std::string& text) {
    return QString::fromStdString(text);
}

} // namespace

ContactDialog::ContactDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("Контакт"));
    resize(560, 460);

    surname_ = new QLineEdit(this);
    name_ = new QLineEdit(this);
    patronymic_ = new QLineEdit(this);
    address_ = new QLineEdit(this);
    birth_ = new QLineEdit(this);
    email_ = new QLineEdit(this);
    birth_->setPlaceholderText(QStringLiteral("ДД.ММ.ГГГГ, пусто = нет"));

    auto* form = new QFormLayout;
    form->addRow(QStringLiteral("Фамилия"), surname_);
    form->addRow(QStringLiteral("Имя"), name_);
    form->addRow(QStringLiteral("Отчество"), patronymic_);
    form->addRow(QStringLiteral("Адрес"), address_);
    form->addRow(QStringLiteral("Дата рождения"), birth_);
    form->addRow(QStringLiteral("Email"), email_);

    phones_ = new QTableWidget(0, 2, this);
    phones_->setHorizontalHeaderLabels({QStringLiteral("Вид"), QStringLiteral("Номер")});
    phones_->horizontalHeader()->setStretchLastSection(true);

    auto* add = new QPushButton(QStringLiteral("Добавить номер"), this);
    auto* drop = new QPushButton(QStringLiteral("Удалить номер"), this);
    auto* phone_buttons = new QHBoxLayout;
    phone_buttons->addWidget(add);
    phone_buttons->addWidget(drop);
    phone_buttons->addStretch();

    errors_ = new QLabel(this);
    errors_->setWordWrap(true);
    errors_->setStyleSheet(QStringLiteral("color: #a40000;"));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &ContactDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(add, &QPushButton::clicked, this,
            [this] { add_phone_row(PhoneKind::Work, QString()); });
    connect(drop, &QPushButton::clicked, this, [this] { remove_selected_phone(); });

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(new QLabel(QStringLiteral("Телефоны"), this));
    layout->addWidget(phones_);
    layout->addLayout(phone_buttons);
    layout->addWidget(errors_);
    layout->addWidget(buttons);

    add_phone_row(PhoneKind::Work, QString());
}

void ContactDialog::add_phone_row(PhoneKind kind, const QString& number) {
    const int row = phones_->rowCount();
    phones_->insertRow(row);

    auto* combo = new QComboBox(phones_);
    combo->addItem(QStringLiteral("рабочий"), static_cast<int>(PhoneKind::Work));
    combo->addItem(QStringLiteral("домашний"), static_cast<int>(PhoneKind::Home));
    combo->addItem(QStringLiteral("служебный"), static_cast<int>(PhoneKind::Office));
    combo->setCurrentIndex(static_cast<int>(kind));
    phones_->setCellWidget(row, 0, combo);

    phones_->setItem(row, 1, new QTableWidgetItem(number));
}

void ContactDialog::remove_selected_phone() {
    const int row = phones_->currentRow();
    if (row >= 0) {
        phones_->removeRow(row);
    }
}

void ContactDialog::set_contact(const Contact& contact) {
    contact_ = contact;
    surname_->setText(QString::fromStdString(contact.surname));
    name_->setText(QString::fromStdString(contact.name));
    patronymic_->setText(QString::fromStdString(contact.patronymic));
    address_->setText(QString::fromStdString(contact.address));
    birth_->setText(QString::fromStdString(contact.birth.human()));
    email_->setText(QString::fromStdString(contact.email));

    phones_->setRowCount(0);
    for (const Phone& phone : contact.phones) {
        add_phone_row(phone.kind, QString::fromStdString(phone.number));
    }
}

void ContactDialog::accept() {
    QStringList problems;

    const FieldResult surname = check_person_name(surname_->text().toStdString());
    if (!surname.ok) {
        problems << QStringLiteral("Фамилия: %1").arg(reason(surname.error));
    }
    const FieldResult name = check_person_name(name_->text().toStdString());
    if (!name.ok) {
        problems << QStringLiteral("Имя: %1").arg(reason(name.error));
    }
    FieldResult patronymic;
    patronymic.ok = true;
    if (!patronymic_->text().trimmed().isEmpty()) {
        patronymic = check_person_name(patronymic_->text().toStdString());
        if (!patronymic.ok) {
            problems << QStringLiteral("Отчество: %1").arg(reason(patronymic.error));
        }
    }
    const FieldResult email = check_email(email_->text().toStdString());
    if (!email.ok) {
        problems << QStringLiteral("Email: %1").arg(reason(email.error));
    }
    DateResult birth;
    birth.ok = true;
    if (!birth_->text().trimmed().isEmpty()) {
        birth = check_birth_date(birth_->text().toStdString());
        if (!birth.ok) {
            problems << QStringLiteral("Дата рождения: %1").arg(reason(birth.error));
        }
    }

    std::vector<Phone> phones;
    for (int row = 0; row < phones_->rowCount(); ++row) {
        auto* combo = qobject_cast<QComboBox*>(phones_->cellWidget(row, 0));
        QTableWidgetItem* item = phones_->item(row, 1);
        const std::string number = item == nullptr ? std::string() : item->text().toStdString();
        const FieldResult checked = check_phone(number);
        if (!checked.ok) {
            problems << QStringLiteral("Телефон %1: %2")
                            .arg(row + 1)
                            .arg(reason(checked.error));
            continue;
        }
        Phone phone;
        phone.kind = combo == nullptr ? PhoneKind::Work
                                      : static_cast<PhoneKind>(combo->currentData().toInt());
        phone.number = checked.value;
        phones.push_back(phone);
    }
    if (phones.empty()) {
        problems << QStringLiteral("нужен хотя бы один телефон");
    }

    if (!problems.isEmpty()) {
        errors_->setText(problems.join(QStringLiteral("\n")));
        return;  // keep the dialog open
    }

    contact_.id = contact_.id;
    contact_.surname = surname.value;
    contact_.name = name.value;
    contact_.patronymic = patronymic.ok && !patronymic_->text().trimmed().isEmpty()
        ? patronymic.value
        : std::string();
    contact_.address = address_->text().trimmed().toStdString();
    contact_.birth = birth.ok ? birth.value : Date{};
    contact_.email = email.value;
    contact_.phones = phones;
    errors_->clear();
    QDialog::accept();
}

} // namespace teledir
