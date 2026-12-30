#include "hook/module.h"

#include "hook/hook.h"
#include "loader/image.h"
#include "log/gamelog.h"

// Names of functions and variables. An executable has them besides what it exports, unless it was
// stripped.
static bool scanSymbols(ModuleInfo* mi, hashtable* funcs)
{
    ImageSection syms, strs;
    if (!imageSection(&syms, ".symtab") || !imageSection(&strs, ".strtab") || !syms.data ||
        !strs.data) {
        logStr(Info, _S"The executable has no names");
        return true;
    }

    const Elf64_Sym* s = (const Elf64_Sym*)syms.data;
    int count          = (int)(syms.size / sizeof(Elf64_Sym));
    for (int i = 0; i < count; i++) {
        int type = ELF64_ST_TYPE(s[i].st_info);
        if ((type != STT_FUNC && type != STT_OBJECT) || s[i].st_shndx == SHN_UNDEF ||
            s[i].st_name >= strs.size)
            continue;

        const char* name = (const char*)strs.data + s[i].st_name;
        // a file may have a function of its own by the same name
        if (ELF64_ST_BIND(s[i].st_info) == STB_LOCAL)
            htInsert(&mi->exporthash, strref, (strref)name, uintptr, s[i].st_value, HT_Ignore);
        else
            htInsert(&mi->exporthash, strref, (strref)name, uintptr, s[i].st_value);
        if (type == STT_FUNC)
            htInsert(funcs, uintptr, s[i].st_value, int32, 1);
    }

    foreach (hashtable, hti, *funcs) {
        saPush(&mi->funclist, uintptr, htiKey(uintptr, hti));
    }
    logFmt(Diag,
           _S"Found ${int} names, of ${int} functions",
           stvar(int32, htSize(mi->exporthash)),
           stvar(int32, htSize(*funcs)));
    return true;
}

// An executable that is always loaded at the same address has no list of the pointers in it. They
// are all aligned though.
static bool scanPointers(addr_t base, ModuleInfo* mi, hashtable funcs)
{
    ImageSection sec;
    const char* name;
    for (int i = 0; imageSectionAt(&sec, i, &name); i++) {
        if (!(sec.hdr->sh_flags & SHF_ALLOC) || (sec.hdr->sh_flags & SHF_EXECINSTR) ||
            (sec.hdr->sh_type != SHT_PROGBITS) || strncmp(name, ".eh_frame", 9) == 0 ||
            strncmp(name, ".got", 4) == 0 || strcmp(name, ".gcc_except_table") == 0)
            continue;

        addr_t end = sec.hdr->sh_addr + sec.hdr->sh_size;
        for (addr_t p = (sec.hdr->sh_addr + 7) & ~(addr_t)7; p + 8 <= end; p += 8) {
            addr_t val = *(addr_t*)p;
            if (htHasKey(funcs, uintptr, val)) {
                htInsert(&mi->relochash, uintptr, p, uintptr, val);
                addrListAddByPtr(&mi->ptrhash, val, p);
            }
        }
    }
    logFmt(Diag, _S"Found ${int} pointers to functions", stvar(int32, htSize(mi->relochash)));
    return true;
}

// Finds the calls and jumps to functions without disassembling the code. Something else that looks
// like one would also have to end up at the exact start of a function.
static bool scanCode(addr_t base, ModuleInfo* mi, hashtable funcs)
{
    SegInfo code;
    if (!getCodeSeg(base, &code))
        return false;

    int count = 0;
    for (const uint8_t* p = (const uint8_t*)code.start; (addr_t)p + 5 <= code.end; p++) {
        bool call = *p == 0xe8;
        bool jump = *p == 0xe9 || (p[0] >= 0x80 && p[0] <= 0x8f && (addr_t)p > code.start &&
                                   p[-1] == 0x0f);   // JMP and Jcc
        if (!call && !jump)
            continue;

        int32_t rel;
        memcpy(&rel, p + 1, sizeof(rel));
        addr_t dest = (addr_t)p + 5 + rel;
        if (dest < code.start || dest >= code.end || !htHasKey(funcs, uintptr, dest))
            continue;
        addrListAddByPtr(&mi->relcallhash, dest, (addr_t)p + 1);
        if (call)
            addrListAddByPtr(&mi->funccallhash, dest, (addr_t)p);
        count++;
    }
    logFmt(Diag, _S"Found ${int} calls and jumps to functions", stvar(int32, count));
    return true;
}

bool analyzeModule(addr_t base, ModuleInfo* mi)
{
    hashtable funcs;
    htInit(&funcs, uintptr, int32, 16384);

    logBatchBegin();
    logStr(Info, _S"Starting code analysis");
    bool ret = scanSymbols(mi, &funcs) && scanPointers(base, mi, funcs) &&
        scanCode(base, mi, funcs);
    if (ret)
        logStr(Info, _S"Code analysis complete");
    else
        logStr(Error, _S"Code analysis failed");
    logBatchEnd();

    htDestroy(&funcs);
    return ret;
}
