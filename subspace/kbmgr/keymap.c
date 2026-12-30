#include "keymap.h"
#include <cx/format.h>

typedef struct KeyMapEnt {
    CxUiKey key;   // not for punctuation, which goes by its character
    int32 code;
    const char* label;
    const char* name;
} KeyMapEnt;

// Letters, digits and function keys aren't in here
// TODO: translate the labels?
static const KeyMapEnt keymap[] = {
    { CXUI_KEY_Space,       ' ',  "Space",  "K_SP"           },
    { CXUI_KEY_Backspace,   8,    "BkSp",   "K_BS"           },
    { CXUI_KEY_Tab,         9,    "Tab",    "K_TAB"          },
    { CXUI_KEY_Enter,       13,   "Enter",  "K_CR"           },
    { CXUI_KEY_PadEnter,    13,   "Enter",  "K_CR"           },
    { CXUI_KEY_Pause,       19,   "Pause",  "K_PAUSE"        },
    { CXUI_KEY_Delete,      127,  "Delete", "K_DEL"          },
    { CXUI_KEY_PadDecimal,  266,  "NP .",   "K_NP_DECIMAL"   },
    { CXUI_KEY_PadDivide,   267,  "NP /",   "K_NP_DIVIDE"    },
    { CXUI_KEY_PadMultiply, 268,  "NP *",   "K_NP_MULTIPLY"  },
    { CXUI_KEY_PadSubtract, 269,  "NP -",   "K_NP_SUBTRACT"  },
    { CXUI_KEY_PadAdd,      270,  "NP +",   "K_NP_ADD"       },
    { CXUI_KEY_Up,          273,  "Up",     "K_UP"           },
    { CXUI_KEY_Down,        274,  "Down",   "K_DOWN"         },
    { CXUI_KEY_Right,       275,  "Right",  "K_RIGHT"        },
    { CXUI_KEY_Left,        276,  "Left",   "K_LEFT"         },
    { CXUI_KEY_Insert,      277,  "Insert", "K_INS"          },
    { CXUI_KEY_Home,        278,  "Home",   "K_HOME"         },
    { CXUI_KEY_End,         279,  "End",    "K_END"          },
    { CXUI_KEY_PageUp,      280,  "PgUp",   "K_PGUP"         },
    { CXUI_KEY_PageDown,    281,  "PgDown", "K_PGDN"         },
    { CXUI_KEY_None,        '!',  "!",      "K_exclam"       },
    { CXUI_KEY_None,        '"',  "\"",     "K_quotedbl"     },
    { CXUI_KEY_None,        '#',  "#",      "K_numbersign"   },
    { CXUI_KEY_None,        '$',  "$",      "K_dollar"       },
    { CXUI_KEY_None,        '%',  "%",      "K_percent"      },
    { CXUI_KEY_None,        '&',  "&",      "K_ampersand"    },
    { CXUI_KEY_None,        '\'', "'",      "K_apostrophe"   },
    { CXUI_KEY_None,        '(',  "(",      "K_parentleft"   },
    { CXUI_KEY_None,        ')',  ")",      "K_parentright"  },
    { CXUI_KEY_None,        '*',  "*",      "K_asterisk"     },
    { CXUI_KEY_None,        '+',  "+",      "K_plus"         },
    { CXUI_KEY_None,        ',',  ",",      "K_comma"        },
    { CXUI_KEY_None,        '-',  "-",      "K_minus"        },
    { CXUI_KEY_None,        '.',  ".",      "K_period"       },
    { CXUI_KEY_None,        '/',  "/",      "K_slash"        },
    { CXUI_KEY_None,        ':',  ":",      "K_colon"        },
    { CXUI_KEY_None,        ';',  ";",      "K_semicolon"    },
    { CXUI_KEY_None,        '<',  "<",      "K_less"         },
    { CXUI_KEY_None,        '=',  "=",      "K_equal"        },
    { CXUI_KEY_None,        '>',  ">",      "K_greater"      },
    { CXUI_KEY_None,        '?',  "?",      "K_question"     },
    { CXUI_KEY_None,        '@',  "@",      "K_at"           },
    { CXUI_KEY_None,        '[',  "[",      "K_bracketleft"  },
    { CXUI_KEY_None,        '\\', "\\",     "K_backslash"    },
    { CXUI_KEY_None,        ']',  "]",      "K_bracketright" },
    { CXUI_KEY_None,        '^',  "^",      "K_circum"       },
    { CXUI_KEY_None,        '_',  "_",      "K_underscore"   },
    { CXUI_KEY_None,        '`',  "` (~)",  "K_grave"        },
    { CXUI_KEY_None,        '{',  "{",      "K_braceleft"    },
    { CXUI_KEY_None,        '|',  "|",      "K_bar"          },
    { CXUI_KEY_None,        '}',  "}",      "K_braceright"   },
    { CXUI_KEY_None,        '~',  "` (~)",  "K_tilde"        },
};
#define KEYMAP_SIZE (sizeof(keymap) / sizeof(keymap[0]))

int32 keymapFromEvent(const CxUiKeyEvent* ev)
{
    int32 ch = 0;
    if (keymapPunctuation(ev->scancode, &ch))
        return ch;

    if (ev->key >= CXUI_KEY_A && ev->key <= CXUI_KEY_Z)
        return 'a' + (ev->key - CXUI_KEY_A);
    if (ev->key >= CXUI_KEY_0 && ev->key <= CXUI_KEY_9)
        return '0' + (ev->key - CXUI_KEY_0);
    // to FTL these are the same as the others
    if (ev->key >= CXUI_KEY_Pad0 && ev->key <= CXUI_KEY_Pad9)
        return '0' + (ev->key - CXUI_KEY_Pad0);
    if (ev->key >= CXUI_KEY_F1 && ev->key <= CXUI_KEY_F15)
        return FTLKEY_F1 + (ev->key - CXUI_KEY_F1);

    if (ev->key != CXUI_KEY_None) {
        for (size_t i = 0; i < KEYMAP_SIZE; i++) {
            if (keymap[i].key == ev->key)
                return keymap[i].code;
        }
    }

    return 0;
}

static bool isLetter(int32 key)
{
    return key >= 'a' && key <= 'z';
}

static bool isDigit(int32 key)
{
    return key >= '0' && key <= '9';
}

static const KeyMapEnt* findCode(int32 key)
{
    for (size_t i = 0; i < KEYMAP_SIZE; i++) {
        if (keymap[i].code == key)
            return &keymap[i];
    }
    return NULL;
}

bool keymapDisplay(string* out, int32 key)
{
    const KeyMapEnt* ent = findCode(key);

    if (ent) {
        strCopy(out, (strref)ent->label);
    } else if (isLetter(key) || isDigit(key)) {
        char text[2] = { (char)(isLetter(key) ? key - 'a' + 'A' : key) };
        strCopy(out, (strref)text);
    } else if (key >= FTLKEY_F1 && key <= FTLKEY_F15) {
        strFormat(out, _S"F${int}", stvar(int32, key - FTLKEY_F1 + 1));
    } else {
        strClear(out);
        return false;
    }
    return true;
}

bool keymapName(string* out, int32 key)
{
    const KeyMapEnt* ent = findCode(key);

    if (ent) {
        strCopy(out, (strref)ent->name);
    } else if (isLetter(key) || isDigit(key)) {
        char text[4] = { 'K', '_', (char)key };
        strCopy(out, (strref)text);
    } else if (key >= FTLKEY_F1 && key <= FTLKEY_F15) {
        strFormat(out, _S"K_F${int}", stvar(int32, key - FTLKEY_F1 + 1));
    } else {
        strClear(out);
        return false;
    }
    return true;
}

int32 keymapParse(strref name)
{
    for (size_t i = 0; i < KEYMAP_SIZE; i++) {
        if (strEq(name, (strref)keymap[i].name))
            return keymap[i].code;
    }

    int32 ret     = 0;
    string expect = 0;
    // whatever has no entry is found by its name; an uppercase letter is the same key
    for (int32 key = '0'; ret == 0 && key <= FTLKEY_F15; key++) {
        if ((isLetter(key) || isDigit(key) || key >= FTLKEY_F1) && keymapName(&expect, key) &&
            strEqi(name, expect))
            ret = key;
    }
    strDestroy(&expect);
    return ret;
}
