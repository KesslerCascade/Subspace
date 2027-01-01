cmake_minimum_required (VERSION 3.24)

include (../lib/cx/cmake/organize_targets.cmake)

set(TOP_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TOP_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR})
set(SHARED_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../shared)

project (subspace)

enable_language(C)
enable_language(CXX)

include (../shared/cmake/checkarch.cmake)

include_directories(${SHARED_SOURCE_DIR})

add_subdirectory(../lib lib)
add_subdirectory(../tools tools)

include (../lib/cx/cmake/werror.cmake)

if(WIN32)
    set(CMAKE_WIN32_EXECUTABLE true)
endif()

set(EXTRA_CXAUTOGEN_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR})

set(SUBSPACE_AUTOGEN
    backup/backup.cxh
    backup/backuplist.cxh
    backup/import.cxh
    backup/sync.cxh
    control/controlclient.cxh
    control/controltask.cxh
    control/controlserver.cxh
    db/database.cxh
    db/dbstmt.cxh
    feature/feature.cxh
    feature/featureregistry.cxh
    feature/combatlog/combatlog.cxh
    feature/frameadv/frameadv.cxh
    feature/infoblock/infoblock.cxh
    feature/infoblock/infoblockpage.cxh
    feature/numerichull/numerichull.cxh
    feature/practicemode/practicemode.cxh
    feature/quantumslipstream/modbuild.cxh
    feature/quantumslipstream/quantumslipstream.cxh
    feature/quantumslipstream/quantumslipstreampage.cxh
    feature/runtracker/runtracker.cxh
    feature/runtracker/runtrackerpage.cxh
    feature/savemanager/savemanager.cxh
    feature/savemanager/savemanagerpage.cxh
    feature/screenshot/screenshot.cxh
    feature/screenshot/screenshotpage.cxh
    feature/seededruns/seededruns.cxh
    feature/publish/publish.cxh
    feature/streaks/streaks.cxh
    feature/streaks/streakspage.cxh
    feature/timewarp/timewarp.cxh
    feature/timewarp/timewarppage.cxh
    feature/tweaks/tweaks.cxh
    feature/tweaks/tweakspage.cxh
    feature/weapontraining/weapontraining.cxh
    gamedata/blueprint.cxh
    gamedata/gamedata.cxh
    gamedata/loadblueprints.cxh
    gamedata/loadtext.cxh
    gamemgr/gameinst.cxh
    gamemgr/gamemgr.cxh
    kbmgr/kbmgr.cxh
    kbmgr/keybind.cxh
    lang/langdb.cxh
    run/hulltracker.cxh
    run/livelog.cxh
    run/logent.cxh
    run/logrelay.cxh
    run/runinfo.cxh
    run/scraptracker.cxh
    run/sectorinfo.cxh
    run/summarytracker.cxh
    ui/subspaceui.cxh
    update/updater.cxh
    ui/image/image.cxh
    ui/image/imageload.cxh
    ui/image/imageresample.cxh
    ui/page/settingspage.cxh
    ui/page/backup/backuppage.cxh
    ui/page/features/featurespage.cxh
    ui/page/keybinds/keybindspage.cxh
    ui/page/setup/setuppage.cxh
    ui/page/summaryimage/summaryimagepage.cxh
    ui/panel/panel.cxh
    ui/panel/gameinfo/gameinfopanel.cxh
    ui/panel/gameinfo/statlayoutinfo.cxh
    ui/panel/hullgraph/hullgraphpanel.cxh
    ui/panel/notes/notespanel.cxh
    ui/panel/runsummary/runsummarypanel.cxh
    ui/panel/runsummary/summaryrow.cxh
    ui/panel/scrapgraph/scrapgraphpanel.cxh
    ui/panel/sectordetail/sectordetailpanel.cxh
    ui/panel/streak/streakpanel.cxh
    ui/panel/welcome/gamecard.cxh
    ui/panel/welcome/welcomepanel.cxh
    ui/summaryimage/summaryimage.cxh
    ui/util/uiupdatedispatch.cxh
    ui/widget/barchart.cxh
    ui/widget/card.cxh
    ui/widget/categorybox.cxh
    ui/widget/dock.cxh
    ui/widget/flowtext.cxh
    ui/widget/imagebutton.cxh
    ui/win/folderbar.cxh
    ui/win/mainwin.cxh
    ui/win/restorebar.cxh
    ui/win/restorewin.cxh
    ui/win/runhistory.cxh
    ui/win/settingswin.cxh
    ui/win/syncbar.cxh
    ui/win/updatebar.cxh
    )

add_cxautogen(${SUBSPACE_AUTOGEN})

if(WIN32)
    set(PLATFORM_SOURCES
        win32/certtrust.c
        win32/dropmark.c
        win32/gamefinder.c
        win32/gamestart.c
        win32/keychar.c
        win32/menuentry.c
        win32/process.c
        win32/subspace.manifest
        win32/subspace.rc
        win32/syncfolder.c
        win32/uimenu.c
        win32/updaterun.c
        win32/win32.c)
else()
    set(PLATFORM_SOURCES
        linux/appimage.c
        linux/dropmark.c
        linux/gamefinder.c
        linux/gamestart.c
        linux/keychar.c
        linux/linux.c
        linux/menuentry.c
        linux/process.c
        linux/syncfolder.c
        linux/uimenu.c
        linux/updaterun.c
        ${CMAKE_CURRENT_BINARY_DIR}/resources.c)

    find_package(PkgConfig REQUIRED)
    pkg_get_variable(GLIB_COMPILE_RESOURCES gio-2.0 glib_compile_resources)
    add_custom_command(
        OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/resources.c
        COMMAND ${GLIB_COMPILE_RESOURCES} --generate-source --sourcedir=${TOP_SOURCE_DIR}/site
            --sourcedir=${TOP_SOURCE_DIR}/installer/linux
            --target=${CMAKE_CURRENT_BINARY_DIR}/resources.c
            ${CMAKE_CURRENT_SOURCE_DIR}/linux/subspace.gresource.xml
        DEPENDS linux/subspace.gresource.xml ${TOP_SOURCE_DIR}/site/icon.svg
            ${TOP_SOURCE_DIR}/installer/linux/subspace.desktop
        VERBATIM)
endif()

add_executable(subspace
    backup/backup.c
    backup/backuplist.c
    backup/files.c
    backup/import.c
    backup/pack.c
    backup/pictures.c
    backup/record.c
    backup/restore.c
    backup/retention.c
    backup/runfiles.c
    backup/savefolder.c
    backup/savegame.c
    backup/note.c
    backup/parts.c
    backup/sync.c
    backup/syncrule.c
    backup/syncruns.c
    backup/kcsync.c
    backup/syncstate.c
    control/cmds.c
    control/controlclient.c
    control/controlserver.c
    control/controltask.c
    control/cmds/cmdautosave.c
    control/cmds/cmdbeacon.c
    control/cmds/cmdcombatlog.c
    control/cmds/cmdfeaturestate.c
    control/cmds/cmdgameready.c
    control/cmds/cmdgamestart.c
    control/cmds/cmdgamestate.c
    control/cmds/cmdlaunchfail.c
    control/cmds/cmdloadgame.c
    control/cmds/cmdloading.c
    control/cmds/cmdlogbatch.c
    control/cmds/cmdlogmsg.c
    control/cmds/cmdnewgame.c
    control/cmds/cmdrunlog.c
    control/cmds/cmdsavefiles.c
    control/cmds/cmdscreenshot.c
    control/cmds/cmdsector.c
    control/cmds/cmdstats.c
    control/cmds/cmdvalidate.c
    db/database.c
    db/dbstmt.c
    db/schema.c
    db/kcschema.c
    feature/feature.c
    feature/features.c
    feature/featureregistry.c
    feature/combatlog/combatlog.c
    feature/frameadv/frameadv.c
    feature/infoblock/infoblock.c
    feature/infoblock/infoblockpage.c
    feature/numerichull/numerichull.c
    feature/practicemode/practicemode.c
    feature/quantumslipstream/modbuild.c
    feature/quantumslipstream/quantumslipstream.c
    feature/quantumslipstream/quantumslipstreampage.c
    feature/runtracker/runtracker.c
    feature/runtracker/runtrackerpage.c
    feature/savemanager/savemanager.c
    feature/savemanager/savemanagerpage.c
    feature/screenshot/screenshot.c
    feature/screenshot/screenshotexif.c
    feature/screenshot/screenshotjpeg.c
    feature/screenshot/screenshotpage.c
    feature/screenshot/screenshotpng.c
    feature/screenshot/screenshotxmp.c
    feature/seededruns/seededruns.c
    feature/publish/git.c
    feature/publish/pngsave.c
    feature/publish/publish.c
    feature/publish/sitedata.c
    feature/streaks/streaks.c
    feature/streaks/streakspage.c
    feature/timewarp/timewarp.c
    feature/timewarp/timewarppage.c
    feature/tweaks/tweaks.c
    feature/tweaks/tweakspage.c
    feature/weapontraining/weapontraining.c
    gamedata/blueprint.c
    gamedata/gamedata.c
    gamedata/loadblueprints.c
    gamedata/loadtext.c
    gamedata/loadxml.c
    gamemgr/finder.c
    gamemgr/gameinst.c
    gamemgr/gamemgr.c
    kbmgr/kbmgr.c
    kbmgr/keybind.c
    kbmgr/keymap.c
    lang/lang.c
    lang/langdb.c
    run/categories.c
    run/combatdb.c
    run/hulltracker.c
    run/livelog.c
    run/logent.c
    run/logexport.c
    run/logformat.c
    run/logspec.c
    run/logrelay.c
    run/rundb.c
    run/runedit.c
    run/streak.c
    run/streakrule.c
    run/runinfo.c
    run/runinforundir.c
    run/scraptracker.c
    run/sectorinfo.c
    run/summarytracker.c
    ui/subspaceui.c
    ui/image/gameimage.c
    ui/image/image.c
    ui/image/imageload.c
    ui/image/imageresample.c
    ui/image/resample.c
    ui/image/drivers/imagepng.c
    ui/image/drivers/imagesvg.c
    ui/page/pageform.c
    ui/page/settingspage.c
    ui/page/backup/backuppage.c
    ui/page/features/featurespage.c
    ui/page/keybinds/keybindspage.c
    ui/page/setup/setuppage.c
    ui/page/summaryimage/summaryimagepage.c
    ui/panel/panel.c
    ui/panel/gameinfo/gameinfopanel.c
    ui/panel/gameinfo/statlayoutinfo.c
    ui/panel/hullgraph/hullgraphpanel.c
    ui/panel/hullgraph/hullseries.c
    ui/panel/notes/notespanel.c
    ui/panel/runsummary/runsummarypanel.c
    ui/panel/runsummary/summaryrow.c
    ui/panel/runsummary/upgradestrip.c
    ui/panel/scrapgraph/scrapgraphpanel.c
    ui/panel/scrapgraph/scrapseries.c
    ui/panel/sectordetail/sectordetailpanel.c
    ui/panel/streak/streakpanel.c
    ui/panel/welcome/gamecard.c
    ui/panel/welcome/welcomepanel.c
    ui/summaryimage/summaryimage.c
    ui/util/msgbox.c
    ui/util/runtext.c
    ui/util/uiupdatedispatch.c
    ui/widget/barchart.c
    ui/widget/bars.c
    ui/widget/card.c
    ui/widget/categorybox.c
    ui/widget/dock.c
    ui/widget/flowtext.c
    ui/widget/imagebutton.c
    ui/widget/uitext.c
    ui/win/about.c
    ui/win/categorydialog.c
    ui/win/editrun.c
    ui/win/folderbar.c
    ui/win/importdialog.c
    ui/win/mainwin.c
    ui/win/mainwinlayout.c
    ui/win/mainwinmenu.c
    ui/win/quitconfirm.c
    ui/win/restorebar.c
    ui/win/restorewin.c
    ui/win/runhistory.c
    ui/win/exportdialog.c
    ui/win/seeddialog.c
    ui/win/settingswin.c
    ui/win/syncbar.c
    ui/win/syncwin.c
    ui/win/updatebar.c
    update/updatefetch.c
    update/updateinfo.c
    update/updater.c
    util/pathfilter.c
    util/pathsubst.c
    util/syncfolder.c
    util/uniqueid.c
    ${PLATFORM_SOURCES}
    filesys.c
    log.c
    misc.c
    subspace.c
    version.c
    ../lib/cx/cx/cx.natvis
    ${SHARED_SOURCE_DIR}/control.c
    ${SHARED_SOURCE_DIR}/controlfields.c
    ${SHARED_SOURCE_DIR}/logentspec.c
    ${SHARED_SOURCE_DIR}/net.c
    ${SUBSPACE_AUTOGEN})
target_compile_definitions(subspace PRIVATE $<$<CONFIG:Release>:SUBSPACE_RELEASE>)
target_link_libraries(subspace cx cxui cxhttp cxtls sqlite nanosvg nanosvgrast png_static zlib libjpeg libexif libpkg libmod)
target_include_directories(subspace PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})

if(WIN32)
    target_include_directories(subspace PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/win32)
    target_compile_definitions(subspace PRIVATE SUBSYSTEM_WINDOWS _UNICODE UNICODE)
    target_compile_options(subspace PRIVATE "$<$<CONFIG:Release>:/Zi>")
    target_link_options(subspace PRIVATE "$<$<CONFIG:Release>:/DEBUG>")
    target_link_options(subspace PRIVATE /LARGEADDRESSAWARE)   # for x86, x64 always is
else()
    pkg_check_modules(GTK4 REQUIRED IMPORTED_TARGET gtk4>=4.14)
    target_link_libraries(subspace PkgConfig::GTK4 m)
    # or GTK would use our zlib, libpng, and libjpeg instead of its own
    target_link_options(subspace PRIVATE LINKER:--exclude-libs,ALL)
endif()
