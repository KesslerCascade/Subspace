cmake_minimum_required (VERSION 3.24)

include (../lib/cx/cmake/organize_targets.cmake)

set(TOP_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TOP_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR})
set(SHARED_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../shared)

project (subspacegame)

enable_language(C)
enable_language(CXX)

include (../shared/cmake/checkarch.cmake)

if (WIN32)
    # Use static runtime to avoid conflicts with FTL's DLL imports
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include_directories(${SHARED_SOURCE_DIR})

add_subdirectory(../lib lib)

# FTL's memory comes from cx's mimalloc too (win32/msvcrt_overrides.c). With the checks for corruption that cx
# turns on it is no faster than the heap it replaces.
get_target_property(mimalloc_defines mimalloc-obj COMPILE_DEFINITIONS)
list(FILTER mimalloc_defines EXCLUDE REGEX "MI_SECURE=")
set_property(TARGET mimalloc-obj PROPERTY COMPILE_DEFINITIONS ${mimalloc_defines} MI_SECURE=0)

include (../lib/cx/cmake/werror.cmake)

if(WIN32)
    set(GAME_OSDEP
        hook/disasmtrace.c
        win32/codegen/asm.c
        win32/codegen/codegen.c
        win32/codegen/hookgen.c
        win32/codegen/wrapgen.c
        win32/ftl/graphics/ftl_csurface.c
        win32/ftl/graphics/ftl_freetype.c
        win32/ftl/ftl_achievementtracker.c
        win32/ftl/ftl_animationtracker.c
        win32/ftl/ftl_blueprintmanager.c
        win32/ftl/ftl_bossship.c
        win32/ftl/ftl_capp.c
        win32/ftl/ftl_cevent.c
        win32/ftl/ftl_cfps.c
        win32/ftl/ftl_creditscreen.c
        win32/ftl/ftl_crewmember.c
        win32/ftl/ftl_combatcontrol.c
        win32/ftl/ftl_commandgui.c
        win32/ftl/ftl_completeship.c
        win32/ftl/ftl_drone.c
        win32/ftl/ftl_dronesystem.c
        win32/ftl/ftl_equipment.c
        win32/ftl/ftl_eventgenerator.c
        win32/ftl/ftl_eventsystem.c
        win32/ftl/ftl_filehelper.c
        win32/ftl/ftl_ftlbutton.c
        win32/ftl/ftl_gameover.c
        win32/ftl/ftl_globals.c
        win32/ftl/ftl_hackingsystem.c
        win32/ftl/ftl_location.c
        win32/ftl/ftl_mainmenu.c
        win32/ftl/ftl_misc.c
        win32/ftl/ftl_mousecontrol.c
        win32/ftl/ftl_osdep.c
        win32/ftl/ftl_powermanager.c
        win32/ftl/ftl_projectile.c
        win32/ftl/ftl_projectilefactory.c
        win32/ftl/ftl_resourcecontrol.c
        win32/ftl/ftl_scorekeeper.c
        win32/ftl/ftl_settings.c
        win32/ftl/ftl_ship.c
        win32/ftl/ftl_shipbuilder.c
        win32/ftl/ftl_shipgraph.c
        win32/ftl/ftl_shipmanager.c
        win32/ftl/ftl_shipobject.c
        win32/ftl/ftl_shipstatus.c
        win32/ftl/ftl_shipsystem.c
        win32/ftl/ftl_sil.c
        win32/ftl/ftl_soundcontrol.c
        win32/ftl/ftl_spacemanager.c
        win32/ftl/ftl_starmap.c
        win32/ftl/ftl_startup.c
        win32/ftl/ftl_stdlib.c
        win32/ftl/ftl_storebox.c
        win32/ftl/ftl_textlibrary.c
        win32/ftl/ftl_tutorialmanager.c
        win32/ftl/ftl_upgrades.c
        win32/ftl/ftl_waypoints.c
        win32/ftl/ftl_weaponsystem.c
        win32/ftl/ftl_worldmanager.c
        win32/hook/analysis.c
        win32/hook/export.c
        win32/hook/hook.c
        win32/hook/symbol.c
        win32/loader/loader.c
        win32/loader/rtld.c
        win32/loader/rtldoverrides.c
        win32/patch/patch_osdep.c
        win32/patch/patch_sil.c
        win32/bass_overrides.c
        win32/d3d.c
        win32/int64.c
        win32/kernel32_overrides.c
        win32/msvcrt_overrides.c
        win32/nodevices.c
        win32/subspacegame.rc
        win32/osdep.c
        win32/thread.c
        win32/winerror.c
        win32/winmain.c)
    set(CMAKE_WIN32_EXECUTABLE true)
else()
    set(GAME_OSDEP
        linux/codegen/codegen.c
        linux/codegen/hookgen.c
        linux/ftl/graphics/ftl_csurface.c
        linux/ftl/graphics/ftl_freetype.c
        linux/ftl/ftl_achievementtracker.c
        linux/ftl/ftl_animationtracker.c
        linux/ftl/ftl_blueprintmanager.c
        linux/ftl/ftl_bossship.c
        linux/ftl/ftl_capp.c
        linux/ftl/ftl_cfps.c
        linux/ftl/ftl_combatcontrol.c
        linux/ftl/ftl_commandgui.c
        linux/ftl/ftl_completeship.c
        linux/ftl/ftl_creditscreen.c
        linux/ftl/ftl_crewmember.c
        linux/ftl/ftl_drone.c
        linux/ftl/ftl_dronesystem.c
        linux/ftl/ftl_equipment.c
        linux/ftl/ftl_eventgenerator.c
        linux/ftl/ftl_filehelper.c
        linux/ftl/ftl_ftlbutton.c
        linux/ftl/ftl_gameover.c
        linux/ftl/ftl_globals.c
        linux/ftl/ftl_hackingsystem.c
        linux/ftl/ftl_location.c
        linux/ftl/ftl_mainmenu.c
        linux/ftl/ftl_misc.c
        linux/ftl/ftl_mousecontrol.c
        linux/ftl/ftl_powermanager.c
        linux/ftl/ftl_projectile.c
        linux/ftl/ftl_projectilefactory.c
        linux/ftl/ftl_resourcecontrol.c
        linux/ftl/ftl_scorekeeper.c
        linux/ftl/ftl_settings.c
        linux/ftl/ftl_ship.c
        linux/ftl/ftl_shipbuilder.c
        linux/ftl/ftl_shipgraph.c
        linux/ftl/ftl_shipmanager.c
        linux/ftl/ftl_shipobject.c
        linux/ftl/ftl_shipstatus.c
        linux/ftl/ftl_shipsystem.c
        linux/ftl/ftl_sil.c
        linux/ftl/ftl_soundcontrol.c
        linux/ftl/ftl_spacemanager.c
        linux/ftl/ftl_starmap.c
        linux/ftl/ftl_stdlib.c
        linux/ftl/ftl_storebox.c
        linux/ftl/ftl_textlibrary.c
        linux/ftl/ftl_tutorialmanager.c
        linux/ftl/ftl_upgrades.c
        linux/ftl/ftl_weaponsystem.c
        linux/ftl/ftl_worldmanager.c
        linux/hook/analysis.c
        linux/hook/dwarf.c
        linux/hook/export.c
        linux/hook/hook.c
        linux/hook/symbol.c
        linux/loader/loader.c
        linux/patch/patch_osdep.c
        linux/patch/patch_sil.c
        linux/osdep.c
        linux/start.c
        linux/windowicon.c)
endif()

add_cxautogen(hook/moduleinfo.cxh)

set(SYMBOL_SOURCES ${GAME_OSDEP})
list(FILTER SYMBOL_SOURCES INCLUDE REGEX "/ftl/.*\\.c$")
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/symbollist.c
    COMMAND ${CMAKE_COMMAND} -P cmake/symbollist.cmake ${CMAKE_CURRENT_BINARY_DIR}/symbollist.c ${SYMBOL_SOURCES}
    DEPENDS cmake/symbollist.cmake ${SYMBOL_SOURCES}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Generating the symbol list"
    VERBATIM)

set(GAME_SOURCES
    combat/batch.c
    combat/crewstate.c
    combat/damage.c
    combat/fight.c
    combat/shots.c
    combat/state.c
    control/controlclient.c
    control/controlconnect.c
    control/messagequeue.c
    control/runlog.c
    control/savefiles.c
    control/cmds.c
    control/cmds/cmdbindkey.c
    control/cmds/cmdcleartostart.c
    control/cmds/cmdenablefeature.c
    control/cmds/cmdfeaturesettings.c
    control/cmds/cmdlanguage.c
    control/cmds/cmdloadpractice.c
    control/cmds/cmdruntrackerupd.c
    control/cmds/cmdsaveandquit.c
    feature/base.c
    feature/combatlog.c
    feature/feature.c
    feature/frameadv.c
    feature/infoblock.c
    feature/numerichull.c
    feature/practicemode.c
    feature/quantumslipstream.c
    feature/runtracker.c
    feature/savemanager.c
    feature/screenshot.c
    feature/seededruns.c
    feature/streaks.c
    feature/timewarp.c
    feature/tweaks.c
    feature/weapontraining.c
    ftl/graphics/colors.c
    ftl/ftl.c
    ftl/soundcontrol.c
    ftl/struct.c
    hook/module.c
    hook/moduleinfo.c
    hook/moduleinfo.cxh
    hook/string.c
    hook/symbol.c
    hook/symbolreport.c
    hook/vtable.c
    hook/achievementtracker/achievementtracker_onloop.c
    hook/achievementtracker/achievementtracker_setachievement.c
    hook/blueprintmanager/blueprintmanager_getshipblueprint.c
    hook/blueprintmanager/blueprintmanager_getunusedcrewname.c
    hook/capp/capp_onexecute.c
    hook/capp/capp_onkeydown.c
    hook/capp/capp_onloop.c
    hook/capp/capp_onrender.c
    hook/cfps/cfps_onloop.c
    hook/cfps/cfps_targetframetime.c
    hook/csurface/csurface_finishframe.c
    hook/csurface/csurface_gl_blitframebuffer.c
    hook/combatcontrol/combatcontrol_rendertarget.c
    hook/commandgui/commandgui_createnewstore.c
    hook/commandgui/commandgui_getcommand.c
    hook/commandgui/commandgui_isgameover.c
    hook/commandgui/commandgui_keydown.c
    hook/commandgui/commandgui_onloop.c
    hook/commandgui/commandgui_renderpause.c
    hook/commandgui/commandgui_renderstatic.c
    hook/crewmember/crewequipbox_removeitem.c
    hook/dronesystem/dronesystem_powerdrone.c
    hook/equipment/equipment_mouseup.c
    hook/eventgenerator/eventgenerator_clear.c
    hook/eventgenerator/eventgenerator_getbaseevent.c
    hook/filehelper/filehelper_deleteallsavefiles.c
    hook/filehelper/filehelper_deletefile.c
    hook/filehelper/filehelper_getsavefile.c
    hook/filehelper/filehelper_getuserfolder.c
    hook/ftlbutton/ftlbutton_onrender.c
    hook/gameover/gameover_onloop.c
    hook/gameover/gameover_setvictory.c
    hook/hackingsystem/hackingsystem_getspenddrone.c
    hook/mainmenu/mainmenu_open.c
    hook/misc/misc_random32.c
    hook/misc/resource_register_package.c
    hook/mousecontrol/mousecontrol_onrender.c
    hook/projectile/projectile_collisioncheck.c
    hook/projectile/projectile_initialize.c
    hook/projectile/spacedrone_getnextprojectile.c
    hook/projectilefactory/projectilefactory_update.c
    hook/resourcecontrol/resourcecontrol_renderloadingbar.c
    hook/scorekeeper/scorekeeper_various.c
    hook/ship/ship_damagehull.c
    hook/ship/ship_projectilestrike.c
    hook/shipbuilder/shipbuilder_onrender.c
    hook/shipmanager/shipmanager_addweapon.c
    hook/shipmanager/shipmanager_checkcrystalaugment.c
    hook/shipmanager/shipmanager_damagearea.c
    hook/shipmanager/shipmanager_damagebeam.c
    hook/shipmanager/shipmanager_damagehull.c
    hook/shipmanager/shipmanager_damagecrew.c
    hook/shipmanager/shipmanager_damagesystem.c
    hook/shipmanager/shipmanager_getdodgefactor.c
    hook/shipmanager/shipmanager_jumpleave.c
    hook/shipmanager/shipmanager_modifydronecount.c
    hook/shipmanager/shipmanager_modifyscrapcount.c
    hook/shipmanager/shipmanager_sundamage.c
    hook/shipstatus/shipstatus_renderhealth.c
    hook/shipstatus/shipstatus_onrender.c
    hook/shipsystem/shipsystem_getexploded.c
    hook/soundcontrol/soundcontrol_startplaylist.c
    hook/starmap/starmap_addquest.c
    hook/starmap/starmap_advanceworldlevel.c
    hook/starmap/starmap_generatemap.c
    hook/starmap/starmap_generatesectormap.c
    hook/starmap/starmap_turnintofleetlocation.c
    hook/starmap/starmap_updatedangerzone.c
    hook/storebox/storebox_purchase.c
    hook/storebox/store_createstoreboxes.c
    hook/storebox/store_oninit.c
    hook/textlibrary/textlibrary_gettext.c
    hook/weaponsystem/weaponsystem_onloop.c
    hook/upgrades/upgrades_confirm.c
    hook/worldmanager/worldmanager_checkfornewlocation.c
    hook/worldmanager/worldmanager_createlocation.c
    hook/worldmanager/worldmanager_createnewgame.c
    hook/worldmanager/worldmanager_createship.c
    hook/worldmanager/worldmanager_loadgame.c
    hook/worldmanager/worldmanager_modifyresources.c
    hook/worldmanager/worldmanager_onloop.c
    hook/worldmanager/worldmanager_prepareautosave.c
    hook/worldmanager/worldmanager_savegame.c
    hook/worldmanager/worldmanager_updatelocation.c
    input/keybinds.c
    input/keyboard.c
    inventory/crew.c
    inventory/inventory.c
    inventory/invscan.c
    inventory/invuse.c
    inventory/resources.c
    inventory/systems.c
    inventory/upgrades.c
    log/gamelog.c
    test/testdriver.c
    util/lcg.c
    util/savedata.c
    patch/patch.c
    lang.c
    subspacegame.c
    version.c
    ${SHARED_SOURCE_DIR}/control.c
    ${SHARED_SOURCE_DIR}/controlfields.c
    ${SHARED_SOURCE_DIR}/logentspec.c
    ${SHARED_SOURCE_DIR}/net.c
    ${CMAKE_CURRENT_BINARY_DIR}/symbollist.c
    ${GAME_OSDEP})
if (WIN32)
    add_executable(subspacegame ${GAME_SOURCES})
else()
    # preloaded into FTL's own process
    add_library(subspacegame MODULE ${GAME_SOURCES})
endif()
target_include_directories(subspacegame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_compile_definitions(subspacegame PRIVATE SUBSPACE_GAME $<$<CONFIG:Release>:SUBSPACE_RELEASE>
                           $<$<CONFIG:Debug>:SUBSPACE_TEST>)
target_link_libraries(subspacegame cx)
if (WIN32)
    target_include_directories(subspacegame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/win32)
    target_link_libraries(subspacegame disasm kernel32 ws2_32)
    set_target_properties(subspacegame PROPERTIES LINK_FLAGS "/INCREMENTAL:NO")
    target_compile_definitions(subspacegame PRIVATE SUBSYSTEM_WINDOWS _UNICODE UNICODE)
    target_compile_options(subspacegame PRIVATE "$<$<CONFIG:Release>:/Zi>")
    target_link_options(subspacegame PRIVATE "$<$<CONFIG:Release>:/DEBUG>")
    # as FTL's own executable has, for 4 GB of address space instead of 2
    target_link_options(subspacegame PRIVATE /LARGEADDRESSAWARE)
else()
    target_include_directories(subspacegame PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/linux)
    target_compile_definitions(subspacegame PRIVATE _GNU_SOURCE)
    # FTL and its libraries must not see any name of ours except the one function that is meant to
    # stand in for the C library's
    target_link_options(subspacegame PRIVATE
        "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/linux/exports.map" LINKER:--no-undefined)
    set_target_properties(subspacegame PROPERTIES
        LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/linux/exports.map)
endif()
