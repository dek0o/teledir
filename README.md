# teledir

Телефонный справочник, курсовая работа по ООП.

В проекте две программы:

- console/teledir-console - консольная версия без Qt, контакты хранятся в текстовом файле;
- gui/teledir - версия с окном на Qt 6, контакты хранятся в файле или в базе PostgreSQL.

## Возможности

- поля контакта: фамилия, имя, отчество, адрес, дата рождения, email и любое количество телефонов
  (рабочий, домашний, служебный);
- при создании обязательны имя, фамилия, email и один телефон;
- все поля проверяются регулярными выражениями, дата рождения дополнительно проверяется по календарю
  (длина месяца, високосный год, дата меньше текущей);
- контакты можно добавлять, удалять и редактировать;
- сортировка по выбранному полю и поиск по нескольким полям.

## Сборка

Нужны Qt 6 и компилятор с поддержкой C++17.

```sh
qmake teledir.pro
make
```

Консольная версия Qt не использует. Без qmake ее можно собрать так:

```sh
g++ -std=c++17 -Isrc/core src/console/main.cpp src/core/*.cpp -o teledir-console
```

## Запуск

```sh
./console/teledir-console
./console/teledir-console --file my_contacts.tsv
./gui/teledir
```

По умолчанию контакты пишутся в файл contacts.tsv в текущей папке.

## Выбор хранилища

Хранилище для gui/teledir выбирается в config.ini:

```sh
cp config.example.ini config.ini
```

- backend=file - текстовый файл, путь задается в строке file;
- backend=postgres - база данных, параметры подключения в секции [database].

config.ini ищется в текущей папке и рядом с программой, другой путь можно передать через --config.
Если config.ini нет, используется файл contacts.tsv.

## PostgreSQL

Нужен PostgreSQL 14 или новее и драйвер QPSQL для Qt. Таблицы создаются при первом запуске
по файлу db/schema.sql.

macOS (Homebrew):

```sh
brew install postgresql@18 qt-postgresql
brew services start postgresql@18
createuser -s teledir
createdb -O teledir teledir
```

Windows: в официальной сборке Qt драйвер QPSQL уже есть, рядом с программой должен лежать libpq.dll
из установки PostgreSQL.

Если при запуске появляется ошибка "driver not loaded", значит Qt не нашел драйвер QPSQL.

## Структура классов

Ядро программы не зависит от Qt, поэтому консольная версия собирается без него.

| Класс | Назначение |
|---|---|
| Contact, Phone, Date, PhoneKind | контакт: поля, список телефонов с типом, дата рождения |
| validators | функции проверки полей регулярными выражениями, удаление лишних пробелов, проверка даты |
| ContactRepository | абстрактный класс хранилища: загрузить все, добавить, изменить, удалить |
| StorageError | исключение при ошибке хранилища |
| FileRepository | хранение в текстовом файле, одна строка на контакт |
| PhoneBook | список контактов в памяти, сортировка и поиск |
| main.cpp консольной версии | меню и ввод данных с клавиатуры |
| PostgresRepository | хранение в PostgreSQL через QSqlDatabase |
| ContactTableModel | модель таблицы для QTableView |
| ContactDialog | окно добавления и редактирования контакта |
| MainWindow | главное окно: таблица, поиск, кнопки |

FileRepository и PostgresRepository наследуют ContactRepository, поэтому PhoneBook и окно программы
не зависят от того, где хранятся данные.
