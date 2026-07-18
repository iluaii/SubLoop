find_package(Qt6 REQUIRED COMPONENTS Test)

add_executable(SubLoopTests
    test_CsvParser.cpp
    ${CMAKE_SOURCE_DIR}/src/import/CsvParser.cpp
)
target_include_directories(SubLoopTests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(SubLoopTests PRIVATE Qt6::Test Qt6::Widgets)

add_test(NAME SubLoopTests COMMAND SubLoopTests)
