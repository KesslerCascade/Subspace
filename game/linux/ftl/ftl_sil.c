#include "ftl/sil.h"

INITWRAP(mem_alloc);
Symbol SYM(mem_alloc) = {
    SYMNAME("mem_alloc"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "mem_alloc" }, { 0 } }
};
FuncInfo FUNCINFO(mem_alloc) = { .rettype = RET_PTR, .args = { ARG_PTR, ARG_INT, ARG_INT } };

Symbol SYM(window_icon) = {
    SYMNAME("window_icon"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "window_icon" }, { 0 } }
};

Symbol SYM(window_icon_len) = {
    SYMNAME("window_icon_len"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "window_icon_len" }, { 0 } }
};

INITWRAP(texture_lock_readonly);
Symbol SYM(texture_lock_readonly) = {
    SYMNAME("texture_lock_readonly"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "texture_lock_readonly" }, { 0 } }
};
FuncInfo FUNCINFO(texture_lock_readonly) = { .rettype = RET_PTR, .args = { ARG_INT } };

INITWRAP(sys_texture_lock);
Symbol SYM(sys_texture_lock) = {
    SYMNAME("sys_texture_lock"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "sys_texture_lock" }, { 0 } }
};
FuncInfo FUNCINFO(sys_texture_lock) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_INT, ARG_INT, ARG_INT, ARG_INT, ARG_INT }
};

Symbol SYM(SysTexture_empty_offset) = {
    SYMNAME("SysTexture->empty"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SysTexture", .name = "empty" }, { 0 } }
};

INITWRAP(texture_width);
Symbol SYM(texture_width) = {
    SYMNAME("texture_width"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "texture_width" }, { 0 } }
};
FuncInfo FUNCINFO(texture_width) = { .rettype = RET_INT, .args = { ARG_INT } };

INITWRAP(texture_height);
Symbol SYM(texture_height) = {
    SYMNAME("texture_height"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "texture_height" }, { 0 } }
};
FuncInfo FUNCINFO(texture_height) = { .rettype = RET_INT, .args = { ARG_INT } };

INITWRAP(texture_unlock);
Symbol SYM(texture_unlock) = {
    SYMNAME("texture_unlock"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "texture_unlock" }, { 0 } }
};
FuncInfo FUNCINFO(texture_unlock) = { .rettype = RET_VOID, .args = { ARG_INT } };

INITWRAP(framebuffer_get_texture);
Symbol SYM(framebuffer_get_texture) = {
    SYMNAME("framebuffer_get_texture"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "framebuffer_get_texture" }, { 0 } }
};
FuncInfo FUNCINFO(framebuffer_get_texture) = { .rettype = RET_INT, .args = { ARG_INT } };

INITWRAP(sys_graphics_read_pixels);
Symbol SYM(sys_graphics_read_pixels) = {
    SYMNAME("sys_graphics_read_pixels"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "sys_graphics_read_pixels" }, { 0 } }
};
FuncInfo FUNCINFO(sys_graphics_read_pixels) = {
    .rettype = RET_INT,
    .args    = { ARG_INT, ARG_INT, ARG_INT, ARG_INT, ARG_INT, ARG_PTR }
};

INITWRAP(pkg_create_instance);
Symbol SYM(pkg_create_instance) = {
    SYMNAME("pkg_create_instance"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "pkg_create_instance" }, { 0 } }
};
FuncInfo FUNCINFO(pkg_create_instance) = { .rettype = RET_PTR, .args = { ARG_PTR, ARG_PTR } };

Symbol SYM(resource_register_package) = {
    SYMNAME("resource_register_package"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "resource_register_package" }, { 0 } }
};
FuncInfo FUNCINFO(resource_register_package) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(PackageModuleInfo_init_offset) = {
    SYMNAME("PackageModuleInfo->init"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "PackageModuleInfo", .name = "init" }, { 0 } }
};

Symbol SYM(PackageModuleInfo_file_info_offset) = {
    SYMNAME("PackageModuleInfo->file_info"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "PackageModuleInfo",
                .name = "file_info" },
             { 0 } }
};

Symbol SYM(PackageModuleInfo_list_files_start_offset) = {
    SYMNAME("PackageModuleInfo->list_files_start"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "PackageModuleInfo",
                .name = "list_files_start" },
             { 0 } }
};

Symbol SYM(PackageModuleInfo_list_files_next_offset) = {
    SYMNAME("PackageModuleInfo->list_files_next"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "PackageModuleInfo",
                .name = "list_files_next" },
             { 0 } }
};
