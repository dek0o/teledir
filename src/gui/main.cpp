#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>
#include <QStringList>

#include <cstring>
#include <memory>

#include "contactrepository.h"
#include "filerepository.h"
#include "postgresrepository.h"
#include "mainwindow.h"
#include "phonebook.h"

namespace {

QStringList config_candidates(int argc, char** argv) {
    QStringList paths;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) {
            paths << QString::fromLocal8Bit(argv[i + 1]);
        }
    }
    paths << QDir::current().filePath(QStringLiteral("config.ini"));
    paths << QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("config.ini"));
    return paths;
}

QString find_config(const QStringList& paths, QString* tried) {
    for (const QString& path : paths) {
        if (QFileInfo::exists(path)) {
            return path;
        }
        *tried += (tried->isEmpty() ? QString() : QStringLiteral(", ")) + path;
    }
    return QString();
}

} // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);

    QString tried;
    const QString config_path = find_config(config_candidates(argc, argv), &tried);

    QString backend = QStringLiteral("file");
    QString file_path = QStringLiteral("contacts.tsv");
{
        QSettings settings(config_path, QSettings::IniFormat);
        backend = settings.value(QStringLiteral("storage/backend"), QStringLiteral("file")).toString();
        file_path = settings.value(QStringLiteral("storage/file"), QStringLiteral("contacts.tsv")).toString();
    }

    std::unique_ptr<teledir::ContactRepository> repository;
    if (backend == QStringLiteral("file")) {
        repository.reset(new teledir::FileRepository(file_path.toStdString()));
    } else if (backend == QStringLiteral("postgres")) {
        QSettings settings(config_path, QSettings::IniFormat);
        teledir::PgConfig pg;
        pg.host = settings.value(QStringLiteral("database/host"), QStringLiteral("localhost")).toString().toStdString();
        pg.port = settings.value(QStringLiteral("database/port"), 5432).toInt();
        pg.name = settings.value(QStringLiteral("database/name"), QStringLiteral("teledir")).toString().toStdString();
        pg.user = settings.value(QStringLiteral("database/user"), QStringLiteral("teledir")).toString().toStdString();
        pg.password = settings.value(QStringLiteral("database/password")).toString().toStdString();
        pg.schema_path = settings.value(QStringLiteral("database/schema")).toString().toStdString();
        try {
            repository.reset(new teledir::PostgresRepository(pg));
        } catch (const teledir::StorageError& error) {
            QMessageBox::critical(nullptr, QStringLiteral("Хранилище"),
                                  QString::fromStdString(error.what()));
            return 1;
        }
    } else {
        QMessageBox::critical(nullptr, QStringLiteral("Хранилище"),
                              QStringLiteral("Неизвестное хранилище: %1\nКонфиг: %2")
                                  .arg(backend, config_path));
        return 2;
    }

    teledir::PhoneBook book(*repository);
    try {
        book.reload();
    } catch (const teledir::StorageError& error) {
        QMessageBox::critical(nullptr, QStringLiteral("Хранилище"),
                              QString::fromStdString(error.what()));
        return 1;
    }

    teledir::MainWindow window(book);
    window.show();
    const int code = app.exec();
    return code;
}
