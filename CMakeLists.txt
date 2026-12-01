# =====================================================================
#  Sporto klubo narystės valdymo sistema – CMake projekto failas
#  Atidaroma: Visual Studio 2022 (File > Open > Folder) arba Qt Creator.
#  Qt kelias nurodomas CMakePresets.json (CMAKE_PREFIX_PATH).
#
#  Struktūra:
#    sportoklubas_core  – statinė biblioteka: domenas, saugumas, duomenys, servisai (BE UI)
#    SportoKlubas       – programa (Qt Widgets langai + main.cpp)
#    test_*             – QTest testai, naudoja tą pačią core biblioteką
# =====================================================================
cmake_minimum_required(VERSION 3.22)

project(SportoKlubas VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Reikalingi Qt moduliai: Core, Gui, Widgets, Sql, Test
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Widgets Sql Test)

# Įjungia AUTOMOC / AUTOUIC (Q_OBJECT klasėms ir .ui failams)
qt_standard_project_setup()

# MSVC: /utf-8 – kad lietuviškos raidės kode (ąčęėįšųūž) būtų teisingai suprastos;
# /permissive- – griežtesnis standarto laikymasis; /W4 – daugiau įspėjimų.
if(MSVC)
    add_compile_options(/utf-8 /permissive- /W4)
endif()

# ---------------------------------------------------------------------
# 1. Core biblioteka: domenas + saugumas + duomenų prieiga + servisai
# ---------------------------------------------------------------------
add_library(sportoklubas_core STATIC
    # domenas
    src/domain/Core.h            src/domain/Core.cpp
    src/domain/Entities.h        src/domain/Entities.cpp
    src/domain/Accounts.h        src/domain/Accounts.cpp
    src/domain/Memberships.h     src/domain/Memberships.cpp
    src/domain/Pricing.h         src/domain/Pricing.cpp
    # saugumas
    src/security/Security.h      src/security/Security.cpp
    # duomenų prieiga
    src/data/Repositories.h
    src/data/DatabaseManager.h   src/data/DatabaseManager.cpp
    src/data/SqliteRepositories.h src/data/SqliteRepositories.cpp
    # servisai
    src/services/AccountServices.h      src/services/AccountServices.cpp
    src/services/ClubServices.h         src/services/ClubServices.cpp
    src/services/SubscriptionServices.h src/services/SubscriptionServices.cpp
)

# Leidžia rašyti #include "domain/Entities.h" nuo src/ aplanko
target_include_directories(sportoklubas_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Core NEnaudoja Widgets – logika nepriklauso nuo langų
target_link_libraries(sportoklubas_core PUBLIC Qt6::Core Qt6::Sql)

# SQL skriptai įkompiliuojami į programą kaip Qt resursai (":/sql/schema.sql")
qt_add_resources(sportoklubas_core "sql_scripts"
    PREFIX "/"
    BASE resources
    FILES
        resources/sql/schema.sql
        resources/sql/seed.sql
)

# ---------------------------------------------------------------------
# 2. Programa (Qt Widgets)
# ---------------------------------------------------------------------
set(APP_UI_SOURCES
    src/app/App.h        src/app/App.cpp
    src/ui/UiCommon.h    src/ui/UiCommon.cpp
    src/ui/Dialogs.h     src/ui/Dialogs.cpp
    src/ui/Widgets.h     src/ui/Widgets.cpp
    src/ui/Windows.h     src/ui/Windows.cpp
)

qt_add_executable(SportoKlubas WIN32 src/main.cpp ${APP_UI_SOURCES})

target_link_libraries(SportoKlubas PRIVATE sportoklubas_core Qt6::Gui Qt6::Widgets)

# Windows: po kompiliavimo nukopijuoja reikalingas Qt DLL (ir SQLite tvarkyklę) šalia .exe
if(WIN32)
    get_target_property(_qmake_path Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${_qmake_path}" DIRECTORY)
    find_program(WINDEPLOYQT_EXE windeployqt HINTS "${QT_BIN_DIR}")
    if(WINDEPLOYQT_EXE)
        add_custom_command(TARGET SportoKlubas POST_BUILD
            COMMAND "${WINDEPLOYQT_EXE}" --no-translations --no-compiler-runtime
                    "$<TARGET_FILE:SportoKlubas>"
            COMMENT "windeployqt: kopijuojamos Qt bibliotekos")
    endif()
endif()

# Pagalbinis įrankis: visų langų ekrano nuotraukos (cmake -DSPORTOKLUBAS_SCREENSHOTS=ON)
option(SPORTOKLUBAS_SCREENSHOTS "Kompiliuoti ekrano nuotraukų įrankį ui_screens" OFF)
if(SPORTOKLUBAS_SCREENSHOTS)
    qt_add_executable(ui_screens tools/ScreenshotTool.cpp ${APP_UI_SOURCES})
    target_link_libraries(ui_screens PRIVATE sportoklubas_core Qt6::Gui Qt6::Widgets)
    set_target_properties(ui_screens PROPERTIES WIN32_EXECUTABLE OFF)
endif()

# ---------------------------------------------------------------------
# 3. Testai (Qt Test). Kiekvienas testų failas – atskiras .exe
# ---------------------------------------------------------------------
enable_testing()

# Testai pridedami 7 etape; kol jų failų nėra, ši dalis praleidžiama
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/fakes/FakeRepositories.h)

function(add_qt_test test_name source_file)
    qt_add_executable(${test_name} ${source_file} tests/fakes/FakeRepositories.h)
    target_include_directories(${test_name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(${test_name} PRIVATE sportoklubas_core Qt6::Test)
    set_target_properties(${test_name} PROPERTIES WIN32_EXECUTABLE OFF)
    add_test(NAME ${test_name} COMMAND ${test_name})
    # Kad testai rastų Qt DLL paleidžiant per CTest / Test Explorer
    if(WIN32 AND QT_BIN_DIR)
        set_tests_properties(${test_name} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QT_BIN_DIR}")
    endif()
endfunction()

add_qt_test(test_pricing             tests/TestPricing.cpp)             # T5, T6
add_qt_test(test_subscription_rules  tests/TestSubscriptionRules.cpp)   # T1, T2, T4
add_qt_test(test_permissions         tests/TestPermissions.cpp)         # T3
add_qt_test(test_domain_validation   tests/TestDomainValidation.cpp)    # T7
add_qt_test(test_password_hasher     tests/TestPasswordHasher.cpp)      # T8
add_qt_test(test_sqlite_repositories tests/TestSqliteRepositories.cpp)  # T9
endif()
