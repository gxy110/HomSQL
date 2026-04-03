# Source files in this directory
set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES}
    ${CMAKE_CURRENT_LIST_DIR}/sql_client.cpp
)

# Add header files for installation
install(
    FILES
        ${CMAKE_CURRENT_LIST_DIR}/apsi_client.h
        ${CMAKE_CURRENT_LIST_DIR}/sql_client.h
    DESTINATION
    ${HomSQL_INCLUDES_INSTALL_DIR}/HomSQL/client
)
message("include dir : ${HomSQL_INCLUDES_INSTALL_DIR}")
message("current dir : ${CMAKE_CURRENT_LIST_DIR}")
set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES} PARENT_SCOPE)