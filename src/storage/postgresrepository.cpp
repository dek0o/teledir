#include "postgresrepository.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

#include <map>

namespace teledir {

namespace {

QString text(const std::string& value) {
    return QString::fromStdString(value);
}

} // namespace

PostgresRepository::PostgresRepository(const PgConfig& config, const std::string& connection_name)
    : config_(config), connection_name_(connection_name) {
    db_ = QSqlDatabase::addDatabase(QStringLiteral("QPSQL"), text(connection_name_));
    db_.setHostName(text(config_.host));
    db_.setPort(config_.port);
    db_.setDatabaseName(text(config_.name));
    db_.setUserName(text(config_.user));
    db_.setPassword(text(config_.password));

    if (!db_.open()) {
        const QString reason = db_.lastError().text();
        throw StorageError("cannot open the database: " + reason.toStdString());
    }

    ensure_schema();
}

PostgresRepository::~PostgresRepository() {
    db_.close();
    db_ = QSqlDatabase();
    QSqlDatabase::removeDatabase(text(connection_name_));
}

std::string PostgresRepository::find_schema() const {
    if (!config_.schema_path.empty()) {
        return config_.schema_path;
    }
    const QStringList candidates = {
        QDir::current().filePath(QStringLiteral("db/schema.sql")),
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("db/schema.sql")),
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../db/schema.sql")),
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("../../db/schema.sql")),
    };
    for (const QString& path : candidates) {
        if (QFileInfo::exists(path)) {
            return path.toStdString();
        }
    }
    throw StorageError("schema.sql not found; looked in db/ next to the working directory and the executable");
}

void PostgresRepository::ensure_schema() {
    if (schema_ready_) {
        return;
    }
    const std::string path = find_schema();
    QFile file(text(path));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw StorageError("cannot read " + path);
    }
    const QString all = QString::fromUtf8(file.readAll());

    // skip comment lines
    QString plain;
    for (const QString& line : all.split(QChar('\n'))) {
        if (line.trimmed().startsWith(QStringLiteral("--"))) {
            continue;
        }
        plain += line;
        plain += QChar('\n');
    }

    for (const QString& raw : plain.split(QChar(';'), Qt::SkipEmptyParts)) {
        const QString statement = raw.trimmed();
        if (statement.isEmpty()) {
            continue;
        }
        QSqlQuery query(db_);
        if (!query.exec(statement)) {
            throw StorageError("schema statement failed: " + query.lastError().text().toStdString());
        }
    }
    schema_ready_ = true;
}

void PostgresRepository::begin(const char* what) {
    if (!db_.transaction()) {
        throw StorageError(std::string("cannot start a transaction for ") + what + ": "
                           + db_.lastError().text().toStdString());
    }
}

void PostgresRepository::commit(const char* what) {
    if (!db_.commit()) {
        const QString reason = db_.lastError().text();
        db_.rollback();
        throw StorageError(std::string("cannot commit ") + what + ": " + reason.toStdString());
    }
}

void PostgresRepository::rollback(const char*, const QString&) {
    db_.rollback();
}

std::vector<Contact> PostgresRepository::load_all() {
    std::vector<Contact> contacts;
    std::map<long long, std::size_t> index;

    QSqlQuery read(db_);
    if (!read.exec(QStringLiteral(
            "SELECT id, surname, name, patronymic, address, birth_date, email "
            "FROM contacts ORDER BY id"))) {
        throw StorageError("cannot read contacts: " + read.lastError().text().toStdString());
    }
    while (read.next()) {
        Contact contact;
        contact.id = read.value(0).toLongLong();
        contact.surname = read.value(1).toString().toStdString();
        contact.name = read.value(2).toString().toStdString();
        contact.patronymic = read.value(3).toString().toStdString();
        contact.address = read.value(4).toString().toStdString();
        if (!read.value(5).isNull()) {
            const QDate date = read.value(5).toDate();
            contact.birth.year = date.year();
            contact.birth.month = date.month();
            contact.birth.day = date.day();
        }
        contact.email = read.value(6).toString().toStdString();
        index[contact.id] = contacts.size();
        contacts.push_back(contact);
    }

    QSqlQuery phones(db_);
    if (!phones.exec(QStringLiteral(
            "SELECT contact_id, kind, number FROM phones ORDER BY contact_id, id"))) {
        throw StorageError("cannot read phones: " + phones.lastError().text().toStdString());
    }
    while (phones.next()) {
        const long long id = phones.value(0).toLongLong();
        const auto found = index.find(id);
        if (found == index.end()) {
            continue;  // not expected because of the foreign key
        }
        Phone phone;
        if (!from_text(phones.value(1).toString().toStdString(), phone.kind)) {
            phone.kind = PhoneKind::Work;
        }
        phone.number = phones.value(2).toString().toStdString();
        contacts[found->second].phones.push_back(phone);
    }

    return contacts;
}

Contact PostgresRepository::insert(const Contact& contact) {
    begin("insert");
    QSqlQuery query(db_);
    query.prepare(QStringLiteral(
        "INSERT INTO contacts (surname, name, patronymic, address, birth_date, email) "
        "VALUES (?, ?, ?, ?, ?, ?) RETURNING id"));
    query.addBindValue(text(contact.surname));
    query.addBindValue(text(contact.name));
    query.addBindValue(text(contact.patronymic));
    query.addBindValue(text(contact.address));
    query.addBindValue(contact.birth.empty() ? QVariant(QMetaType(QMetaType::QDate))
                                             : QVariant(contact.birth.iso().empty()
                                                            ? QDate()
                                                            : QDate::fromString(
                                                                  text(contact.birth.iso()),
                                                                  Qt::ISODate)));
    query.addBindValue(text(contact.email));

    if (!query.exec() || !query.next()) {
        const QString reason = query.lastError().text();
        rollback("insert", reason);
        throw StorageError("cannot insert a contact: " + reason.toStdString());
    }
    Contact stored = contact;
    stored.id = query.value(0).toLongLong();
    query.finish();

    for (const Phone& phone : contact.phones) {
        QSqlQuery phone_query(db_);
        phone_query.prepare(QStringLiteral(
            "INSERT INTO phones (contact_id, kind, number) VALUES (?, ?, ?)"));
        phone_query.addBindValue(stored.id);
        phone_query.addBindValue(text(to_text(phone.kind)));
        phone_query.addBindValue(text(phone.number));
        if (!phone_query.exec()) {
            const QString reason = phone_query.lastError().text();
            rollback("insert phones", reason);
            throw StorageError("cannot insert a phone: " + reason.toStdString());
        }
    }
    commit("insert");

    return stored;
}

void PostgresRepository::update(const Contact& contact) {
    begin("update");
    QSqlQuery query(db_);
    query.prepare(QStringLiteral(
        "UPDATE contacts SET surname = ?, name = ?, patronymic = ?, address = ?, birth_date = ?, "
        "email = ? WHERE id = ?"));
    query.addBindValue(text(contact.surname));
    query.addBindValue(text(contact.name));
    query.addBindValue(text(contact.patronymic));
    query.addBindValue(text(contact.address));
    query.addBindValue(contact.birth.empty()
                           ? QVariant(QMetaType(QMetaType::QDate))
                           : QVariant(QDate::fromString(text(contact.birth.iso()), Qt::ISODate)));
    query.addBindValue(text(contact.email));
    query.addBindValue(contact.id);
    if (!query.exec()) {
        const QString reason = query.lastError().text();
        rollback("update", reason);
        throw StorageError("cannot update a contact: " + reason.toStdString());
    }

    QSqlQuery drop(db_);
    drop.prepare(QStringLiteral("DELETE FROM phones WHERE contact_id = ?"));
    drop.addBindValue(contact.id);
    if (!drop.exec()) {
        const QString reason = drop.lastError().text();
        rollback("update phones", reason);
        throw StorageError("cannot replace phones: " + reason.toStdString());
    }
    for (const Phone& phone : contact.phones) {
        QSqlQuery phone_query(db_);
        phone_query.prepare(QStringLiteral(
            "INSERT INTO phones (contact_id, kind, number) VALUES (?, ?, ?)"));
        phone_query.addBindValue(contact.id);
        phone_query.addBindValue(text(to_text(phone.kind)));
        phone_query.addBindValue(text(phone.number));
        if (!phone_query.exec()) {
            const QString reason = phone_query.lastError().text();
            rollback("update phones", reason);
            throw StorageError("cannot insert a phone: " + reason.toStdString());
        }
    }
    commit("update");

}

void PostgresRepository::remove(long long id) {
    begin("remove");
    QSqlQuery query(db_);
    query.prepare(QStringLiteral("DELETE FROM contacts WHERE id = ?"));
    query.addBindValue(id);
    if (!query.exec()) {
        const QString reason = query.lastError().text();
        rollback("remove", reason);
        throw StorageError("cannot delete a contact: " + reason.toStdString());
    }
    commit("remove");

}

} // namespace teledir
