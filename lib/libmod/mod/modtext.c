#include "mod/modtext.h"
#include <cx/buffer.h>
#include <cx/container.h>

// 0x80 to 0x9f of Windows-1252; the rest is the same as in Unicode
static const uint16 win1252[] = { 0x20ac, 0x81,   0x201a, 0x192,  0x201e, 0x2026, 0x2020, 0x2021,
                                  0x2c6,  0x2030, 0x160,  0x2039, 0x152,  0x8d,   0x17d,  0x8f,
                                  0x90,   0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
                                  0x2dc,  0x2122, 0x161,  0x203a, 0x153,  0x9d,   0x17e,  0x178 };

static void decodeUTF16(string* out, const uint8* data, size_t sz, bool big)
{
    size_t n    = sz / 2;
    uint16* buf = xaAlloc((n + 1) * sizeof(uint16));
    for (size_t i = 0; i < n; i++) {
        uint8 b1 = data[i * 2], b2 = data[i * 2 + 1];
        buf[i] = big ? (uint16)(b1 << 8 | b2) : (uint16)(b2 << 8 | b1);
    }
    strFromUTF16(out, buf, n);
    xaFree(buf);
}

static void decode1252(string* out, const uint8* data, size_t sz)
{
    Buffer buf = bufCreate(sz + sz / 8 + 1);
    for (size_t i = 0; i < sz; i++) {
        uint32 c = data[i];
        if (c >= 0x80 && c < 0xa0)
            c = win1252[c - 0x80];

        uint8* p = bufReserve(&buf, 3);
        if (c < 0x80) {
            p[0] = (uint8)c;
            buf->len += 1;
        } else if (c < 0x800) {
            p[0] = (uint8)(0xc0 | c >> 6);
            p[1] = (uint8)(0x80 | (c & 0x3f));
            buf->len += 2;
        } else {
            p[0] = (uint8)(0xe0 | c >> 12);
            p[1] = (uint8)(0x80 | (c >> 6 & 0x3f));
            p[2] = (uint8)(0x80 | (c & 0x3f));
            buf->len += 3;
        }
    }
    strClear(out);
    strAppendBytes(out, buf->data, (uint32)buf->len);
    bufDestroy(&buf);
}

void modTextDecode(_Inout_ string* out, const uint8* data, size_t sz)
{
    string text = 0;

    if (sz >= 2 && data[0] == 0xff && data[1] == 0xfe) {
        decodeUTF16(&text, data + 2, sz - 2, false);
    } else if (sz >= 2 && data[0] == 0xfe && data[1] == 0xff) {
        decodeUTF16(&text, data + 2, sz - 2, true);
    } else {
        if (sz >= 3 && data[0] == 0xef && data[1] == 0xbb && data[2] == 0xbf) {
            data += 3;
            sz -= 3;
        }
        if (sz > 0)
            strAppendBytes(&text, data, (uint32)sz);
        if (!strEmpty(text) && !strValidUTF8(text))
            decode1252(&text, data, sz);
    }

    if (strFindChar(text, 0, '\r') >= 0) {
        strReplace(&text, text, _S"\r\n", _S"\n", 0);
        strReplaceChar(&text, text, '\r', '\n');
    }

    strDestroy(out);
    *out = text;
}

void modTextEncode(_Inout_ Buffer* out, strref text)
{
    foreach (string, si, text) {
        uint32 start = 0;
        for (uint32 i = 0; i < si.len; i++) {
            if (si.bytes[i] != '\n')
                continue;
            bufAppendBytes(out, si.bytes + start, i - start);
            bufAppendBytes(out, "\r\n", 2);
            start = i + 1;
        }
        bufAppendBytes(out, si.bytes + start, si.len - start);
    }
}
