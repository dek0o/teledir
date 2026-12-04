#include "mainwindow.h"

#include "contactdialog.h"
#include "contacttablemodel.h"

#include <QGridLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

namespace teledir {

MainWindow::MainWindow(PhoneBook& book, QWidget* parent)
    : QMainWindow(parent), book_(book) {
    setWindowTitle(QStringLiteral("Телефонный справочник"));
    resize(1100, 620);

    model_ = new ContactTableModel(book_, this);
    table_ = new QTableView(this);
    table_->setModel(model_);
    table_->setSortingEnabled(true);
    table_->sortByColumn(ContactTableModel::Surname, Qt::AscendingOrder);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->horizontalHeader()->setStretchLastSection(true);

    auto* toolbar = addToolBar(QStringLiteral("Действия"));
    QAction* add = toolbar->addAction(QStringLiteral("Добавить"));
    QAction* edit = toolbar->addAction(QStringLiteral("Изменить"));
    QAction* remove = toolbar->addAction(QStringLiteral("Удалить"));
    connect(add, &QAction::triggered, this, &MainWindow::add_contact);
    connect(edit, &QAction::triggered, this, &MainWindow::edit_contact);
    connect(remove, &QAction::triggered, this, &MainWindow::delete_contact);

    auto* filters = new QGridLayout;
    filter_surname_ = new QLineEdit(this);
    filter_name_ = new QLineEdit(this);
    filter_patronymic_ = new QLineEdit(this);
    filter_address_ = new QLineEdit(this);
    filter_birth_ = new QLineEdit(this);
    filter_email_ = new QLineEdit(this);
    filter_phone_ = new QLineEdit(this);

    const QList<QPair<QLabel*, QLineEdit*>> boxes = {
        {new QLabel(QStringLiteral("Фамилия"), this), filter_surname_},
        {new QLabel(QStringLiteral("Имя"), this), filter_name_},
        {new QLabel(QStringLiteral("Отчество"), this), filter_patronymic_},
        {new QLabel(QStringLiteral("Адрес"), this), filter_address_},
        {new QLabel(QStringLiteral("Дата"), this), filter_birth_},
        {new QLabel(QStringLiteral("Email"), this), filter_email_},
        {new QLabel(QStringLiteral("Телефон"), this), filter_phone_},
    };
    for (int i = 0; i < boxes.size(); ++i) {
        filters->addWidget(boxes.at(i).first, 0, i);
        filters->addWidget(boxes.at(i).second, 1, i);
        connect(boxes.at(i).second, &QLineEdit::textChanged, this, &MainWindow::filter_changed);
    }

    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->addLayout(filters);
    layout->addWidget(table_);
    setCentralWidget(central);

}

void MainWindow::apply_filter() {
    Filter filter;
    filter.surname = filter_surname_->text().toStdString();
    filter.name = filter_name_->text().toStdString();
    filter.patronymic = filter_patronymic_->text().toStdString();
    filter.address = filter_address_->text().toStdString();
    filter.birth = filter_birth_->text().toStdString();
    filter.email = filter_email_->text().toStdString();
    filter.phone = filter_phone_->text().toStdString();
    model_->set_filter(filter);
}

void MainWindow::filter_changed() {
    apply_filter();
}

void MainWindow::add_contact() {
    ContactDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    try {
        book_.add(dialog.contact());
        model_->refresh();
    } catch (const StorageError& error) {
        show_error(QString::fromStdString(error.what()));
    }
}

void MainWindow::edit_contact() {
    const QModelIndex current = table_->currentIndex();
    if (!current.isValid()) {
        show_error(QStringLiteral("Выберите контакт"));
        return;
    }
    const long long id = model_->id_at(current.row());
    const Contact* existing = book_.find(id);
    if (existing == nullptr) {
        model_->refresh();
        return;
    }
    ContactDialog dialog(this);
    dialog.set_contact(*existing);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    try {
        book_.update(dialog.contact());
        model_->refresh();
    } catch (const StorageError& error) {
        show_error(QString::fromStdString(error.what()));
    }
}

void MainWindow::delete_contact() {
    const QModelIndex current = table_->currentIndex();
    if (!current.isValid()) {
        show_error(QStringLiteral("Выберите контакт"));
        return;
    }
    const long long id = model_->id_at(current.row());
    const Contact* existing = book_.find(id);
    if (existing == nullptr) {
        model_->refresh();
        return;
    }
    const QString question = QStringLiteral("Удалить %1 %2?")
                                 .arg(QString::fromStdString(existing->surname),
                                      QString::fromStdString(existing->name));
    if (QMessageBox::question(this, QStringLiteral("Удаление"), question) != QMessageBox::Yes) {
        return;
    }
    try {
        book_.remove(id);
        model_->refresh();
    } catch (const StorageError& error) {
        show_error(QString::fromStdString(error.what()));
    }
}

void MainWindow::show_error(const QString& text) {
    QMessageBox::warning(this, QStringLiteral("Ошибка"), text);
}

} // namespace teledir
