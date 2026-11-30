# Service Health Monitor

Десктопное приложение на C++ (FLTK) для мониторинга доступности сетевых сервисов (TCP) с сохранением истории проверок и инцидентов в PostgreSQL.

## Архитектура проекта

- `domain/` — сущности предметной области (`Endpoint`, `CheckRecord`, `Incident`) и бизнес-правила смены состояний.
- `repository/` — интерфейсы и реализация доступа к PostgreSQL (`libpqxx`, параметризованные запросы).
- `service/` — бизнес-логика, TCP-проверка доступности и фоновый поток мониторинга.
- `cli/` — графический интерфейс на базе FLTK.
- `sql/init.sql` — SQL-скрипт инициализации схемы базы данных.

---

## 1. Зависимости

- Компилятор с поддержкой **C++20** (GCC 11+, Clang 14+ или MSVC)
- **CMake** >= 3.20
- **FLTK** >= 1.3 (`libfltk1.3-dev`)
- **PostgreSQL** и библиотека **libpqxx** (`libpqxx-dev`, `libpq-dev`)

Установка зависимостей в Ubuntu / Debian:
```bash
sudo apt update
sudo apt install -y build-essential cmake libfltk1.3-dev libpqxx-dev libpq-dev postgresql