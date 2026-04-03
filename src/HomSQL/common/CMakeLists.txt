# Add header files for installation
install(
    FILES
        ${CMAKE_CURRENT_LIST_DIR}/params.h
        ${CMAKE_CURRENT_LIST_DIR}/config.h
    DESTINATION
    ${HomSQL_INCLUDES_INSTALL_DIR}/HomSQL/common
)
message("include dir : ${HomSQL_INCLUDES_INSTALL_DIR}")
message("current dir : ${CMAKE_CURRENT_LIST_DIR}")
set(HomSQL_SOURCE_FILES ${HomSQL_SOURCE_FILES} PARENT_SCOPE)