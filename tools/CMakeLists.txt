add_executable(mkdat
    mkdat.c)

target_link_libraries(mkdat cx libpkg)

add_executable(mkoverlay
    mkoverlay.c)

target_link_libraries(mkoverlay cx libmod)

organize_targets(CLEAR_FOLDER PREPEND tools)