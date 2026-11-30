#include <FL/Fl.H>
#include <pqxx/pqxx>

#include <cstdlib>
#include <iostream>
#include <thread>

int main() {
    Fl::lock();

    std::cout << "Service Health Monitor - Stage 0 setup OK\n";
    std::cout << "FLTK version: "
              << FL_MAJOR_VERSION << '.'
              << FL_MINOR_VERSION << '.'
              << FL_PATCH_VERSION << '\n';
    std::cout << "libpqxx version: " << PQXX_VERSION << '\n';
    std::cout << "libpqxx link check: " << pqxx::to_string(42) << '\n';
    std::cout << "CPU threads: " << std::thread::hardware_concurrency() << '\n';

    const char* dbHost = std::getenv("DB_HOST");
    std::cout << "DB_HOST: " << (dbHost ? dbHost : "<not set>") << '\n';

    return 0;
}
