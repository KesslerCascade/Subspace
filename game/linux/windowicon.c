#include "ftl/sil.h"
#include "osdep.h"
#include "subspacegame.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define ICON_NAME "exe_icon.bmp"

#pragma pack(push, 1)
typedef struct BmpHeader {
    char magic[2];
    uint32 filesize;
    uint32 reserved;
    uint32 pixels;
    uint32 headersize;
    int32 width;
    int32 height;   // the last row is first, unless this is negative
    uint16 planes;
    uint16 bits;
    uint32 compression;
} BmpHeader;
#pragma pack(pop)

// FTL looks for exe_icon.png in ftl.dat, which doesn't have it, so its window has no icon. The
// picture is beside the program, as exe_icon.bmp.
void osSetWindowIcon()
{
    if (!symAddr(ftlbase, mem_alloc) || !symAddr(ftlbase, window_icon) ||
        !symAddr(ftlbase, window_icon_len) || FTL_window_icon)
        return;

    char path[PATH_MAX];
    ssize_t dirlen = readlink("/proc/self/exe", path, sizeof(path));
    while (dirlen > 0 && path[dirlen - 1] != '/')
        dirlen--;
    if (dirlen <= 0 || dirlen + sizeof(ICON_NAME) > sizeof(path))
        return;
    memcpy(path + dirlen, ICON_NAME, sizeof(ICON_NAME));

    FILE* f = fopen(path, "rbe");
    if (!f)
        return;

    BmpHeader hdr;
    if (fread(&hdr, sizeof(hdr), 1, f) != 1 || memcmp(hdr.magic, "BM", 2) != 0 || hdr.bits != 32 ||
        hdr.compression != 0 || hdr.width < 1 || hdr.width > 256 || hdr.height < 1 ||
        hdr.height > 256 || fseek(f, hdr.pixels, SEEK_SET) != 0)
        goto out;

    // FTL frees it
    int len    = hdr.width * hdr.height + 2;
    long* icon = FCALL(ftlbase, mem_alloc, len * sizeof(long), sizeof(long), 0);
    if (!icon)
        goto out;

    icon[0] = hdr.width;
    icon[1] = hdr.height;
    for (int y = hdr.height - 1; y >= 0; y--) {
        for (int x = 0; x < hdr.width; x++) {
            uint32 pixel = 0;
            if (fread(&pixel, sizeof(pixel), 1, f) != 1)
                pixel = 0;
            icon[2 + y * hdr.width + x] = pixel;
        }
    }
    FTL_window_icon     = icon;
    FTL_window_icon_len = len;

out:
    fclose(f);
}
