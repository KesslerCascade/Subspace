#include "hook/dwarf.h"

#include <cx/container.h>
#include <cx/string.h>
#include <cx/time.h>

#include "loader/image.h"
#include "log/gamelog.h"

// A reader for as much of DWARF 2 to 5 as it takes to find the members of classes. All of the
// information is in a tree of entries (DIEs) for each file that was compiled. An entry is a number
// that selects an abbreviation, which says what kind it is and what attributes it has, and then the
// values of the attributes.

enum {
    DW_TAG_array_type       = 0x01,
    DW_TAG_class_type       = 0x02,
    DW_TAG_member           = 0x0d,
    DW_TAG_structure_type   = 0x13,
    DW_TAG_typedef          = 0x16,
    DW_TAG_union_type       = 0x17,
    DW_TAG_inheritance      = 0x1c,
    DW_TAG_const_type       = 0x26,
    DW_TAG_volatile_type    = 0x35,
    DW_TAG_namespace        = 0x39,
    DW_TAG_compile_unit     = 0x11,
    DW_TAG_base_type        = 0x24,
    DW_TAG_pointer_type     = 0x0f,
    DW_TAG_enumeration_type = 0x04,
};

enum {
    DW_AT_sibling              = 0x01,
    DW_AT_name                 = 0x03,
    DW_AT_byte_size            = 0x0b,
    DW_AT_data_member_location = 0x38,
    DW_AT_declaration          = 0x3c,
    DW_AT_type                 = 0x49,
};

typedef struct Abbrev {
    uint32_t tag;
    bool children;
    const uint8_t* attrs;
} Abbrev;

typedef struct Unit {
    const uint8_t* start;   // of its header, which references in it are relative to
    const uint8_t* dies;
    const uint8_t* end;
    const uint8_t* abbrevs;
    int version;
    int addrsize;
    int offsize;   // 4 or 8
} Unit;

// The abbreviations of one unit, by number. They are numbered from 1 up.
typedef struct AbbrevTable {
    const uint8_t* src;
    Abbrev* a;
    uint32_t count, size;
} AbbrevTable;

typedef struct Die {
    const Unit* unit;
    uint32_t tag;   // 0 at the end of a list of children
    bool children;
    const uint8_t* next;      // whatever follows it, its first child if it has any
    const uint8_t* sibling;   // the entry after its children, if it says
    const char* name;
    const uint8_t* type;
    int64_t offset;   // in the class
    int64_t size;
    bool declaration;
} Die;

typedef struct Dwarf {
    bool init;
    bool ok;
    ImageSection info, abbrev, str, linestr;
    Unit* units;
    int nunits, unitsize;
    AbbrevTable table;
    hashtable classes;   // name to the address of its definition
} Dwarf;

static Dwarf dw;

static uint64_t uleb(const uint8_t** p)
{
    uint64_t ret = 0;
    int shift    = 0;
    uint8_t b;
    do {
        b = *(*p)++;
        if (shift < 64)
            ret |= (uint64_t)(b & 0x7f) << shift;
        shift += 7;
    } while (b & 0x80);
    return ret;
}

static int64_t sleb(const uint8_t** p)
{
    int64_t ret = 0;
    int shift   = 0;
    uint8_t b;
    do {
        b = *(*p)++;
        if (shift < 64)
            ret |= (int64_t)((uint64_t)(b & 0x7f) << shift);
        shift += 7;
    } while (b & 0x80);
    if (shift < 64 && (b & 0x40))
        ret |= -((int64_t)1 << shift);
    return ret;
}

static uint64_t fixed(const uint8_t** p, int size)
{
    uint64_t ret = 0;
    memcpy(&ret, *p, size);   // little endian
    *p += size;
    return ret;
}

typedef struct Value {
    uint64_t num;
    const char* str;
    const uint8_t* block;   // num bytes
} Value;

static const char* strAt(ImageSection* sec, uint64_t off)
{
    return sec->data && off < sec->size ? (const char*)sec->data + off : NULL;
}

// Reads or skips the value of an attribute. Returns false for a form that isn't known.
static bool readForm(const Unit* u, uint32_t form, int64_t implicit, const uint8_t** p, Value* v)
{
    *v = (Value) { 0 };
    switch (form) {
    case 0x01:   // addr
        v->num = fixed(p, u->addrsize);
        break;
    case 0x0b:   // data1
    case 0x0c:   // flag
    case 0x11:   // ref1
    case 0x25:   // strx1
    case 0x29:   // addrx1
        v->num = fixed(p, 1);
        break;
    case 0x05:   // data2
    case 0x12:   // ref2
    case 0x26:   // strx2
    case 0x2a:   // addrx2
        v->num = fixed(p, 2);
        break;
    case 0x27:   // strx3
    case 0x2b:   // addrx3
        v->num = fixed(p, 3);
        break;
    case 0x06:   // data4
    case 0x13:   // ref4
    case 0x28:   // strx4
    case 0x2c:   // addrx4
        v->num = fixed(p, 4);
        break;
    case 0x07:   // data8
    case 0x14:   // ref8
    case 0x20:   // ref_sig8
        v->num = fixed(p, 8);
        break;
    case 0x1e:   // data16
        *p += 16;
        break;
    case 0x0d:   // sdata
        v->num = (uint64_t)sleb(p);
        break;
    case 0x0f:   // udata
    case 0x15:   // ref_udata
    case 0x1a:   // strx
    case 0x1b:   // addrx
    case 0x22:   // loclistx
    case 0x23:   // rnglistx
        v->num = uleb(p);
        break;
    case 0x10:   // ref_addr
        v->num = fixed(p, u->version == 2 ? u->addrsize : u->offsize);
        break;
    case 0x17:   // sec_offset
        v->num = fixed(p, u->offsize);
        break;
    case 0x08:   // string
        v->str = (const char*)*p;
        *p += strlen(v->str) + 1;
        break;
    case 0x0e:   // strp
        v->str = strAt(&dw.str, fixed(p, u->offsize));
        break;
    case 0x1f:   // line_strp
        v->str = strAt(&dw.linestr, fixed(p, u->offsize));
        break;
    case 0x0a:   // block1
        v->num = fixed(p, 1);
        goto block;
    case 0x03:   // block2
        v->num = fixed(p, 2);
        goto block;
    case 0x04:   // block4
        v->num = fixed(p, 4);
        goto block;
    case 0x09:   // block
    case 0x18:   // exprloc
        v->num = uleb(p);
    block:
        v->block = *p;
        *p += v->num;
        break;
    case 0x19:   // flag_present
        v->num = 1;
        break;
    case 0x21:   // implicit_const
        v->num = (uint64_t)implicit;
        break;
    default:
        return false;
    }
    return true;
}

static bool loadAbbrevs(const Unit* u)
{
    AbbrevTable* t = &dw.table;
    if (t->src == u->abbrevs)
        return true;

    t->src           = u->abbrevs;
    t->count         = 0;
    const uint8_t* p = u->abbrevs;
    const uint8_t* e = dw.abbrev.data + dw.abbrev.size;
    uint32_t code;
    while (p < e && (code = (uint32_t)uleb(&p)) != 0) {
        if (code != t->count + 1)
            return false;
        if (t->count == t->size) {
            t->size = t->size ? t->size * 2 : 256;
            xaResize(&t->a, t->size * sizeof(Abbrev));
        }
        Abbrev* a   = &t->a[t->count++];
        a->tag      = (uint32_t)uleb(&p);
        a->children = *p++;
        a->attrs    = p;
        uint32_t at, form;
        do {
            at   = (uint32_t)uleb(&p);
            form = (uint32_t)uleb(&p);
            if (form == 0x21)
                sleb(&p);
        } while (at || form);
    }
    return true;
}

static bool readDie(const Unit* u, const uint8_t* p, Die* die)
{
    memset(die, 0, sizeof(*die));
    die->unit = u;
    if (p >= u->end || !loadAbbrevs(u))
        return false;

    uint32_t code = (uint32_t)uleb(&p);
    die->next     = p;
    if (code == 0)
        return true;
    if (code > dw.table.count)
        return false;

    const Abbrev* a  = &dw.table.a[code - 1];
    die->tag         = a->tag;
    die->children    = a->children;
    const uint8_t* q = a->attrs;
    for (;;) {
        uint32_t at      = (uint32_t)uleb(&q);
        uint32_t form    = (uint32_t)uleb(&q);
        int64_t implicit = form == 0x21 ? sleb(&q) : 0;
        if (!at && !form)
            break;

        if (form == 0x16)   // indirect
            form = (uint32_t)uleb(&p);
        Value v;
        if (!readForm(u, form, implicit, &p, &v))
            return false;

        const uint8_t* ref = form == 0x10 ? dw.info.data + v.num : u->start + v.num;
        switch (at) {
        case DW_AT_sibling:
            die->sibling = ref;
            break;
        case DW_AT_name:
            die->name = v.str;
            break;
        case DW_AT_byte_size:
            die->size = (int64_t)v.num;
            break;
        case DW_AT_type:
            die->type = ref;
            break;
        case DW_AT_declaration:
            die->declaration = v.num != 0;
            break;
        case DW_AT_data_member_location:
            if (v.block) {
                // DW_OP_plus_uconst; anything else is a virtual base class
                const uint8_t* b = v.block + 1;
                die->offset      = v.num > 1 && v.block[0] == 0x23 ? (int64_t)uleb(&b) : -1;
            } else {
                die->offset = (int64_t)v.num;
            }
            break;
        }
    }
    die->next = p;
    return true;
}

// Goes past all of the children of an entry
static const uint8_t* skipChildren(const Die* die)
{
    if (!die->children)
        return die->next;
    if (die->sibling)
        return die->sibling;

    const uint8_t* p = die->next;
    Die child;
    while (readDie(die->unit, p, &child)) {
        if (!child.tag)
            return child.next;
        p = skipChildren(&child);
        if (!p)
            return NULL;
    }
    return NULL;
}

static bool isClass(uint32_t tag)
{
    return tag == DW_TAG_class_type || tag == DW_TAG_structure_type || tag == DW_TAG_union_type;
}

// Adds the classes of one list of entries, which aren't in functions or in other classes
static const uint8_t* indexClasses(const Unit* u, const uint8_t* p)
{
    Die die;
    while (p && p < u->end && readDie(u, p, &die)) {
        if (!die.tag)
            return die.next;
        if (isClass(die.tag) && die.name && !die.declaration &&
            !htHasKey(dw.classes, strref, (strref)die.name)) {
            htInsert(&dw.classes, strref, (strref)die.name, uintptr, (uintptr)p);
        }
        p = die.tag == DW_TAG_namespace && die.children ? indexClasses(u, die.next) :
                                                          skipChildren(&die);
    }
    return NULL;
}

static bool readUnits(void)
{
    const uint8_t* p = dw.info.data;
    const uint8_t* e = p + dw.info.size;
    while (p + 12 < e) {
        Unit u       = { .start = p, .offsize = 4 };
        uint64_t len = fixed(&p, 4);
        if (len == 0xffffffff) {
            u.offsize = 8;
            len       = fixed(&p, 8);
        }
        if (len > e - p)
            return false;
        u.end     = p + len;
        u.version = (int)fixed(&p, 2);
        if (u.version < 2 || u.version > 5)
            return false;

        uint64_t abbrevs;
        int kind = 1;   // DW_UT_compile
        if (u.version == 5) {
            kind       = (int)fixed(&p, 1);
            u.addrsize = (int)fixed(&p, 1);
            abbrevs    = fixed(&p, u.offsize);
        } else {
            abbrevs    = fixed(&p, u.offsize);
            u.addrsize = (int)fixed(&p, 1);
        }
        u.dies = p;
        p      = u.end;
        if (kind != 1 || abbrevs >= dw.abbrev.size || u.addrsize > 8)
            continue;
        u.abbrevs = dw.abbrev.data + abbrevs;

        if (dw.nunits == dw.unitsize) {
            dw.unitsize = dw.unitsize ? dw.unitsize * 2 : 256;
            xaResize(&dw.units, dw.unitsize * sizeof(Unit));
        }
        dw.units[dw.nunits++] = u;
    }
    return dw.nunits > 0;
}

static bool dwarfInit(void)
{
    if (dw.init)
        return dw.ok;
    dw.init = true;

    if (!imageSection(&dw.info, ".debug_info") || !imageSection(&dw.abbrev, ".debug_abbrev") ||
        !dw.info.data || !dw.abbrev.data)
        return false;
    if (!imageSection(&dw.str, ".debug_str"))
        dw.str.data = NULL;
    if (!imageSection(&dw.linestr, ".debug_line_str"))
        dw.linestr.data = NULL;

    int64 start = clockTimer();
    htInit(&dw.classes, string, uintptr, 4096);
    dw.ok = readUnits();
    for (int i = 0; dw.ok && i < dw.nunits; i++) {
        Die cu;
        if (readDie(&dw.units[i], dw.units[i].dies, &cu) && cu.tag == DW_TAG_compile_unit &&
            cu.children)
            indexClasses(&dw.units[i], cu.next);
    }

    logFmt(Diag,
           _S"Found ${int} classes in the debugging information of ${int} files in ${int} ms",
           stvar(int32, htSize(dw.classes)),
           stvar(int32, dw.nunits),
           stvar(int32, (int32)timeToMsec(clockTimer() - start)));
    return dw.ok;
}

static bool readDieAt(const uint8_t* p, Die* die)
{
    int lo = 0, hi = dw.nunits - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (p < dw.units[mid].start)
            hi = mid - 1;
        else if (p >= dw.units[mid].end)
            lo = mid + 1;
        else
            return readDie(&dw.units[mid], p, die);
    }
    return false;
}

static bool findClass(const char* name, Die* die)
{
    uintptr p = 0;
    return htFind(dw.classes, strref, (strref)name, uintptr, &p) &&
        readDieAt((const uint8_t*)p, die);
}

// Follows names for a type to the type itself
static bool resolveType(const uint8_t* type, Die* die)
{
    while (type && readDieAt(type, die)) {
        if (die->tag != DW_TAG_typedef && die->tag != DW_TAG_const_type &&
            die->tag != DW_TAG_volatile_type)
            return !(isClass(die->tag) && die->declaration) ||
                (die->name && findClass(die->name, die));
        type = die->type;
    }
    return false;
}

static bool sameName(const char* name, const char* s, size_t len)
{
    return name && strlen(name) == len && !memcmp(name, s, len);
}

// Finds a member of a class or its base classes, and its type
static bool findMember(const Die* cls, const char* name, size_t len, uintptr_t* offset, Die* type)
{
    Die die;
    if (!cls->children)
        return false;
    for (const uint8_t* p = cls->next; p && readDie(cls->unit, p, &die) && die.tag;
         p                = skipChildren(&die)) {
        if (die.tag == DW_TAG_member && sameName(die.name, name, len)) {
            *offset += die.offset;
            if (!resolveType(die.type, type))
                memset(type, 0, sizeof(*type));
            return true;
        }
    }

    for (const uint8_t* p = cls->next; p && readDie(cls->unit, p, &die) && die.tag;
         p                = skipChildren(&die)) {
        Die base;
        uintptr_t off = 0;
        if (die.tag == DW_TAG_inheritance && die.offset >= 0 && resolveType(die.type, &base) &&
            findMember(&base, name, len, &off, type)) {
            *offset += die.offset + off;
            return true;
        }
    }
    return false;
}

bool dwarfMember(const char* classname, const char* member, uintptr_t* out)
{
    Die cls;
    uintptr_t offset = 0;
    if (!dwarfInit() || !findClass(classname, &cls))
        return false;

    while (*member) {
        size_t len = strcspn(member, ".[");
        Die type;
        if (!isClass(cls.tag) || !findMember(&cls, member, len, &offset, &type))
            return false;
        member += len;

        if (*member == '[') {
            char* end;
            unsigned long idx = strtoul(member + 1, &end, 10);
            Die elem;
            if (*end != ']' || type.tag != DW_TAG_array_type || !resolveType(type.type, &elem))
                return false;
            offset += idx * (elem.tag == DW_TAG_pointer_type && !elem.size ? 8 : elem.size);
            type   = elem;
            member = end + 1;
        }
        if (*member == '.')
            member++;
        cls = type;
    }
    *out = offset;
    return true;
}

void dwarfCleanup(void)
{
    if (!dw.init)
        return;
    htDestroy(&dw.classes);
    xaFree(dw.units);
    xaFree(dw.table.a);
    memset(&dw, 0, sizeof(dw));
}
