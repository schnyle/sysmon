add_library(terminal terminal.cpp)
target_include_directories(terminal PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(terminal PRIVATE warning_properties)

