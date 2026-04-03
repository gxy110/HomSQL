# Source files in this directory
set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES}
    ${CMAKE_CURRENT_LIST_DIR}/sql_server.cpp
)

# Add header files for installation
install(
    FILES
        ${CMAKE_CURRENT_LIST_DIR}/apsi_server.h
        ${CMAKE_CURRENT_LIST_DIR}/sql_server.h
    DESTINATION
    ${HomSQL_INCLUDES_INSTALL_DIR}/HomSQL/server
)

set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES} PARENT_SCOPE)