
#include <libraries/configregs.h>
#include <libraries/configvars.h>
#include <exec/lists.h>
#include <exec/nodes.h>
#include <exec/resident.h>

#include <common/compiler.h>

#include <proto/exec.h>
#include <proto/expansion.h>

extern const char deviceName[];
extern const char deviceIdString[];

struct PutCharData {
    int position;
    char buffer[256];
};

static void putch(REGARG(UBYTE data, "d0"), REGARG(struct PutCharData* chdata, "a3"))
{
    chdata->buffer[chdata->position++] = data;
    /*
        Emu68 prints the string up to its NUL. A full buffer is handed over one
        byte early and terminated, otherwise the output ran past the buffer into
        whatever followed it on the stack (garbage every 256 characters).
    */
    if (data == 0 || chdata->position == sizeof(chdata->buffer) - 1) {
        chdata->buffer[chdata->position] = 0;
        *(char**)0xbfff04 = chdata->buffer;
        chdata->position = 0;
    }

#if USE_RAWPUTCHAR
    asm volatile("move.l 4.w, a6; jsr -516(a6)"::"d"(data):"a6");
#endif
}

void kprintf(REGARG(const char * msg, "a0"), REGARG(void * args, "a1")) 
{
    struct ExecBase *SysBase = *(struct ExecBase **)4UL;
    struct PutCharData data;
    data.position = 0;
    RawDoFmt(msg, args, (APTR)putch, (APTR)&data);
}

#define bug(string, ...) \
    do { ULONG args[] = {0, __VA_ARGS__}; kprintf(string, &args[1]); } while(0)

struct Module {
    struct Node m_Node;
    struct Resident *m_Resident;
};

APTR Init(REGARG(struct ExecBase *SysBase, "a6"))
{
    struct DeviceTreeBase *DeviceTreeBase = NULL;
    struct ExpansionBase *ExpansionBase = NULL;
    struct EMMCBase *EMMCBase = NULL;
    struct CurrentBinding binding;
    APTR ConfigDev;
    APTR ROMBase;
    struct Module *m;
    APTR retVal;
    ULONG foundCount = 0;
    ULONG total_length = 0;

    struct List modules;

    bug("[Emu68] ROM Init\n");
    
    modules.lh_Head = (struct Node*)&modules.lh_Tail;
    modules.lh_Tail = NULL;
    modules.lh_TailPred = (struct Node*)&modules.lh_Head;

    ExpansionBase = (struct ExpansionBase *)OpenLibrary("expansion.library", 0);
    GetCurrentBinding(&binding, sizeof(binding));

    ConfigDev = binding.cb_ConfigDev;
    ROMBase = binding.cb_ConfigDev->cd_BoardAddr;

    total_length = *(ULONG*)((ULONG)ROMBase + 0x1000);

    /* Scan all Resident structures in this ROM */
    bug("[Emu68] Searching for modules in ROM at %08lx..%08lx\n", (LONG)ROMBase + 0x1000, (LONG)ROMBase + total_length + 0x1000);

    for (UBYTE *addr = ROMBase + 0x1004; addr <= (UBYTE*)(ROMBase + total_length + 0x1000); addr+=2)
    {
        // If matchword (ILLEGAL opcode) is at given address, assume a match
        if (*(UWORD*)addr == RTC_MATCHWORD)
        {
            // Resident structure has to point to itself, if not, it's not a resident
            struct Resident *r = (struct Resident *)addr;

            if (r->rt_MatchTag != r) {
                continue;
            }

            m = AllocMem(sizeof(struct Module), MEMF_CLEAR);
            m->m_Node.ln_Pri = r->rt_Pri;
            m->m_Node.ln_Name = r->rt_Name;
            m->m_Resident = r;
            Enqueue(&modules, &m->m_Node);
            bug("[Emu68]   found %s\n", (ULONG)m->m_Node.ln_Name);

            foundCount++;

            // if rt_EndSkip is larger than current pointer and it points within the rom, use it
            // to move forward to next module
            if ((r->rt_EndSkip > (APTR)r) && (r->rt_EndSkip < (APTR)(ROMBase + 0x800000)))
                addr = (UBYTE *)(r->rt_EndSkip - 2);
        }
    }

    bug("[Emu68] Search done. Found %ld modules\n", foundCount);

    retVal = ROMBase;

    /* 
        Memory is scanned and modules sorted by priority. Go through them and call InitResident on every 
        of them.
    */

    while((m = (struct Module *)RemHead(&modules)))
    {
        if (!InitResident(m->m_Resident, NULL)) retVal = NULL;
        FreeMem(m, sizeof(struct Module));
    }

    binding.cb_ConfigDev->cd_Flags &= ~CDF_CONFIGME;

    return retVal;
}
