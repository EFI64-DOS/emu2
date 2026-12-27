#pragma once
#include <stdint.h>

enum { JIT_MAX_BYTES = 18 };
typedef struct {
    uint32_t reg[4]; // EAX, ECX, EDX, EBX
    uint32_t remaining;
} JitState;

typedef struct {
    uint8_t size, wide, instructions, writesCarry;
    uint8_t guest[JIT_MAX_BYTES];
    uint8_t native[128];
} JitLoop;

void JitBegin(void);
void JitFinish(void);
const JitLoop *JitLookup(const uint8_t *code, unsigned size, int wide);
