#include "struct.h"
#include <cx/string.h>
#include "ftl/stdlib.h"

#ifdef WIN32

size_t basic_string_len(const basic_string* str)
{
    return str->len;
}

void basic_string_reset(basic_string* str)
{
    str->stackbuf[0] = 0;
    str->buf         = str->stackbuf;
    str->len         = 0;
}

void basic_string_set(basic_string* str, const char* src)
{
    int len = strlen(src);
    if (len < sizeof(str->stackbuf)) {
        strcpy(str->stackbuf, src);
        str->buf = str->stackbuf;
    } else {
        str->buf = ftl_malloc(len + 1);
        strcpy(str->buf, src);
        *(unsigned long*)str->stackbuf = len + 1;   // allocated capacity
    }

    str->len = len;
}

void basic_string_set_str(basic_string* str, strref src)
{
    int len = strLen(src);
    if (len < sizeof(str->stackbuf)) {
        strCopyOut(src, 0, str->stackbuf, sizeof(str->stackbuf));
        str->buf = str->stackbuf;
    } else {
        str->buf = ftl_malloc(len + 1);
        strCopyOut(src, 0, str->buf, len + 1);
        *(unsigned long*)str->stackbuf = len + 1;   // allocated capacity
    }

    str->len = len;
}

void basic_string_destroy(basic_string* str)
{
    if (str->buf != str->stackbuf)
        ftl_free(str->buf);
    str->stackbuf[0] = 0;
    str->buf = str->stackbuf;
    str->len = 0;
}

void basic_string_swap(basic_string* a, basic_string* b)
{
    basic_string tmp = *a;
    *a               = *b;
    *b               = tmp;

    // short ones are in the structure itself
    if (a->buf == b->stackbuf)
        a->buf = a->stackbuf;
    if (b->buf == a->stackbuf)
        b->buf = b->stackbuf;
}

#else

#include <cx/thread/atomic.h>
#include <stddef.h>

typedef struct StringRep {
    size_t len;
    size_t capacity;
    atomic(int32) sharers;   // owners besides the first
    int32 pad;
    char text[];
} StringRep;

#define TEXT_OFFSET offsetof(StringRep, text)

// Never freed, because it has so many owners
static struct {
    size_t len;
    size_t capacity;
    atomic(int32) sharers;
    int32 pad;
    char text[8];
} emptyRep = { .sharers = atomicInit(0x40000000) };

static StringRep* stringRep(const basic_string* str)
{
    return (StringRep*)(str->buf - TEXT_OFFSET);
}

size_t basic_string_len(const basic_string* str)
{
    return stringRep(str)->len;
}

void basic_string_reset(basic_string* str)
{
    str->buf = emptyRep.text;
}

static void allocString(basic_string* str, size_t len)
{
    StringRep* rep = ftl_malloc(TEXT_OFFSET + len + 1);
    rep->len       = len;
    rep->capacity  = len;
    atomicStore(int32, &rep->sharers, 0, Relaxed);
    str->buf      = rep->text;
    str->buf[len] = 0;
}

void basic_string_set(basic_string* str, const char* src)
{
    size_t len = strlen(src);
    allocString(str, len);
    memcpy(str->buf, src, len);
}

void basic_string_set_str(basic_string* str, strref src)
{
    uint32 len = strLen(src);
    allocString(str, len);
    strCopyOut(src, 0, str->buf, len + 1);
}

void basic_string_destroy(basic_string* str)
{
    StringRep* rep = stringRep(str);
    if (atomicFetchSub(int32, &rep->sharers, 1, AcqRel) <= 0)
        ftl_free(rep);
    basic_string_reset(str);
}

void basic_string_swap(basic_string* a, basic_string* b)
{
    basic_string tmp = *a;
    *a               = *b;
    *b               = tmp;
}

#endif
