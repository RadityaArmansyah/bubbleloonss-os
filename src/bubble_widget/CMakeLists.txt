cmake_minimum_required(VERSION 3.16)

project(BubbleloonsWidget LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)
find_package(SQLite3 REQUIRED)

qt_standard_project_setup()

qt_add_executable(bubble_widget
    main.cpp
    bubble.h
    bubble.cpp
    transactionwidget.h
    transactionwidget.cpp
    setupsaldo.h
    setupsaldo.cpp
    adjustsaldo.h
    adjustsaldo.cpp
    transactionform.h
    transactionform.cpp
    historypage.h
    historypage.cpp

    # Modul database milik tim (tidak diubah).
    # tracker.cpp dan notifikasi.cpp TIDAK dimasukkan karena
    # keduanya punya main() sendiri.
    ../database/database.h
    ../database/database.cpp
    ../database/transaction.h
    ../database/transaction.cpp
)

target_link_libraries(bubble_widget
    PRIVATE
        Qt6::Widgets
        Qt6::Network
        SQLite::SQLite3
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/logo.png
    ${CMAKE_CURRENT_BINARY_DIR}/logo.png
    COPYONLY
)