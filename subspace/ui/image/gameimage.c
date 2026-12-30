#include "ui/image/gameimage.h"
#include "ui/image/imagedrivers.h"
#include "ui/image/imageload.h"

#include "gamedata/blueprint.h"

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

// Puts one picture on top of another of the same size, tinted with a color
static void blend(Image* dst, Image* src, int r, int g, int b)
{
    int tint[3] = { r, g, b };
    if (dst->width != src->width || dst->height != src->height)
        return;

    for (int i = 0; i < dst->width * dst->height; i++) {
        uint8 *d = &dst->pixels[i * 4], *s = &src->pixels[i * 4];
        int under = d[3] * (255 - s[3]) / 255;
        int alpha = s[3] + under;
        if (alpha == 0)
            continue;
        for (int c = 0; c < 3; c++)
            d[c] = (uint8)((s[c] * tint[c] / 255 * s[3] + d[c] * under) / alpha);
        d[3] = (uint8)alpha;
    }
}

// The first frame of an animation
static Image* loadFrame(GameData* data, strref type, strref anim)
{
    Image* ret  = NULL;
    string path = 0;
    int x, y, w, h;

    if (gamedataAnimFrame(data, type, anim, &path, &x, &y, &w, &h)) {
        Image* sheet = NULL;
        if (strEndsWith(path, _S".png")) {
            strSubStrI(&path, 0, -4);
            sheet = loadPng(data->ftldat, NULL, path, NULL);
        }
        if (sheet)
            ret = imageSlice(sheet, x, y, w, h);
        objRelease(&sheet);
    }

    strDestroy(&path);
    return ret;
}

// Someone aboard, facing us. What is on the layer above is in the color of who they belong to
static Image* loadPerson(GameData* data, strref name, int r, int g, int b)
{
    string anim = 0, path = 0;
    int x, y, w, h;
    strConcat(&anim, name, _S"_walk_down");

    Image* ret = loadFrame(data, _S"anim", anim);
    if (!ret) {
        // FTL has a race that only mods use, with a portrait that is taken from the pictures of humans
        strConcat(&anim, name, _S"_portrait");
        Image* own = gamedataAnimFrame(data, _S"anim", anim, &path, &x, &y, &w, &h) ?
            loadPng(data->ftldat, _S"people/", name, _S"_base") :
            NULL;
        ret = own ? imageSlice(own, x, y, w, h) : NULL;
        objRelease(&own);
    }
    if (ret && ret->pixels && gamedataAnimFrame(data, _S"anim", anim, &path, &x, &y, &w, &h)) {
        Image* sheet = loadPng(data->ftldat, _S"people/", name, _S"_layer1");
        if (sheet) {
            Image* layer = imageSlice(sheet, x, y, w, h);
            blend(ret, layer, r, g, b);
            objRelease(&layer);
            objRelease(&sheet);
        }
    }

    strDestroy(&anim);
    strDestroy(&path);
    return ret;
}

// Weapons point up in the game's files. The store shows them on their side, and so do we
static Image* turnRight(Image* img)
{
    Image* ret = imageCreateEmpty();
    int w = img->height, h = img->width;

    ret->pixels = xaAlloc(w * h * 4);
    ret->width  = w;
    ret->height = h;
    ret->bpp    = 4;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++)
            memcpy(&ret->pixels[(y * w + x) * 4], &img->pixels[((w - 1 - x) * h + y) * 4], 4);
    }
    return ret;
}

static Image* loadWeapon(GameData* data, Blueprint* bp)
{
    Image* img = loadFrame(data, _S"weaponAnim", bp->image);
    Image* ret = img && img->pixels ? turnRight(img) : NULL;
    objRelease(&img);
    return ret;
}

// As in the store
static Image* loadDrone(GameData* data, Blueprint* bp, strref name)
{
    if (strEq(bp->kind, _S"REPAIR"))
        return loadPerson(data, _S"repair", 100, 255, 100);
    if (strEq(bp->kind, _S"BATTLE") || strEq(bp->kind, _S"BOARDER"))
        return loadPerson(data,
                          strEq(name, _S"BOARDER_ION") ? _S"boarder_ion" : _S"battle",
                          100,
                          255,
                          100);

    Image* ret = loadPng(data->ftldat, _S"ship/drones/", bp->image, _S"_charged");
    if (ret && strEq(bp->kind, _S"DEFENSE")) {
        Image* gun = loadPng(data->ftldat, _S"ship/drones/", bp->image, _S"_gun_on");
        if (gun)
            blend(ret, gun, 255, 255, 255);
        objRelease(&gun);
    }
    return ret;
}

// Whether something is drawn there, and not on its own
static bool visible(Image* img, int x, int y)
{
    if (img->pixels[(y * img->width + x) * 4 + 3] == 0)
        return false;

    int n = 0;
    for (int j = max(y - 1, 0); j <= min(y + 1, img->height - 1); j++) {
        for (int i = max(x - 1, 0); i <= min(x + 1, img->width - 1); i++)
            n += img->pixels[(j * img->width + i) * 4 + 3] != 0;
    }
    return n > 1;
}

// Cuts off what is transparent. Some pictures have a stray pixel in a corner, which doesn't count
static Image* trim(Image* img)
{
    int x1 = img->width, y1 = img->height, x2 = 0, y2 = 0;
    for (int y = 0; y < img->height; y++) {
        for (int x = 0; x < img->width; x++) {
            if (!visible(img, x, y))
                continue;
            x1 = min(x1, x);
            y1 = min(y1, y);
            x2 = max(x2, x + 1);
            y2 = max(y2, y + 1);
        }
    }
    return x2 > x1 ? imageSlice(img, x1, y1, x2 - x1, y2 - y1) : NULL;
}

// Keeps what is white, in a quiet color, and drops the black edge around it
static void flatten(Image* img)
{
    for (int i = 0; i < img->width * img->height; i++) {
        uint8* p = &img->pixels[i * 4];
        p[3]     = (uint8)(p[3] * p[0] / 255);
        p[0]     = 0x96;
        p[1]     = 0xa0;
        p[2]     = 0xbe;
    }
}

_Ret_maybenull_ Image* gameImageLoad(_In_ GameData* data, strref type, strref name)
{
    Image* img    = NULL;
    Blueprint* bp = gamedataGetBlueprint(data, type, name);

    if (strEq(type, _S"Resource"))
        img = loadPng(data->ftldat, _S"ui_icons/icon_", name, NULL);
    else if (strEq(type, _S"System"))
        img = loadPng(data->ftldat, _S"icons/s_", name, _S"_overlay");
    else if (strEq(type, _S"Upgrade"))
        img = loadPng(data->ftldat, _S"icons/s_", name, _S"_overlay");
    else if (strEq(type, _S"Crew"))
        img = loadPerson(data, name, 255, 255, 255);
    else if (bp && strEq(type, _S"Weapon"))
        img = loadWeapon(data, bp);
    else if (bp && strEq(type, _S"Drone"))
        img = loadDrone(data, bp, name);
    else if (bp && strEq(type, _S"Ship"))
        img = loadPng(data->ftldat, _S"customizeUI/miniship_", bp->image, NULL);
    objRelease(&bp);

    if (img && img->pixels && strEq(type, _S"Upgrade"))
        flatten(img);

    Image* ret = img && img->pixels ? trim(img) : NULL;
    objRelease(&img);
    return ret;
}

bool gameImageResize(_In_ Image* img, int width, int height)
{
    if (width == img->width && height == img->height)
        return true;

    // Each channel is resampled for itself, so what is transparent must not have any color
    for (int i = 0; i < img->width * img->height; i++) {
        uint8* p = &img->pixels[i * 4];
        for (int c = 0; c < 3; c++) p[c] = (uint8)((p[c] * p[3] + 127) / 255);
    }

    if (!imageResample(img, width, height))
        return false;

    for (int i = 0; i < img->width * img->height; i++) {
        uint8* p = &img->pixels[i * 4];
        for (int c = 0; c < 3; c++) p[c] = p[3] ? (uint8)min((p[c] * 255 + p[3] / 2) / p[3], 255) : 0;
    }
    return true;
}
