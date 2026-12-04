#include "contacttablemodel.h"

namespace teledir {

namespace {

SortField field_of(int column) {
    switch (column) {
    case ContactTableModel::Surname:
        return SortField::Surname;
    case ContactTableModel::Name:
        return SortField::Name;
    case ContactTableModel::Patronymic:
        return SortField::Patronymic;
    case ContactTableModel::Address:
        return SortField::Address;
    case ContactTableModel::Birth:
        return SortField::Birth;
    case ContactTableModel::Email:
        return SortField::Email;
    default:
        return SortField::Phone;
    }
}

} // namespace

ContactTableModel::ContactTableModel(PhoneBook& book, QObject* parent)
    : QAbstractTableModel(parent), book_(book) {
    refresh();
}

int ContactTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : rows_.size();
}

int ContactTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant ContactTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= rows_.size()) {
        return QVariant();
    }
    const Contact& contact = rows_.at(index.row());
    if (role == IdRole) {
        return QVariant::fromValue<qlonglong>(contact.id);
    }
    if (role != Qt::DisplayRole) {
        return QVariant();
    }
    switch (index.column()) {
    case Surname:
        return QString::fromStdString(contact.surname);
    case Name:
        return QString::fromStdString(contact.name);
    case Patronymic:
        return QString::fromStdString(contact.patronymic);
    case Address:
        return QString::fromStdString(contact.address);
    case Birth:
        return QString::fromStdString(contact.birth.human());
    case Email:
        return QString::fromStdString(contact.email);
    case Phone:
        return QString::fromStdString(contact.first_phone());
    default:
        return QVariant();
    }
}

QVariant ContactTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) {
        return QAbstractTableModel::headerData(section, orientation, role);
    }
    switch (section) {
    case Surname:
        return QStringLiteral("Фамилия");
    case Name:
        return QStringLiteral("Имя");
    case Patronymic:
        return QStringLiteral("Отчество");
    case Address:
        return QStringLiteral("Адрес");
    case Birth:
        return QStringLiteral("Дата рождения");
    case Email:
        return QStringLiteral("Email");
    case Phone:
        return QStringLiteral("Телефон");
    default:
        return QVariant();
    }
}

void ContactTableModel::sort(int column, Qt::SortOrder order) {
    field_ = field_of(column);
    ascending_ = (order == Qt::AscendingOrder);
    refresh();
}

void ContactTableModel::set_filter(const Filter& filter) {
    filter_ = filter;
    refresh();
}

void ContactTableModel::refresh() {
    beginResetModel();
    rows_.clear();
    for (const Contact& contact : book_.visible(field_, ascending_, filter_)) {
        rows_.append(contact);
    }
    endResetModel();
}

long long ContactTableModel::id_at(int row) const {
    return (row >= 0 && row < rows_.size()) ? rows_.at(row).id : 0;
}

} // namespace teledir
