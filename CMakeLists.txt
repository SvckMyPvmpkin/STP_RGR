cmake_minimum_required(VERSION 3.20)

project(service_monitor VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

set(FLTK_SKIP_OPENGL TRUE)
set(FLTK_SKIP_FORMS TRUE)
set(FLTK_SKIP_IMAGES TRUE)
find_package(FLTK REQUIRED)

find_package(libpqxx CONFIG QUIET)
if(NOT libpqxx_FOUND)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)
endif()

add_library(domain STATIC
    src/domain/Endpoint.cpp
    src/domain/Incident.cpp
)

add_library(repository STATIC
    src/repository/DbConfig.cpp
    src/repository/PgEndpointRepository.cpp
    src/repository/PgCheckRecordRepository.cpp
    src/repository/PgIncidentRepository.cpp
)

target_include_directories(repository PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(repository PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(repository PUBLIC domain)
if(TARGET libpqxx::pqxx)
    target_link_libraries(repository PRIVATE libpqxx::pqxx)
else()
    target_link_libraries(repository PRIVATE PkgConfig::PQXX)
endif()

target_include_directories(domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(domain PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_library(ui STATIC
    src/ui/EndpointDialog.cpp
    src/ui/EndpointTable.cpp
    src/ui/MainWindow.cpp
)
target_include_directories(ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ui PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(ui PUBLIC
    domain
    service
)

if(TARGET fltk::fltk)
    target_link_libraries(ui PUBLIC fltk::fltk)
elseif(TARGET fltk)
    target_link_libraries(ui PUBLIC fltk)
else()
    target_include_directories(ui PUBLIC ${FLTK_INCLUDE_DIR} ${FLTK_INCLUDE_DIRS})
    target_link_libraries(ui PUBLIC ${FLTK_LIBRARIES})
endif()

add_library(service STATIC
    src/service/MonitorService.cpp
    src/service/MonitorWorker.cpp
    src/service/TcpHealthChecker.cpp
)
target_include_directories(service PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(service PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_link_libraries(service PUBLIC
    domain
    Threads::Threads
)

add_executable(service_monitor
    src/main.cpp
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(service_monitor PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_include_directories(service_monitor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(TARGET fltk::fltk)
    target_link_libraries(service_monitor PRIVATE fltk::fltk)
elseif(TARGET fltk)
    target_link_libraries(service_monitor PRIVATE fltk)
else()
    target_include_directories(service_monitor PRIVATE ${FLTK_INCLUDE_DIR} ${FLTK_INCLUDE_DIRS})
    target_link_libraries(service_monitor PRIVATE ${FLTK_LIBRARIES})
endif()

if(TARGET libpqxx::pqxx)
    target_link_libraries(service_monitor PRIVATE libpqxx::pqxx)
else()
    target_link_libraries(service_monitor PRIVATE PkgConfig::PQXX)
endif()

add_executable(endpoint_tests tests/EndpointTests.cpp)
target_link_libraries(endpoint_tests PRIVATE domain)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(endpoint_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME EndpointTests COMMAND endpoint_tests)

add_executable(monitor_service_tests tests/MonitorServiceTests.cpp)
target_link_libraries(monitor_service_tests PRIVATE service domain)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(monitor_service_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_test(NAME MonitorServiceTests COMMAND monitor_service_tests)

target_link_libraries(service_monitor PRIVATE
    service
    domain
    repository
    ui
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

enable_testing()
