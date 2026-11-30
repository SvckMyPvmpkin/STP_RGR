# Service Health Monitor

Десктопное приложение на C++ (FLTK) для мониторинга доступности сетевых сервисов (TCP) с сохранением истории проверок и инцидентов в PostgreSQL.

## Архитектура

- `src/domain/` — предметные сущности (`Endpoint`, `CheckRecord`, `Incident`), правила переходов состояний и интерфейсы зависимостей.
- `src/repository/` — загрузка конфигурации (`DbConfig`) и доступ к PostgreSQL через `libpqxx` (параметризованные запросы).
- `src/service/` — бизнес-логика (`MonitorService`), неблокирующий TCP-чекер (`TcpHealthChecker`) и фоновый поток мониторинга (`MonitorWorker`).
- `src/ui/` — графический интерфейс на FLTK (`MainWindow`, `EndpointTable`, `EndpointDialog`).
- `sql/init.sql` — SQL-скрипт инициализации схемы базы данных.
- `tests/` — модульные тесты доменной модели и сервиса.

---

## 1. Зависимости

- Компилятор с поддержкой **C++17** (GCC 9+, Clang 10+)
- **CMake** >= 3.20 и **pkg-config**
- **FLTK** >= 1.3 (`libfltk1.3-dev`)
- **PostgreSQL** и **libpqxx** (`postgresql`, `libpqxx-dev`, `libpq-dev`)

Установка зависимостей в Ubuntu / Debian:
```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config libfltk1.3-dev libpqxx-dev libpq-dev postgresql
```

## 2. Работа с PostgreSQL

```bash
sudo systemctl start postgresql
sudo -u postgres psql -c "CREATE USER monitor_user WITH PASSWORD 'monitor_pass';"
sudo -u postgres psql -c "CREATE DATABASE service_monitor OWNER monitor_user;"
psql -h localhost -U monitor_user -d service_monitor -f sql/init.sql
```

## 3. Копирование переменных окружения

```bash
cp .env.example .env
```

## 4. Сборка и запуск приложения

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/service_monitor
```
