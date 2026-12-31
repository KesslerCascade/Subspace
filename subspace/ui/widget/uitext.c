#include "uitext.h"

void uiTextWrap(sa_string* out, CxUiFont* font, strref text, int32 width)
{
    sa_string paras, words;
    string line = 0, longer = 0;
    saInit(&paras, string, 4);
    saInit(&words, string, 16);

    strSplit(&paras, text, _S"\n", true);
    foreach (sarray, pidx, string, para, paras) {
        strSplit(&words, para, _S" ", false);
        strClear(&line);
        foreach (sarray, widx, string, word, words) {
            if (strEmpty(line)) {
                strDup(&line, word);
                continue;
            }
            strNConcat(&longer, line, _S" ", word);
            if (cxuiFontAdvance(font, longer) > width) {
                saPush(out, string, line);
                strDup(&line, word);
            } else {
                strDup(&line, longer);
            }
        }
        saPush(out, string, line);
    }

    strDestroy(&line);
    strDestroy(&longer);
    saDestroy(&words);
    saDestroy(&paras);
}

void uiTextDrawFit(CxUiDraw* d, CxUiFont* font, CxUiRect box, strref text, flags_t align,
                   CxUiColor color)
{
    string fit = 0;
    if (box.w <= 0)
        return;

    strDup(&fit, text);
    if (cxuiFontAdvance(font, text) > box.w) {
        // the most characters that fit
        int32 lo = 0, hi = (int32)strLen(text);
        while (lo < hi) {
            int32 mid = (lo + hi + 1) / 2;
            strSubStrU8(&fit, text, 0, mid);
            strAppend(&fit, _S"\xe2\x80\xa6");
            if (cxuiFontAdvance(font, fit) <= box.w)
                lo = mid;
            else
                hi = mid - 1;
        }
        strSubStrU8(&fit, text, 0, lo);
        strAppend(&fit, _S"\xe2\x80\xa6");
    }
    cxuiDrawTextBox(d, font, box, fit, align, color);
    strDestroy(&fit);
}

int32 uiTextWrappedHeight(CxUiFont* font, strref text, int32 width)
{
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);

    sa_string lines;
    saInit(&lines, string, 8);
    uiTextWrap(&lines, font, text, width);

    int32 ret = saSize(lines) * fm.height;
    saDestroy(&lines);
    return ret;
}

int32 uiTextDrawWrapped(CxUiDraw* d, CxUiFont* font, CxUiRect box, strref text, flags_t align,
                        CxUiColor color)
{
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);

    sa_string lines;
    saInit(&lines, string, 8);
    uiTextWrap(&lines, font, text, box.w);

    cxuiDrawClipPush(d, box);
    foreach (sarray, idx, string, line, lines) {
        CxUiRect lbox = { box.x, box.y + idx * fm.height, box.w, fm.height };
        cxuiDrawTextBox(d, font, lbox, line, align, color);
    }
    cxuiDrawClipPop(d);

    int32 ret = saSize(lines) * fm.height;
    saDestroy(&lines);
    return ret;
}

CxUiFont* uiFontFor(CxUiFont** font, CxUiWidget* w, strref faces, float32 size, uint32 flags)
{
    if (*font && cxuiFontScale(*font) != cxuiWidgetScale(w))
        objRelease(font);
    if (!*font)
        *font = cxuiFontCreateFor(
            w,
            &(CxUiFontDesc){ .faces = faces, .size = size, .flags = flags });
    return *font;
}

CxUiRect uiWidgetRect(CxUiWidget* w)
{
    return w->_bounds;
}
