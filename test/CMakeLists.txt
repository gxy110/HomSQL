set(CMAKE_SOURCE_DIR_THIRDPARTY ${CMAKE_SOURCE_DIR}/thirdparty/HE3DB)
set(TEST_INCLUDE_DIR
${CMAKE_SOURCE_DIR}/src
${CMAKE_SOURCE_DIR_THIRDPARTY}/src
${CMAKE_SOURCE_DIR_THIRDPARTY}/thirdparty/TFHEpp/include
${CMAKE_SOURCE_DIR_THIRDPARTY}/thirdparty/TFHEpp/thirdparties/spqlios/
${CMAKE_SOURCE_DIR_THIRDPARTY}/thirdparty/TFHEpp/thirdparties/cereal/include/
)

find_library(HOMSQL_LIB_PATH NAMES libHomSQL.a HINTS ${CMAKE_BINARY_DIR}/lib)

add_executable(inner_join_test_client inner_join_test_client.cpp)
target_include_directories(inner_join_test_client PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(inner_join_test_client PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(inner_join_test_server inner_join_test_server.cpp)
target_include_directories(inner_join_test_server PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(inner_join_test_server PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(cli_test_client cli_test_client.cpp)
target_include_directories(cli_test_client PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(cli_test_client PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(cli_test_server cli_test_server.cpp)
target_include_directories(cli_test_server PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(cli_test_server PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(ckks_test ckks_test.cpp)
target_include_directories(ckks_test PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(ckks_test PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(ckks_test_client ckks_test_client.cpp)
target_include_directories(ckks_test_client PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(ckks_test_client PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(ckks_test_server ckks_test_server.cpp)
target_include_directories(ckks_test_server PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(ckks_test_server PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})

add_executable(select_test select_test.cpp)
target_include_directories(select_test PRIVATE ${TEST_INCLUDE_DIR})
target_link_libraries(select_test PRIVATE HEDB tfhe++ ${HOMSQL_LIB_PATH})