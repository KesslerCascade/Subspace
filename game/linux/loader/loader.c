#include "loader/loader.h"

#include <elf.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "loader/image.h"

#define PAGESIZE 4096

static const uint8_t* image;
static size_t imagesize;

bool imageOpen(void)
{
    if (image)
        return true;

    int fd = open("/proc/self/exe", O_RDONLY | O_CLOEXEC);
    if (fd == -1)
        return false;

    struct stat st;
    void* mem = MAP_FAILED;
    if (fstat(fd, &st) == 0 && st.st_size > sizeof(Elf64_Ehdr))
        mem = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (mem == MAP_FAILED)
        return false;

    const Elf64_Ehdr* hdr = mem;
    if (memcmp(hdr->e_ident, ELFMAG, SELFMAG) != 0 || hdr->e_ident[EI_CLASS] != ELFCLASS64 ||
        hdr->e_machine != EM_X86_64 || hdr->e_shentsize != sizeof(Elf64_Shdr) ||
        hdr->e_shoff > st.st_size ||
        hdr->e_shnum > (st.st_size - hdr->e_shoff) / sizeof(Elf64_Shdr) ||
        hdr->e_shstrndx >= hdr->e_shnum) {
        munmap(mem, st.st_size);
        return false;
    }

    image     = mem;
    imagesize = st.st_size;
    return true;
}

void imageClose(void)
{
    if (image)
        munmap((void*)image, imagesize);
    image = NULL;
}

bool imageIsOpen(void)
{
    return image != NULL;
}

bool imageSectionAt(ImageSection* out, int idx, const char** name)
{
    const Elf64_Ehdr* hdr = (const Elf64_Ehdr*)image;
    if (!image || idx >= hdr->e_shnum)
        return false;

    const Elf64_Shdr* sections = (const Elf64_Shdr*)(image + hdr->e_shoff);
    const Elf64_Shdr* s        = &sections[idx];
    bool infile = s->sh_type != SHT_NOBITS && s->sh_offset <= imagesize &&
        s->sh_size <= imagesize - s->sh_offset;

    out->hdr  = s;
    out->data = infile ? image + s->sh_offset : NULL;
    out->size = s->sh_size;
    *name     = (const char*)image + sections[hdr->e_shstrndx].sh_offset + s->sh_name;
    return true;
}

bool imageSection(ImageSection* out, const char* name)
{
    const char* sname;
    for (int i = 0; imageSectionAt(out, i, &sname); i++) {
        if (!strcmp(sname, name))
            return true;
    }
    return false;
}

// The program is already loaded, at the address it was linked for
addr_t loadProgram(strref filename)
{
    if (!imageOpen())
        return 0;

    const Elf64_Ehdr* hdr = (const Elf64_Ehdr*)image;
    if (hdr->e_type != ET_EXEC)
        return 0;

    const Elf64_Phdr* ph = (const Elf64_Phdr*)(image + hdr->e_phoff);
    for (int i = 0; i < hdr->e_phnum; i++) {
        if (ph[i].p_type == PT_LOAD && ph[i].p_offset == 0)
            return ph[i].p_vaddr;
    }
    return 0;
}

static bool getSegHelper(SegInfo* si, const char* first, const char* last)
{
    ImageSection s, e;
    if (!imageSection(&s, first) || !imageSection(&e, last))
        return false;
    si->start = s.hdr->sh_addr;
    si->end   = e.hdr->sh_addr + e.hdr->sh_size;
    si->size  = si->end - si->start;
    return true;
}

bool getCodeSeg(addr_t baseaddr, SegInfo* si)
{
    return getSegHelper(si, ".text", ".text");
}

bool getDataSeg(addr_t baseaddr, SegInfo* si)
{
    // this includes virtual tables, which are only written to by the dynamic linker
    return getSegHelper(si, ".data.rel.ro", ".data");
}

bool getRDataSeg(addr_t baseaddr, SegInfo* si)
{
    return getSegHelper(si, ".rodata", ".rodata");
}

static bool protect(SegInfo* si, int prot)
{
    addr_t start = si->start & ~(addr_t)(PAGESIZE - 1);
    return mprotect((void*)start, si->end - start, prot) == 0;
}

uintptr_t makeSegWritable(SegInfo* si)
{
    SegInfo code;
    int prot = PROT_READ;
    if (getCodeSeg(0, &code) && code.start == si->start)
        prot = PROT_READ | PROT_EXEC;

    // .rodata shares its first page with the code before it
    if (!protect(si, PROT_READ | PROT_WRITE | PROT_EXEC))
        return 0;
    return prot;
}

bool restoreSegAccess(SegInfo* si, uintptr_t origaccess)
{
    // The data has to stay writable, and the constants are in one segment with the code
    SegInfo data;
    if (getDataSeg(0, &data) && data.start == si->start)
        return protect(si, PROT_READ | PROT_WRITE);
    return protect(si, PROT_READ | PROT_EXEC);
}
