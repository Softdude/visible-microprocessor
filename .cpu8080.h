~/visible-microprocessor/vis8080 &
#ifndef CPU8080_H
#define CPU8080_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define MEM_SIZE      256
#define ADDR_RST0     0x0000
#define ADDR_RST7     0x0038
#define ADDR_HANDLERS 0x0040
#define ADDR_MAIN     0x0080
#define ADDR_MINUTES  0x00C0
#define ADDR_HOURS    0x00C1
#define STACK_TOP     0x00F8

/* Active functional blocks from Intel 8080 Manual Fig. 4-2 */
enum {
    BLK_IR       = 1 << 0,  /* Instruction Register */
    BLK_DECODER  = 1 << 1,  /* Instruction Decoder & Machine Cycle Encoding */
    BLK_IBUS     = 1 << 2,  /* 8-Bit Internal Data Bus */
    BLK_ACC      = 1 << 3,  /* Accumulator & Temp Reg */
    BLK_ALU      = 1 << 4,  /* Arithmetic Logic Unit */
    BLK_FLAGS    = 1 << 5,  /* Flag Flip-Flops */
    BLK_REGS     = 1 << 6,  /* Register Array (B,C,D,E,H,L,SP,PC) */
    BLK_ADDRBUF  = 1 << 7,  /* Address Buffer */
    BLK_DATABUF  = 1 << 8,  /* Data Bus Buffer / Latch */
    BLK_TIMING   = 1 << 9   /* Timing & Control */
};

typedef struct {
    const char *cycle_tag;   /* e.g. "M1: OPCODE FETCH" */
    const char *detail;      /* Human-readable micro-step action */
    uint16_t active_blocks;  /* Bitmask of BLK_* highlights */
    uint8_t t_cycles;        /* T-states consumed in this machine cycle */
} MicroStep;

typedef struct {
    uint8_t A, B, C, D, E, H, L;
    uint8_t IR, TMP;
    uint16_t PC, SP, ADDR_LATCH;
    uint8_t DATA_LATCH;
    bool S, Z, AC, P, CY;
    bool INTE, INTR, HLT;
    uint64_t t_states;
    uint8_t mem[MEM_SIZE];

    /* Microcode / Machine-Cycle Stepper State */
    MicroStep usteps[6];
    int ustep_count;
    int ustep_idx;
    bool commit_pending;
} CPU8080;

void load_rtc_program(CPU8080 *cpu);
void step_micro(CPU8080 *cpu);
void step_instruction(CPU8080 *cpu);
int disassemble_8080(const uint8_t *mem, uint8_t addr, char *buf, size_t len);

#endif

