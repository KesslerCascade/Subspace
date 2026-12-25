if(CX_PLATFORM_IS_WASM)

    set(CMAKE_EXTRA_INCLUDE_FILES semaphore.h)

    # check_type_size doesn't seem to work with the node emulation layer
    set(KERNEL_SEMA_SIZE 16)

    unset(CMAKE_EXTRA_INCLUDE_FILES)

    set(PLATFORM_WASM_SRCS
        platform/wasm/wasm_console.c
        platform/wasm/wasm_debug_crash.c
        platform/wasm/wasm_error.c
        platform/wasm/wasm_futex.c
        platform/wasm/wasm_fs_file.c
        platform/wasm/wasm_fs_fs.c
        platform/wasm/wasm_fswatch.c
        platform/wasm/wasm_net.c
        platform/wasm/wasm_net_select.c
        platform/wasm/wasm_net_socket.c
        platform/wasm/wasm_os.c
        platform/wasm/wasm_random.c
        platform/wasm/wasm_sys_dynlib.c
        platform/wasm/wasm_sys_env.c
        platform/wasm/wasm_sys_hostid.c
        platform/wasm/wasm_sys_process.c
        platform/wasm/wasm_sys_quit.c
        platform/wasm/wasm_sys_sysinfo.c
        platform/wasm/wasm_thread_thread.c
        platform/wasm/wasm_thread_threadobj.c
        platform/wasm/wasm_time.c
        platform/wasm/wasm_time_clock.c
        platform/wasm/wasm_tls_cleanup.c
        platform/wasm/wasm_uievent.c
        platform/wasm/wasm_vfs.c)
    set(PLATFORM_WASM_INCLUDES
        platform/wasm/wasm_hostid.h
        platform/wasm/wasm_net.h
        platform/wasm/wasm_os.h
        platform/wasm/wasm_sys_entry.h
        platform/wasm/wasm_sys_process.h)

    set(PLATFORM_INCLUDES
        ${PLATFORM_INCLUDES}
        platform/wasm.h
        PARENT_SCOPE)
endif()

set(PLATFORM_WASM_AUTOGEN
    platform/wasm/wasm_fs_file.cxh
    platform/wasm/wasm_net_socket.cxh
    platform/wasm/wasm_thread_threadobj.cxh)

set(CX_SRCS
    ${CX_SRCS}
    ${PLATFORM_WASM_SRCS}
    PARENT_SCOPE)
set(CX_INCLUDES
    ${CX_INCLUDES}
    ${PLATFORM_WASM_INCLUDES}
    PARENT_SCOPE)
set(CX_AUTOGEN
    ${CX_AUTOGEN}
    ${PLATFORM_WASM_AUTOGEN}
    PARENT_SCOPE)

set(CX_CMAKE_FILES
    ${CX_CMAKE_FILES}
    ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt
    PARENT_SCOPE)
