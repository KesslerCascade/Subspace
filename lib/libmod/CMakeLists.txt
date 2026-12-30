set(EXTRA_CXAUTOGEN_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../libpkg)

set(LIBMOD_AUTOGEN
    mod/overlay.cxh
    mod/zipfile.cxh
)

add_cxautogen(${LIBMOD_AUTOGEN})

add_library(libmod STATIC
    mod/modtext.c
    mod/overlay.c
    mod/xmlpatch.c
    mod/xmltree.c
    mod/zipfile.c
    ${LIBMOD_AUTOGEN}
)
target_link_libraries(libmod PUBLIC cx libpkg)
target_include_directories(libmod PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
