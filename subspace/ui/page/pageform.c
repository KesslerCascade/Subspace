#include "pageform.h"
#include <cx/fs.h>
#include "ui/widget/uitext.h"

// Gives a new widget to its container
#define place(parent, w)                \
    do {                                \
        ObjInst* _ref = ObjInst(w);     \
        cxuiContainerAppend(parent, w); \
        objRelease(&_ref);              \
    } while (0)

CxUiBox* pageColumn(void)
{
    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 10, 12, 10, 10 }, .gap = 7 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    return box;
}

CxUiBox* _pageBox(CxUiWidget* parent, uint32 orient, int32 gap)
{
    CxUiBox* box = cxuiBoxCreate(&(CxUiBoxDesc){
        .orient = orient,
        .gap    = gap,
        .align  = { CXUI_ALIGN_Start,
                    orient == CXUI_ORIENT_H ? CXUI_ALIGN_Center : CXUI_ALIGN_Start } });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_H);
    place(parent, box);
    return box;
}

CxUiRadioGroup* _pageRadioGroup(CxUiWidget* parent, int32 gap, CxUiChangeFn changed, void* self)
{
    CxUiRadioGroup* group = cxuiRadioGroupCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .gap = gap });
    cxuiWidgetSetExpand(group, CXUI_EXPAND_H);
    if (changed)
        cxuiOnChange(group, changed, stvar(ptr, self));
    place(parent, group);
    return group;
}

static bool focusTask(stvlist* cvars, stvlist* args)
{
    cxuiFocus(stvlNextObj(cvars, CxUiWidget));
    return true;
}

void _pageFocusFirst(CxUiWidget* w)
{
    cxuiPost(closureCreate(focusTask, stvar(object, w)));
}

void pageLiteral(string* text)
{
    if (strFind(*text, 0, _S"&") == strEnd)
        return;
    sa_string parts;
    saInit(&parts, string, 4);
    strSplit(&parts, *text, _S"&", true);
    strJoin(text, parts, _S"&&");
    saDestroy(&parts);
}

CxUiLabel* _pageTitle(CxUiWidget* parent, strref text)
{
    string title = 0;
    strDup(&title, text);
    pageLiteral(&title);
    CxUiLabel* label = _pageLabel(parent, title);
    strDestroy(&title);
    cxuiWidgetSetFont(
        label,
        &(CxUiFontDesc){ .faces = UI_FONT_SANS, .size = 10, .flags = CXUI_FONT_Bold });
    return label;
}

CxUiLabel* _pageText(CxUiWidget* parent, strref text, int32 height)
{
    CxUiLabel* label = cxuiLabelCreate(
        &(CxUiLabelDesc){ .text = text, .align = CXUI_TEXT_Top, .wrap = true, .columns = 40 });
    cxuiWidgetSetExpand(label, CXUI_EXPAND_H);
    cxuiWidgetSetMinSize(label, cxuiLen(0), cxuiLen(height));
    place(parent, label);
    return label;
}

CxUiLabel* _pageLabel(CxUiWidget* parent, strref text)
{
    CxUiLabel* label = cxuiLabelCreate(&(CxUiLabelDesc){ .text = text });
    place(parent, label);
    return label;
}

void _pageSpace(CxUiWidget* parent, int32 width, int32 height)
{
    CxUiSpace* space = cxuiSpaceCreate(cxuiLen(width), cxuiLen(height));
    place(parent, space);
}

void _pageFill(CxUiWidget* parent)
{
    CxUiWidget* fill = CxUiWidget(cxuiFillCreate());
    place(parent, fill);
}

void _pageSeparator(CxUiWidget* parent)
{
    CxUiPanel* line = cxuiPanelCreate(&(CxUiPanelDesc){ .bg = CXUI_HEX(0xa0a0a0) });
    cxuiWidgetSetNaturalSize(line, cxuiLen(1), cxuiLen(1));
    cxuiWidgetSetExpand(line, CXUI_EXPAND_H);
    place(parent, line);
}

CxUiCheck* _pageCheck(CxUiWidget* parent, strref title, strref tip, CxUiChangeFn changed, void* self)
{
    CxUiCheck* check = cxuiCheckCreate(&(CxUiCheckDesc){ .title = title });
    cxuiWidgetSetTip(check, tip);
    if (changed)
        cxuiOnChange(check, changed, stvar(ptr, self));
    place(parent, check);
    return check;
}

CxUiRadio* _pageRadio(CxUiWidget* parent, strref title, strref tip)
{
    CxUiRadio* radio = cxuiRadioCreate(&(CxUiRadioDesc){ .title = title });
    cxuiWidgetSetTip(radio, tip);
    place(parent, radio);
    return radio;
}

CxUiButton* _pageButton(CxUiWidget* parent, strref title, int32 padding, CxUiActivateFn clicked,
                        void* self)
{
    CxUiButton* button = cxuiButtonCreate(
        &(CxUiButtonDesc){ .title = title, .padding = { 9, padding } });
    if (clicked)
        cxuiOnActivate(button, clicked, stvar(ptr, self));
    place(parent, button);
    return button;
}

CxUiTextField* _pageTextField(CxUiWidget* parent, int32 columns, CxUiChangeFn changed, void* self)
{
    CxUiTextField* field = cxuiTextFieldCreate(&(CxUiTextFieldDesc){ .columns = columns });
    if (!columns)
        cxuiWidgetSetExpand(field, CXUI_EXPAND_H);
    if (changed)
        cxuiOnChange(field, changed, stvar(ptr, self));
    place(parent, field);
    return field;
}

void pageSetText(CxUiTextField* field, strref text)
{
    if (strEq(cxuiTextFieldText(field), text))
        return;

    // show the beginning of it
    cxuiTextFieldSetText(field, text);
    cxuiTextFieldSetCaret(field, 0);
}

bool pageBrowseFolder(CxUiWindow* parent, strref title, string* path)
{
    string chosen = 0;
    bool ret      = cxuiFileDialog(&(CxUiFileDialogDesc){ .parent     = parent,
                                                          .title      = title,
                                                          .mode       = CXUI_FILE_Folder,
                                                          .initialDir = *path },
                              &chosen) != CXUI_FILE_Cancelled;
    if (ret) {
        strDup(path, chosen);
        pathNormalize(path);
    }
    strDestroy(&chosen);
    return ret;
}
