cmake_minimum_required(VERSION 3.16)
project(SubLoop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Svg)

add_executable(SubLoop
    src/main.cpp
    src/MainWindow.cpp
    src/AddSubscriptionDialog.cpp
    src/SubscriptionCardWidget.cpp
    src/db/Database.cpp
    src/import/CsvParser.cpp
    src/import/StatementImporter.cpp
    src/model/Transaction.cpp
    src/model/Subscription.cpp
    src/detect/SubscriptionDetector.cpp
    src/ReminderManager.cpp
    include/MainWindow.h
    include/AddSubscriptionDialog.h
    include/SubscriptionCardWidget.h
    include/Theme.h
    include/i18n.h
    include/DebugClock.h
    include/Autostart.h
    include/ReminderManager.h
    resources/icons.qrc
)

target_include_directories(SubLoop PRIVATE include)
target_link_libraries(SubLoop PRIVATE Qt6::Widgets Qt6::Sql Qt6::Svg)

enable_testing()
add_subdirectory(tests)
