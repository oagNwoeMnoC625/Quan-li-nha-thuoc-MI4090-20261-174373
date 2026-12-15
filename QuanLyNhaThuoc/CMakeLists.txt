cmake_minimum_required(VERSION 3.16)
project(PharmacyManagementSystem VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Thư viện cốt lõi (Service + Domain + Repository)
add_library(pharmacy_core
    src/service/InventoryService.cpp
    src/service/SalesService.cpp
)
target_include_directories(pharmacy_core PUBLIC ${CMAKE_SOURCE_DIR}/include)

# Tệp thực thi chính
add_executable(pharmacy_app
    src/main.cpp
    src/ui/ConsoleUI.cpp
)
target_link_libraries(pharmacy_app PRIVATE pharmacy_core)

# Tệp thực thi kiểm thử (10 Test Cases)
enable_testing()
add_executable(pharmacy_tests tests/PharmacyTests.cpp)
target_link_libraries(pharmacy_tests PRIVATE pharmacy_core)
add_test(NAME PharmacyUnitTests COMMAND pharmacy_tests)