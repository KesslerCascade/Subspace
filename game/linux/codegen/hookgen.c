#include <cx/utils/compare.h>

#include <string.h>

#include "codegen_private.h"
#include "ftl/struct.h"

// The generated functions all have the same frame:
//
//    rbp + 16 + n    arguments that came on the stack
//    rbp + 8         return address
//    rbp             saved rbp
//    rbp - 8 * n     the six integer registers, then the eight SSE registers, then what the original
//                    function returned
//    rsp + n         arguments on the stack of the functions called from here
//
// Every argument is loaded from the frame for each call, so nothing has to stay in a register.

#define NINT 6
#define NSSE 8

#define OFF_INT(n) (-8 * ((n) + 1))
#define OFF_SSE(n) (-8 * (NINT + (n) + 1))
#define OFF_RESULT (-8 * (NINT + NSSE + 1))

enum { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11 };
static const uint8_t intregs[NINT] = { RDI, RSI, RDX, RCX, R8, R9 };

typedef struct ArgLoc {
    int type;
    int off;   // from rbp
} ArgLoc;

typedef struct Code {
    uint8_t* start;
    uint8_t* p;
    int outsize;   // most stack space that any call needs
} Code;

static void emit(Code* c, const void* bytes, size_t n)
{
    memcpy(c->p, bytes, n);
    c->p += n;
}
#define EMIT(c, ...)                         \
    do {                                     \
        const uint8_t _b[] = { __VA_ARGS__ }; \
        emit(c, _b, sizeof(_b));             \
    } while (0)

static void emit32(Code* c, int32_t val)
{
    emit(c, &val, sizeof(val));
}

// mov between a 64-bit register and [rbp + off]
static void movFrame(Code* c, bool store, int reg, int off)
{
    EMIT(c, 0x48 | (reg >= R8 ? 4 : 0), store ? 0x89 : 0x8b, 0x85 | ((reg & 7) << 3));
    emit32(c, off);
}

// movsd between an SSE register and [rbp + off]
static void movsdFrame(Code* c, bool store, int reg, int off)
{
    EMIT(c, 0xf2, 0x0f, store ? 0x11 : 0x10, 0x85 | (reg << 3));
    emit32(c, off);
}

// mov [rsp + off], rax
static void pushOut(Code* c, int off)
{
    EMIT(c, 0x48, 0x89, 0x84, 0x24);
    emit32(c, off);
}

// eax tells a function with variable arguments how many SSE registers are used
static void callAddr(Code* c, addr_t addr)
{
    EMIT(c, 0x49, 0xbb);   // mov r11, addr
    emit(c, &addr, sizeof(addr));
    EMIT(c, 0xb8, NSSE, 0, 0, 0);       // mov eax, NSSE
    EMIT(c, 0x41, 0xff, 0xd3);   // call r11
}

static int argSize(int type)
{
    return type == ARG_DAMAGE ? (sizeof(Damage) + 7) & ~7 : 8;
}

// Where the arguments of a function are when it is called, by the order in which it takes them
static int locateArgs(const ArgLoc* order, int nargs, ArgLoc* out)
{
    int nint = 0, nsse = 0, stack = 16;
    for (int i = 0; i < nargs; i++) {
        out[i].type = order[i].type;
        if (order[i].type == ARG_FLOAT && nsse < NSSE) {
            out[i].off = OFF_SSE(nsse++);
        } else if (order[i].type != ARG_FLOAT && order[i].type != ARG_DAMAGE && nint < NINT) {
            out[i].off = OFF_INT(nint++);
        } else {
            out[i].off = stack;
            stack += argSize(order[i].type);
        }
    }
    return stack - 16;
}

// Emits a call with arguments that are in the frame
static void callWith(Code* c, addr_t addr, const ArgLoc* args, int nargs)
{
    int nint = 0, nsse = 0, stack = 0;
    for (int i = 0; i < nargs; i++) {
        if (args[i].type == ARG_FLOAT && nsse < NSSE) {
            movsdFrame(c, false, nsse++, args[i].off);
        } else if (args[i].type != ARG_FLOAT && args[i].type != ARG_DAMAGE && nint < NINT) {
            movFrame(c, false, intregs[nint++], args[i].off);
        } else {
            for (int j = 0; j < argSize(args[i].type); j += 8) {
                movFrame(c, false, RAX, args[i].off + j);
                pushOut(c, stack);
                stack += 8;
            }
        }
    }
    c->outsize = max(c->outsize, stack);
    callAddr(c, addr);
}

typedef struct FuncArgs {
    int nargs;
    ArgLoc ours[MAX_FUNC_ARGS + 1];     // as our code declares them
    ArgLoc theirs[MAX_FUNC_ARGS + 1];   // as FTL's function takes them
} FuncArgs;

// If fromftl is set, the locations are those of a call by FTL, otherwise by our code
static void initArgs(FuncArgs* fa, const FuncInfo* fi, bool fromftl)
{
    ArgLoc ours[MAX_FUNC_ARGS + 1] = { 0 }, theirs[MAX_FUNC_ARGS + 1] = { 0 };
    int pos[MAX_FUNC_ARGS + 1];   // of each of our arguments in theirs
    int ret = -1;

    memset(fa, 0, sizeof(*fa));
    while (fi->args[fa->nargs] != ARG_NONE) {
        if (fi->args[fa->nargs] == ARG_RET)
            ret = fa->nargs;
        fa->nargs++;
    }

    for (int i = 0; i < fa->nargs; i++) {
        pos[i]              = i == ret ? 0 : (i < ret ? i + 1 : i);
        ours[i].type        = fi->args[i];
        theirs[pos[i]].type = fi->args[i];
    }

    if (fromftl) {
        locateArgs(theirs, fa->nargs, fa->theirs);
        for (int i = 0; i < fa->nargs; i++) fa->ours[i] = fa->theirs[pos[i]];
    } else {
        locateArgs(ours, fa->nargs, fa->ours);
        for (int i = 0; i < fa->nargs; i++) fa->theirs[pos[i]] = fa->ours[i];
    }
}

static bool isReordered(const FuncInfo* fi)
{
    for (int i = 1; i < MAX_FUNC_ARGS && fi->args[0] && fi->args[i]; i++) {
        if (fi->args[i] == ARG_RET)
            return true;
    }
    return false;
}

static int32_t* begin(Code* c, int nargs)
{
    c->start = c->p = cgReserve(512 + nargs * 128);
    c->outsize      = 0;
    if (!c->p)
        return NULL;

    EMIT(c, 0x55);               // push rbp
    EMIT(c, 0x48, 0x89, 0xe5);   // mov rbp, rsp
    EMIT(c, 0x48, 0x81, 0xec);   // sub rsp, frame size
    int32_t* framesize = (int32_t*)c->p;
    emit32(c, 0);

    for (int i = 0; i < NINT; i++) movFrame(c, true, intregs[i], OFF_INT(i));
    for (int i = 0; i < NSSE; i++) movsdFrame(c, true, i, OFF_SSE(i));
    return framesize;
}

static void* finish(Code* c, int32_t* framesize)
{
    EMIT(c, 0xc9, 0xc3);   // leave; ret
    *framesize = (-OFF_RESULT + c->outsize + 15) & ~15;
    cgComplete(c->p - c->start);
    return c->start;
}

void* hookCreate(addr_t addr, const FuncInfo* fi, void* pre, void* post)
{
    Code c;
    FuncArgs fa;
    int32_t* skip = NULL;
    initArgs(&fa, fi, true);

    int32_t* framesize = begin(&c, fa.nargs * 3);
    if (!framesize)
        return NULL;

    if (pre) {
        callWith(&c, (addr_t)pre, fa.ours, fa.nargs);
        EMIT(&c, 0x89, 0xc0);   // mov eax, eax, which clears the rest of rax
        EMIT(&c, 0x85, 0xc0);   // test eax, eax
        EMIT(&c, 0x0f, 0x84);   // jz, past everything else
        skip = (int32_t*)c.p;
        emit32(&c, 0);
    }

    callWith(&c, addr, fa.theirs, fa.nargs);

    if (post) {
        ArgLoc args[MAX_FUNC_ARGS + 2];
        int n = 0;
        if (fi->rettype == RET_FLOAT) {
            movsdFrame(&c, true, 0, OFF_RESULT);
            args[n++] = (ArgLoc) { ARG_FLOAT, OFF_RESULT };
        } else if (fi->rettype != RET_VOID) {
            if (fi->rettype == RET_BOOL)
                EMIT(&c, 0x0f, 0xb6, 0xc0);   // movzx eax, al
            movFrame(&c, true, RAX, OFF_RESULT);
            args[n++] = (ArgLoc) { ARG_INT, OFF_RESULT };
        }
        for (int i = 0; i < fa.nargs; i++) args[n++] = fa.ours[i];
        callWith(&c, (addr_t)post, args, n);
    }

    if (skip) {
        *skip = (int32_t)(c.p - (uint8_t*)(skip + 1));
        // whoever calls a function that returns a structure expects its address back
        for (int i = 0; i < fa.nargs; i++) {
            if (fa.ours[i].type == ARG_RET)
                movFrame(&c, false, RAX, fa.ours[i].off);
        }
    }
    return finish(&c, framesize);
}

// Calls func with the arguments in the other order
static void* adapt(addr_t func, const FuncInfo* fi, bool fromftl)
{
    Code c;
    FuncArgs fa;
    initArgs(&fa, fi, fromftl);

    int32_t* framesize = begin(&c, fa.nargs);
    if (!framesize)
        return NULL;
    callWith(&c, func, fromftl ? fa.ours : fa.theirs, fa.nargs);
    return finish(&c, framesize);
}

void* replacementCreate(const FuncInfo* fi, void* replacement)
{
    if (isReordered(fi))
        return adapt((addr_t)replacement, fi, true);

    // FTL can't reach the replacement itself with a relative call
    Code c;
    c.start = c.p = cgReserve(16);
    if (!c.p)
        return NULL;
    EMIT(&c, 0x49, 0xbb);   // mov r11, replacement
    emit(&c, &replacement, sizeof(replacement));
    EMIT(&c, 0x41, 0xff, 0xe3);   // jmp r11
    cgComplete(c.p - c.start);
    return c.start;
}

void* wrapCreate(addr_t addr, const FuncInfo* fi)
{
    return addr && isReordered(fi) ? adapt(addr, fi, false) : (void*)addr;
}
