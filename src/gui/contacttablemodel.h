#pragma once

#include <QAbstractTableModel>
#include <QString>
#include <QVector>

#include "contact.h"
#include "phonebook.h"

namespace teledir {

class ContactTableModel : public QAbstractTableModel {
    Q_OBJECT

public:
    enum Column { Surname = 0, Name, Patronymic, Address, Birth, Email, Phone, ColumnCount };
    enum Role { IdRole = Qt::UserRole + 1 };

    explicit ContactTableModel(PhoneBook& book, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void sort(int column, Qt::SortOrder order = Qt::AscendingOrder) override;

    void set_filter(const Filter& filter);

    void refresh();

    long long id_at(int row) const;

private:
    PhoneBook& book_;
    Filter filter_;
    SortField field_ = SortField::Surname;
    bool ascending_ = true;
    QVector<Contact> rows_;
};

} // namespace teledir
