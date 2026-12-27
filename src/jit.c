// Register-only x86 loops. The kernel PE loader allocates executable pages.
// No guest addresses or pointers into a previous kernel are persisted.
#include "jit.h"
#include "fs.h"
#include <string.h>

enum { CAPACITY = 48, HOT = 64 };
static const CHAR8 path[] = "C:/EMU2.JIT";
static const char signature[8] = "E2JIT01";
typedef struct {
    char magic[8];
    uint32_t count;
    JitLoop loops[CAPACITY];
} Cache;
_Static_assert(sizeof(Cache) <= 8192, "Keep the cache within one ESP cluster");
_Static_assert(44 + 4 * (JIT_MAX_BYTES - 2) <= sizeof(((JitLoop *)0)->native),
               "Native code buffer too small");
_Static_assert(offsetof(JitState, remaining) == 16, "JIT register layout changed");
static Cache cache;
static unsigned loaded, reused, dirty, victim;
static struct Profile {
    const uint8_t *address;
    unsigned hits;
    const JitLoop *loop;
} profile[256];

// Windows x64 ABI: RCX = iteration budget, RDX = JitState.
// R8..R11 hold the four guest registers. Only accept fixed-length,
// register-only encodings. No guest branch displacement is emitted.
static int compile(JitLoop *out, const uint8_t *code, unsigned size, unsigned wide)
{
    if (size < 3 || size > JIT_MAX_BYTES || wide > 1 ||
        code[size-1] != (uint8_t)-size) return 0;
    unsigned branch = code[size-2];
    if (branch != 0x74 && branch != 0x75 && branch != 0xe2) return 0;
    memset(out, 0, sizeof *out);
    out->size = size;
    out->wide = wide;
    out->instructions = 1;
    memcpy(out->guest, code, size);
    uint8_t *p = out->native;
    for (unsigned r = 0; r < 4; r++) {
        *p++ = 0x44; *p++ = 0x8b; *p++ = 0x42 + 8*r; *p++ = 4*r;
    }
    uint8_t *top = p;
    // At most 16 instructions of four bytes each plus 44 fixed bytes.
    for (unsigned i = 0; i < size-2;) {
        unsigned op = code[i++];
        ++out->instructions;
        if (!wide) *p++ = 0x66;
        if ((op & 0xf4) == 0x40) { // INC/DEC AX..BX
            *p++ = 0x41; *p++ = 0xff; *p++ = 0xc0 | (op & 11);
        } else {
            switch (op) {
            case 0x01: case 0x03: // ADD
            case 0x09: case 0x0b: // OR
            case 0x21: case 0x23: // AND
            case 0x29: case 0x2b: // SUB
            case 0x31: case 0x33: // XOR
            case 0x39: case 0x3b: // CMP
                break;
            default: return 0;
            }
            if (i >= size-2 || (code[i] & 0xe4) != 0xc0) return 0;
            *p++ = 0x45; *p++ = op; *p++ = code[i++];
            out->writesCarry = 1;
        }
    }
    // Save arithmetic flags before decrementing guest CX for LOOP.
    if (branch == 0xe2) {
        *p++ = 0x9c; *p++ = 0x58; // pushfq; pop rax
        if (!wide) *p++ = 0x66;
        *p++ = 0x41; *p++ = 0xff; *p++ = 0xc9;
    }
    // LOOPE/LOOPNE decrements the host budget without changing FLAGS.
    *p++ = branch == 0x74 ? 0xe1 : 0xe0;
    *p = (uint8_t)(top - (p + 1));
    ++p;
    if (branch != 0xe2) {
        *p++ = 0x9c; *p++ = 0x58;
    }
    for (unsigned r = 0; r < 4; r++) {
        *p++ = 0x44; *p++ = 0x89; *p++ = 0x42 + 8*r; *p++ = 4*r;
    }
    *p++ = 0x89; *p++ = 0x4a; *p++ = 16; // mov [rdx+16],ecx
    *p = 0xc3;
    return 1;
}

static int validFile(const FsDirEntry *entry)
{
    char magic[8];
    return !entry->IsDirectory && !(entry->Attributes & 1) &&
           entry->FileSize == sizeof cache &&
           FsReadFile(entry, magic, sizeof magic) == sizeof magic &&
           !memcmp(magic, signature, sizeof magic);
}

void JitBegin(void)
{
    memset(profile, 0, sizeof profile);
    reused = 0;
    if (!cache.count) {
        FsDirEntry entry;
        // Validate in separate storage. Never run bytes read from disk.
        static Cache disk;
        if (FsFindPath(path, &entry) && validFile(&entry) &&
            FsReadFile(&entry, &disk, sizeof disk) == sizeof disk &&
            disk.count <= CAPACITY) {
            for (unsigned i = 0; i < disk.count; ++i) {
                const JitLoop *saved = &disk.loops[i];
                JitLoop *loop = &cache.loops[cache.count];
                if (compile(loop, saved->guest, saved->size, saved->wide) &&
                    !memcmp(loop, saved, sizeof *loop)) ++cache.count;
            }
        }
    }
    loaded = cache.count;
}

void JitFinish(void)
{
    if (dirty) {
        FsDirEntry entry;
        memcpy(cache.magic, signature, sizeof signature);
        if ((FsFindPath(path, &entry) ? validFile(&entry) :
             FsCreatePath(path, FALSE, &entry)) &&
            FsWriteFile(&entry, &cache, sizeof cache) && FsFlushWrites())
            dirty = 0;
    }
    if (reused || loaded != cache.count || dirty)
        FsSerialPrintf("JIT loaded=%u reused=%u total=%u unsaved=%u\n",
                       loaded, reused, cache.count, dirty);
}

static int match(const JitLoop *loop, const uint8_t *code, unsigned size, int wide)
{
    return loop->size == size && loop->wide == wide && !memcmp(loop->guest, code, size);
}

const JitLoop *JitLookup(const uint8_t *code, unsigned size, int wide)
{
    struct Profile *slot = &profile[((uintptr_t)code ^ ((uintptr_t)code >> 8)) & 255];
    if (slot->address != code) {
        *slot = (struct Profile){ .address = code };
    } else if (slot->loop) {
        if (match(slot->loop, code, size, wide)) return slot->loop;
        slot->loop = NULL;
        slot->hits = 0;
    }
    if (++slot->hits == 1) {
        for (unsigned i = 0; i < cache.count; ++i)
            if (match(&cache.loops[i], code, size, wide)) {
                if (i < loaded) ++reused;
                return slot->loop = &cache.loops[i];
            }
    }
    if (slot->hits != HOT) return NULL;
    JitLoop loop;
    if (!compile(&loop, code, size, wide)) return NULL;
    unsigned index = cache.count < CAPACITY ? cache.count++ : victim++ % CAPACITY;
    cache.loops[index] = loop;
    dirty = 1;
    return slot->loop = &cache.loops[index];
}
