cmake_minimum_required(VERSION 3.25)
project(license_server VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
set(FETCHCONTENT_QUIET OFF)

# ─── System dependencies (must come before sqlpp23 so its targets exist) ──────
find_package(OpenSSL REQUIRED)
find_package(CURL    REQUIRED)
find_package(SQLite3 REQUIRED)

find_library(MARIADB_LIB NAMES mariadb mysqlclient REQUIRED)
find_path(MARIADB_INCLUDE_DIR NAMES mysql.h PATH_SUFFIXES mysql mariadb REQUIRED)

# sqlpp23 uses non-standard target names; create aliases before it configures
if(NOT TARGET SQLite::SQLite3)
    add_library(SQLite::SQLite3 ALIAS SQLite3::SQLite3)
endif()
if(NOT TARGET MariaDB::MariaDB)
    add_library(MariaDB::MariaDB IMPORTED INTERFACE)
    set_target_properties(MariaDB::MariaDB PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${MARIADB_INCLUDE_DIR}"
        INTERFACE_LINK_LIBRARIES      "${MARIADB_LIB}"
    )
endif()

# ─── Asio (standalone, required by Crow) ─────────────────────────────────────
FetchContent_Declare(asio
    GIT_REPOSITORY https://github.com/chriskohlhoff/asio.git
    GIT_TAG        asio-1-30-2
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(asio)
set(ASIO_INCLUDE_DIR "${asio_SOURCE_DIR}/asio/include" CACHE PATH "" FORCE)

# ─── Crow (REST framework) ────────────────────────────────────────────────────
FetchContent_Declare(Crow
    GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
    GIT_TAG        v1.2.1.2
    GIT_SHALLOW    TRUE
)

# ─── jwt-cpp ──────────────────────────────────────────────────────────────────
FetchContent_Declare(jwt-cpp
    GIT_REPOSITORY https://github.com/Thalhammer/jwt-cpp.git
    GIT_TAG        v0.7.1
    GIT_SHALLOW    TRUE
)
set(JWT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JWT_DISABLE_PICOJSON OFF CACHE BOOL "" FORCE)

# ─── rapidyaml ────────────────────────────────────────────────────────────────
FetchContent_Declare(ryml
    GIT_REPOSITORY https://github.com/biojppm/rapidyaml.git
    GIT_TAG        v0.7.1
    GIT_SHALLOW    TRUE
    GIT_SUBMODULES_RECURSE TRUE
)

# ─── nlohmann/json ────────────────────────────────────────────────────────────
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(JSON_Install    OFF CACHE BOOL "" FORCE)

# ─── sqlpp23 ──────────────────────────────────────────────────────────────────
set(BUILD_SQLITE3_CONNECTOR ON  CACHE BOOL "" FORCE)
set(BUILD_MARIADB_CONNECTOR ON  CACHE BOOL "" FORCE)
set(BUILD_MYSQL_CONNECTOR   OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING           OFF CACHE BOOL "" FORCE)
set(DEPENDENCY_CHECK        OFF CACHE BOOL "" FORCE)

FetchContent_Declare(sqlpp23
    GIT_REPOSITORY https://github.com/rbock/sqlpp23.git
    GIT_TAG        fe28be1da87232df16bb89f9c19dad7fb375d119
    GIT_SHALLOW    TRUE
)

# sqlpp23 needs its own cmake/modules for FindMariaDB, etc.
# Use GetProperties+Populate to inject the module path before add_subdirectory.
FetchContent_GetProperties(sqlpp23)
if(NOT sqlpp23_POPULATED)
    FetchContent_Populate(sqlpp23)
    list(APPEND CMAKE_MODULE_PATH "${sqlpp23_SOURCE_DIR}/cmake/modules")
    add_subdirectory("${sqlpp23_SOURCE_DIR}" "${sqlpp23_BINARY_DIR}")
endif()

# ─── Remaining FetchContent ───────────────────────────────────────────────────
FetchContent_MakeAvailable(Crow jwt-cpp ryml nlohmann_json)

# ─── Source files ─────────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/config/Config.cpp
    src/database/Database.cpp
    src/auth/JwksManager.cpp
    src/auth/JwtVerifier.cpp
    src/auth/OAuthManager.cpp
    src/session/SessionManager.cpp
    src/services/AppService.cpp
    src/services/LicenseService.cpp
    src/services/GroupService.cpp
    src/services/UserService.cpp
    src/api/Router.cpp
    src/api/handlers/OAuthHandler.cpp
    src/utils/HttpUtils.cpp
    src/utils/UuidUtils.cpp
    src/utils/TimeUtils.cpp
)

add_executable(license_server ${SOURCES})

target_include_directories(license_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${MARIADB_INCLUDE_DIR}
)

target_link_libraries(license_server PRIVATE
    sqlpp23::core
    sqlpp23::sqlite3
    sqlpp23::mariadb
    Crow::Crow
    jwt-cpp::jwt-cpp
    ryml::ryml
    nlohmann_json::nlohmann_json
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    ${MARIADB_LIB}
)

target_compile_options(license_server PRIVATE
    -Wall -Wextra -Wpedantic
    -Wno-unused-parameter
)

install(TARGETS license_server RUNTIME DESTINATION bin)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/dist/
        DESTINATION share/license_server/static
        OPTIONAL)
