#include <cx/container.h>
#include "ui/panel/runsummary/upgradestrip.h"

// Sizes are in 96 DPI pixels
#define STRIP_LINE 18
#define STRIP_PAD 1
#define SIDE 5
#define COLUMN 53
#define COLUMN_THIN 47       // with thinner bars, for when there would be too few columns
#define COLUMNS_THIN 3
#define ICON 13
#define ICON_WIDTH 17
#define LEVEL_WIDTH 3
#define LEVEL_HEIGHT 10
#define MAX_LEVELS 8         // more than that is shown as a number

static const CxUiColor colorStrip  = CXUI_HEX(0x181834);
static const CxUiColor colorNumber = CXUI_HEX(0xc8d0e6);
static const CxUiColor colorHad    = CXUI_HEX(0x5aaa5a);
static const CxUiColor colorGained = CXUI_HEX(0xffcd50);
static const CxUiColor colorLeft   = CXUI_HEX(0x3a3a56);

static int32 px(float32 scale, int32 n)
{
    return (int32)(n * scale + 0.5f);
}

static int32 columns(int32 w, float32 scale, bool* thin)
{
    w -= px(scale, SIDE) + 1;
    int32 n = w / px(scale, COLUMN);
    *thin   = n < COLUMNS_THIN;
    if (*thin)
        n = min(w / px(scale, COLUMN_THIN), COLUMNS_THIN);
    return max(n, 1);
}

static bool isReactor(UpgradeCell* cell)
{
    return strEq(cell->name, _S"reactor");
}

// Where a cell is, counted from the first column of the first line
static int32 place(SummaryRow* row, int32 idx, int32 cols)
{
    // the reactor is the last in the list
    UpgradeCell* last = row->upgrades.a[saSize(row->upgrades) - 1];
    if (!isReactor(last))
        return idx;
    if (row->upgrades.a[idx] == last)
        return cols - 1;
    return idx < cols - 1 ? idx : idx + 1;
}

int32 upgradeStripHeight(_In_ SummaryRow* row, int32 w, float32 scale)
{
    bool thin;
    int32 cols = columns(w, scale, &thin), lines = 1;
    for (int32 i = 0; i < saSize(row->upgrades); i++)
        lines = max(lines, place(row, i, cols) / cols + 1);
    return px(scale, STRIP_LINE) * lines + px(scale, STRIP_PAD) * 2;
}

static void drawCell(SubspaceUI* ui, CxUiDraw* d, CxUiFont* font, UpgradeCell* cell, CxUiRect box,
                     bool thin, float32 scale)
{
    int32 iconw    = px(scale, ICON_WIDTH);
    CxUiImage* img = isReactor(cell) ?
        ssuiImage(ui, _S"reactor", scale) :
        ssuiGameImage(ui, _S"Upgrade", cell->name, scale, iconw, px(scale, ICON));
    if (img) {
        CxUiSize sz = cxuiImageSize(img);
        cxuiDrawImage(d,
                      img,
                      NULL,
                      (CxUiRect){ box.x + (iconw - sz.w) / 2, box.y + (box.h - sz.h) / 2, sz.w, sz.h });
    }

    int32 x = box.x + iconw + px(scale, thin ? 2 : 3);
    if (cell->max == 0 || cell->max > MAX_LEVELS) {
        string text = 0;
        strFromInt32(&text, cell->to, 10);
        cxuiDrawTextBox(d,
                        font,
                        (CxUiRect){ x, box.y, box.x + box.w - x, box.h },
                        text,
                        CXUI_TEXT_Left | CXUI_TEXT_Middle,
                        colorNumber);
        strDestroy(&text);
        return;
    }

    int32 w = px(scale, thin ? LEVEL_WIDTH - 1 : LEVEL_WIDTH), h = px(scale, LEVEL_HEIGHT);
    for (int32 i = 0; i < cell->max; i++) {
        cxuiDrawFill(d,
                     x + i * (w + max(px(scale, 1), 1)),
                     box.y + (box.h - h) / 2,
                     w,
                     h,
                     i < cell->from   ? colorHad :
                         i < cell->to ? colorGained :
                                        colorLeft);
    }
}

void upgradeStripDraw(_In_ SubspaceUI* ui, _In_ CxUiDraw* d, _In_ CxUiFont* font,
                      _In_opt_ SummaryRow* row, CxUiRect box, int32 w, float32 scale)
{
    cxuiDrawFill(d, box.x, box.y, box.w, box.h, colorStrip);
    if (!row)
        return;

    bool thin;
    int32 cols = columns(w, scale, &thin), h = px(scale, STRIP_LINE);
    int32 left = box.x + px(scale, SIDE), room = box.x + box.w - 1 - left;
    foreach (sarray, idx, UpgradeCell*, cell, row->upgrades) {
        int32 at = place(row, idx, cols), col = at % cols;
        int32 x1 = left + room * col / cols, x2 = left + room * (col + 1) / cols;
        drawCell(ui,
                 d,
                 font,
                 cell,
                 (CxUiRect){ x1, box.y + px(scale, STRIP_PAD) + at / cols * h, x2 - x1, h },
                 thin,
                 scale);
    }
}
