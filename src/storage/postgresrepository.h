#pragma once

#include <QSqlDatabase>
#include <QString>

#include <string>
#include <vector>

#include "contactrepository.h"

namespace teledir {

struct PgConfig {
    std::string host = "localhost";
    int port = 5432;
    std::string name = "teledir";
    std::string user = "teledir";
    std::string password;
    std::string schema_path;  // empty: look in the default places
};

class PostgresRepository : public ContactRepository {
public:
    explicit PostgresRepository(const PgConfig& config, const std::string& connection_name = "teledir");
    ~PostgresRepository() override;

    std::vector<Contact> load_all() override;
    Contact insert(const Contact& contact) override;
    void update(const Contact& contact) override;
    void remove(long long id) override;

private:
    void ensure_schema();

    std::string find_schema() const;
    void begin(const char* what);
    void commit(const char* what);
    void rollback(const char* what, const QString& reason);

    PgConfig config_;
    QSqlDatabase db_;
    std::string connection_name_;
    bool schema_ready_ = false;
};

} // namespace teledir
