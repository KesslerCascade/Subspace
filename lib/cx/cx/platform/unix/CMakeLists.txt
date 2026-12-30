if(CX_PLATFORM_IS_UNIX)
    set(PLATFORM_UNIX_SRCS
        platform/unix/unix_console.c
        platform/unix/unix_debug_crash.c
        platform/unix/unix_error.c
        platform/unix/unix_fs_file.c
        platform/unix/unix_fs_fs.c
        platform/unix/unix_net.c
        platform/unix/unix_net_select.c
        platform/unix/unix_net_socket.c
        platform/unix/unix_os.c
        platform/unix/unix_random.c
        platform/unix/unix_sys_dynlib.c
        platform/unix/unix_sys_env.c
        platform/unix/unix_sys_hostid.c
        platform/unix/unix_sys_process.c
        platform/unix/unix_sys_processobj.c
        platform/unix/unix_sys_quit.c
        platform/unix/unix_sys_sysinfo.c
        platform/unix/unix_thread_thread.c
        platform/unix/unix_thread_threadobj.c
        platform/unix/unix_time.c
        platform/unix/unix_time_clock.c
        platform/unix/unix_tls_cleanup.c
        platform/unix/unix_uievent.c
        platform/unix/unix_vfs.c)
    set(PLATFORM_UNIX_INCLUDES
        platform/unix/unix_hostid.h
        platform/unix/unix_sys_process.h
        platform/unix/unix_sys_sysinfo.h
        platform/unix/unix_net.h
        platform/unix/unix_os.h
        platform/unix/unix_sys_entry.h)

    if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
        set(PLATFORM_UNIX_SRCS
            ${PLATFORM_UNIX_SRCS}
            platform/unix/linux_futex.c
            platform/unix/linux_procfs.c
            platform/unix/linux_sys_process.c
            platform/unix/linux_sys_sysinfo.c
            platform/unix/unix_fswatch_inotify.c
            platform/unix/unix_net_epoll.c)
        set(PLATFORM_UNIX_INCLUDES
            ${PLATFORM_UNIX_INCLUDES}
            platform/unix/linux_procfs.h)
    elseif(${CMAKE_SYSTEM_NAME} MATCHES "FreeBSD")
        set(PLATFORM_UNIX_SRCS
            ${PLATFORM_UNIX_SRCS}
            platform/unix/freebsd_futex.c
            platform/unix/freebsd_sys_process.c
            platform/unix/freebsd_sys_sysinfo.c
            platform/unix/unix_net_kqueue.c
            platform/unix/unix_sys_process_kqueue.c)

        # Chosen by what the build machine has: FreeBSD 15 added inotify.
        include(CheckIncludeFile)
        check_include_file(sys/inotify.h CX_HAVE_INOTIFY)
        if(CX_HAVE_INOTIFY)
            set(PLATFORM_UNIX_SRCS ${PLATFORM_UNIX_SRCS} platform/unix/unix_fswatch_inotify.c)
        else()
            set(PLATFORM_UNIX_SRCS ${PLATFORM_UNIX_SRCS} platform/unix/freebsd_fswatch_kqueue.c)
        endif()
    elseif(${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
        set(PLATFORM_UNIX_SRCS
            ${PLATFORM_UNIX_SRCS}
            platform/unix/darwin_futex.c
            platform/unix/darwin_sys_process.c
            platform/unix/darwin_fswatch_fsevents.c
            platform/unix/darwin_sys_sysinfo.c
            platform/unix/unix_net_kqueue.c
            platform/unix/unix_sys_process_kqueue.c)
    endif()

    set(PLATFORM_INCLUDES
        ${PLATFORM_INCLUDES}
        platform/unix.h
        PARENT_SCOPE)
endif()

set(PLATFORM_UNIX_AUTOGEN
    platform/unix/unix_fs_file.cxh
    platform/unix/unix_net_socket.cxh
    platform/unix/unix_sys_processobj.cxh
    platform/unix/unix_thread_threadobj.cxh)

if(${CMAKE_SYSTEM_NAME} MATCHES "Linux")
    set(PLATFORM_UNIX_AUTOGEN
        ${PLATFORM_UNIX_AUTOGEN}
        platform/unix/unix_net_epoll.cxh)
elseif(${CMAKE_SYSTEM_NAME} MATCHES "FreeBSD" OR ${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    set(PLATFORM_UNIX_AUTOGEN
        ${PLATFORM_UNIX_AUTOGEN}
        platform/unix/unix_net_kqueue.cxh)
endif()

set(CX_SRCS
    ${CX_SRCS}
    ${PLATFORM_UNIX_SRCS}
    PARENT_SCOPE)
set(CX_INCLUDES
    ${CX_INCLUDES}
    ${PLATFORM_UNIX_INCLUDES}
    PARENT_SCOPE)
set(CX_AUTOGEN
    ${CX_AUTOGEN}
    ${PLATFORM_UNIX_AUTOGEN}
    PARENT_SCOPE)

set(CX_CMAKE_FILES
    ${CX_CMAKE_FILES}
    ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt
    PARENT_SCOPE)
