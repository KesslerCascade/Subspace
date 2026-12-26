#include "ui/image/gameimage.h"
#include "ui/image/imagedrivers.h"
#include "ui/image/imageload.h"

// Size of one picture in a sheet of a race's animations
#define CREW_SIZE 35

static Image* loadPng(VFS* vfs, strref prefix, strref name, strref suffix)
{
    Image* ret  = NULL;
    string path = 0;
    strNConcat(&path, _S"/img/", prefix, name, suffix, _S".png");

    ImageLoad* load = vfsExist(vfs, path) ? imageloadLoadFile(_S"png", vfs, path) : NULL;
    if (load) {
        if (imageDriverPng(load) && load->image->bpp == 4)
            ret = objAcquire(load->image);
        objRelease(&load);
    }

    strDestroy(&path);
    return ret;
}

// Puts one picture on top of another of the same size
static void blend(Image* dst, Image* src)
{
    if (dst->width != src->width || dst->height != src->height)
        return;

    for (int i = 0; i < dst->width * dst->height; i++) {
        uint8 *d = &dst->pixels[i * 4], *s = &src->pixels[i * 4];
        int under = d[3] * (255 - s[3]) / 255;
        int alpha = s[3] + under;
        if (alpha == 0)
            continue;
        for (int c = 0; c < 3; c++) d[c] = (uint8)((s[c] * s[3] + d[c] * under) / alpha);
        d[3] = (uint8)alpha;
    }
}

static Image* loadCrew(VFS* vfs, strref race)
{
    Image* sheet = loadPng(vfs, _S"people/", race, _S"_base");
    if (!sheet)
        return NULL;

    Image* ret = imageSlice(sheet, 0, 0, CREW_SIZE, CREW_SIZE);
    objRelease(&sheet);

    sheet = loadPng(vfs, _S"people/", race, _S"_layer1");
    if (sheet) {
        Image* layer = imageSlice(sheet, 0, 0, CREW_SIZE, CREW_SIZE);
        blend(ret, layer);
        objRelease(&layer);
        objRelease(&sheet);
    }
    return ret;
}

// The game has these in black and colors them itself
static void whiten(Image* img)
{
    for (int i = 0; i < img->width * img->height; i++) {
        uint8* p = &img->pixels[i * 4];
        p[0] = p[1] = p[2] = 255;
        p[3]               = (uint8)min(p[3] * 2, 255);
    }
}

static Image* trim(Image* img)
{
    int x1 = img->width, y1 = img->height, x2 = 0, y2 = 0;
    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            if (img->pixels[(y * img->width + x) * 4 + 3] == 0)
                continue;
            x1 = min(x1, x);
            y1 = min(y1, y);
            x2 = max(x2, x + 1);
            y2 = max(y2, y + 1);
        }
    }
    return x2 > x1 ? imageSlice(img, x1, y1, x2 - x1, y2 - y1) : NULL;
}

_Ret_maybenull_ Image* gameImageLoad(VFS* vfs, strref type, strref name)
{
    Image* img = NULL;
    if (strEq(type, _S"Resource"))
        img = loadPng(vfs, _S"ui_icons/icon_", name, NULL);
    else if (strEq(type, _S"System"))
        img = loadPng(vfs, _S"icons/s_", name, _S"_overlay");
    else if (strEq(type, _S"Crew"))
        img = loadCrew(vfs, name);
    else if (strEq(type, _S"Drone"))
        img = loadPng(vfs, _S"systemUI/weapbox_icon_D_", name, NULL);
    else if (strEq(type, _S"Weapon"))
        img = loadPng(vfs, _S"systemUI/weapbox_icon_W_", name, NULL);

    if (!img)
        return NULL;
    if (strEq(type, _S"Weapon"))
        whiten(img);

    Image* ret = trim(img);
    objRelease(&img);
    return ret;
}
