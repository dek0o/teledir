CREATE TABLE IF NOT EXISTS contacts (
    id          BIGSERIAL PRIMARY KEY,
    surname     TEXT NOT NULL,
    name        TEXT NOT NULL,
    patronymic  TEXT NOT NULL DEFAULT '',
    address     TEXT NOT NULL DEFAULT '',
    birth_date  DATE NULL,
    email       TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS phones (
    id          BIGSERIAL PRIMARY KEY,
    contact_id  BIGINT NOT NULL REFERENCES contacts (id) ON DELETE CASCADE,
    kind        TEXT NOT NULL CHECK (kind IN ('work', 'home', 'office')),
    number      TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS phones_contact_id_idx ON phones (contact_id);
