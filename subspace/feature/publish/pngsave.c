#include "pngsave.h"
#include <cx/fs.h>
#include <png.h>

static void onWrite(png_structp png, png_bytep data, size_t sz)
{
    size_t written = 0;
    if (!fsWrite((FSFile*)png_get_io_ptr(png), data, sz, &written) || written != sz)
        png_error(png, "Could not write");
}

static void onFlush(png_structp png) {}

static bool writeTo(FSFile* file, Image* img)
{
    png_structp png      = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    png_infop info       = png ? png_create_info_struct(png) : NULL;
    volatile bool ret    = false;
    if (info && !setjmp(png_jmpbuf(png))) {
        png_set_write_fn(png, file, onWrite, onFlush);
        png_set_IHDR(png,
                     info,
                     img->width,
                     img->height,
                     8,
                     img->bpp == 4 ? PNG_COLOR_TYPE_RGB_ALPHA : PNG_COLOR_TYPE_RGB,
                     PNG_INTERLACE_NONE,
                     PNG_COMPRESSION_TYPE_DEFAULT,
                     PNG_FILTER_TYPE_DEFAULT);
        png_write_info(png, info);
        for (int y = 0; y < img->height; y++)
            png_write_row(png, img->pixels + (size_t)y * img->width * img->bpp);
        png_write_end(png, info);
        ret = true;
    }
    if (png)
        png_destroy_write_struct(&png, info ? &info : NULL);
    return ret;
}

bool pngSave(_In_ Image* img, strref path)
{
    string temp = 0;
    bool ret    = false;
    strConcat(&temp, path, _S".new");
    FSFile* file = fsOpen(temp, FS_Overwrite);
    if (file) {
        ret = writeTo(file, img);
        ret &= fileClose(&file);
        ret = ret && fsRename(temp, path);
        if (!ret)
            fsDelete(temp);
    }
    strDestroy(&temp);
    return ret;
}
