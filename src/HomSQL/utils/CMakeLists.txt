# Source files in this directory
set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES}
    ${CMAKE_CURRENT_LIST_DIR}/crypto_utils.cpp
    ${CMAKE_CURRENT_LIST_DIR}/file_utils.cpp
    ${CMAKE_CURRENT_LIST_DIR}/networking.cpp
)

# Add header files for installation
install(
    FILES
        ${CMAKE_CURRENT_LIST_DIR}/crypto_utils.h
        ${CMAKE_CURRENT_LIST_DIR}/file_utils.h
        ${CMAKE_CURRENT_LIST_DIR}/data_structure.h
        ${CMAKE_CURRENT_LIST_DIR}/networking.h
    DESTINATION
    ${HomSQL_INCLUDES_INSTALL_DIR}/HomSQL/utils
)

set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES} PARENT_SCOPE)