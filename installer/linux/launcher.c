// Starts Subspace from its AppImage.
//
// The libraries in usr/lib/spare are ones that the system's graphics drivers use too, and a driver may need
// a newer one than ours. So the system's are used, and ours only for those that it doesn't have.

#include <dirent.h>
#include <dlfcn.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// a symbol that GTK needs, and that a system's library may be too old for
static const char* const needed[][2] = {
    { "libwayland-client.so.0", "wl_fixes_interface" },
};

static int usable(const char* name)
{
    void* lib = dlopen(name, RTLD_LAZY | RTLD_LOCAL);
    if (!lib)
        return 0;
    for (size_t i = 0; i < sizeof(needed) / sizeof(needed[0]); i++) {
        if (!strcmp(name, needed[i][0]) && !dlsym(lib, needed[i][1]))
            return 0;
    }
    return 1;
}

static void add(char* list, size_t size, const char* item)
{
    size_t len = strlen(list);
    snprintf(list + len, size - len, "%s%s", len ? ":" : "", item);
}

static void set(const char* name, const char* saved, char* value, size_t size)
{
    const char* old = getenv(name);
    setenv(saved, old ? old : "", 1);
    if (!*value)
        return;
    if (old && *old)
        add(value, size, old);
    setenv(name, value, 1);
}

// GTK prefers OpenGL ES, but its loader ends the program if the system has no library for that. This stays
// set for what Subspace starts, since other programs with GTK have the same trouble there.
static void avoidGles(void)
{
    char value[1024] = "gles-api";
    if (dlopen("libGLESv2.so.2", RTLD_LAZY | RTLD_LOCAL))
        return;
    const char* old = getenv("GDK_DISABLE");
    if (old && *old)
        snprintf(value, sizeof(value), "%s,gles-api", old);
    setenv("GDK_DISABLE", value, 1);
}

int main(int argc, char** argv)
{
    static char libs[32768], schemas[32768];
    char root[PATH_MAX], path[PATH_MAX + 512];

    (void)argc;
    ssize_t len = readlink("/proc/self/exe", root, sizeof(root) - 1);
    if (len < 0) {
        perror("subspace");
        return 1;
    }
    root[len] = 0;
    *strrchr(root, '/') = 0;

    // each of them is in a directory of its own, named like it
    snprintf(path, sizeof(path), "%s/usr/lib/spare", root);
    DIR* dir = opendir(path);
    for (struct dirent* e; dir && (e = readdir(dir));) {
        if (e->d_name[0] == '.' || usable(e->d_name))
            continue;
        snprintf(path, sizeof(path), "%s/usr/lib/spare/%s", root, e->d_name);
        add(libs, sizeof(libs), path);
    }
    if (dir)
        closedir(dir);
    snprintf(schemas, sizeof(schemas), "%s/usr/share/glib-2.0/schemas", root);

    // subspace/linux/appimage.c puts them back
    set("LD_LIBRARY_PATH", "SUBSPACE_OLD_LIBRARY_PATH", libs, sizeof(libs));
    set("GSETTINGS_SCHEMA_DIR", "SUBSPACE_OLD_SCHEMA_DIR", schemas, sizeof(schemas));

    avoidGles();

    snprintf(path, sizeof(path), "%s/usr/bin/subspace", root);
    argv[0] = path;
    execv(path, argv);
    perror(path);
    return 1;
}
