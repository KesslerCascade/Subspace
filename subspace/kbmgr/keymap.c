#include "keymap.h"

typedef struct KeyMapEnt {
    CxUiKey key;
    int32 ftl;
    const char* label;
    const char* oldname;
} KeyMapEnt;

// Letters, digits and function keys aren't in here
// TODO: translate the labels?
static const KeyMapEnt keymap[] = {
    { CXUI_KEY_Space,        ' ',  "Space",  "K_SP"           },
    { CXUI_KEY_Backspace,    8,    "BkSp",   "K_BS"           },
    { CXUI_KEY_Tab,          9,    "Tab",    "K_TAB"          },
    { CXUI_KEY_Enter,        13,   "Enter",  "K_CR"           },
    { CXUI_KEY_Pause,        19,   "Pause",  "K_PAUSE"        },
    { CXUI_KEY_Quote,        '\'', "'",      "K_apostrophe"   },
    { CXUI_KEY_Comma,        ',',  ",",      "K_comma"        },
    { CXUI_KEY_Minus,        '-',  "-",      "K_minus"        },
    { CXUI_KEY_Period,       '.',  ".",      "K_period"       },
    { CXUI_KEY_Slash,        '/',  "/",      "K_slash"        },
    { CXUI_KEY_Semicolon,    ';',  ";",      "K_semicolon"    },
    { CXUI_KEY_Equals,       '=',  "=",      "K_equal"        },
    { CXUI_KEY_BracketLeft,  '[',  "[",      "K_bracketleft"  },
    { CXUI_KEY_Backslash,    '\\', "\\",     "K_backslash"    },
    { CXUI_KEY_BracketRight, ']',  "]",      "K_bracketright" },
    { CXUI_KEY_Grave,        '`',  "` (~)",  "K_grave"        },
    { CXUI_KEY_Delete,       127,  "Delete", "K_DEL"          },
    { CXUI_KEY_PadDecimal,   266,  "NP .",   "K_NP_DECIMAL"   },
    { CXUI_KEY_PadDivide,    267,  "NP /",   "K_NP_DIVIDE"    },
    { CXUI_KEY_PadMultiply,  268,  "NP *",   "K_NP_MULTIPLY"  },
    { CXUI_KEY_PadSubtract,  269,  "NP -",   "K_NP_SUBTRACT"  },
    { CXUI_KEY_PadAdd,       270,  "NP +",   "K_NP_ADD"       },
    { CXUI_KEY_Up,           273,  "Up",     "K_UP"           },
    { CXUI_KEY_Down,         274,  "Down",   "K_DOWN"         },
    { CXUI_KEY_Right,        275,  "Right",  "K_RIGHT"        },
    { CXUI_KEY_Left,         276,  "Left",   "K_LEFT"         },
    { CXUI_KEY_Insert,       277,  "Insert", "K_INS"          },
    { CXUI_KEY_Home,         278,  "Home",   "K_HOME"         },
    { CXUI_KEY_End,          279,  "End",    "K_END"          },
    { CXUI_KEY_PageUp,       280,  "PgUp",   "K_PGUP"         },
    { CXUI_KEY_PageDown,     281,  "PgDown", "K_PGDN"         },
};
#define KEYMAP_SIZE (sizeof(keymap) / sizeof(keymap[0]))

int32 keymapFTL(CxUiKey key)
{
    // FTL uses the lowercase letters
    if (key >= CXUI_KEY_A && key <= CXUI_KEY_Z)
        return 'a' + (key - CXUI_KEY_A);
    if (key >= CXUI_KEY_0 && key <= CXUI_KEY_9)
        return '0' + (key - CXUI_KEY_0);
    if (key >= CXUI_KEY_F1 && key <= CXUI_KEY_F15)
        return 282 + (key - CXUI_KEY_F1);

    for (size_t i = 0; i < KEYMAP_SIZE; i++) {
        if (keymap[i].key == key)
            return keymap[i].ftl;
    }

    return 0;
}

bool keymapDisplay(string* out, CxUiKey key)
{
    for (size_t i = 0; i < KEYMAP_SIZE; i++) {
        if (keymap[i].key == key) {
            strCopy(out, (strref)keymap[i].label);
            return true;
        }
    }

    // the rest are called the same as in the settings
    if (keymapFTL(key) != 0)
        return cxuiKeyFormat(out, key, 0);

    strClear(out);
    return false;
}

static CxUiKey parseOld(strref name)
{
    for (size_t i = 0; i < KEYMAP_SIZE; i++) {
        if (strEq(name, (strref)keymap[i].oldname))
            return keymap[i].key;
    }

    // typed with Shift, on the same key as one that can be bound
    if (strEq(name, _S"K_tilde"))
        return CXUI_KEY_Grave;
    if (strEq(name, _S"K_plus"))
        return CXUI_KEY_Equals;

    // letters, digits and function keys differ only in the prefix
    CxUiKey key = CXUI_KEY_None;
    uint32 mods = 0;
    string temp = 0;
    strSubStr(&temp, name, 2, strEnd);
    cxuiKeyParse(&key, &mods, temp);
    strDestroy(&temp);
    return key;
}

CxUiKey keymapParse(strref name)
{
    CxUiKey key = CXUI_KEY_None;
    uint32 mods = 0;

    if (strBeginsWith(name, _S"K_"))
        key = parseOld(name);
    else if (!cxuiKeyParse(&key, &mods, name) || mods != 0)
        return CXUI_KEY_None;

    return keymapFTL(key) != 0 ? key : CXUI_KEY_None;
}
