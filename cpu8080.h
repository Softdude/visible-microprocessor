#ifndef CPU8080_H
#define CPU8080_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define MEM_SIZE 65536
#define MEM_MASK 0xFFFF
#define ADDR_RST0     0x0000
#define ADDR_RST1     0x0008
#define ADDR_RST2     0x0010
#define ADDR_HANDLERS 0x0040
#define ADDR_MAIN     0x0100
#define ADDR_MINUTES 0x8000
#define ADDR_HOURS 0x8001
#define ADDR_COINS 0x8002
#define STACK_TOP 0xFFFF

/* Fig. 4-2 Internal Blocks & Register Highlights */
enum {
    BLK_IR      = 1 << 0,
    BLK_DECODER = 1 << 1,
    BLK_IBUS    = 1 << 2,
    BLK_ACC     = 1 << 3,
    BLK_TMP     = 1 << 4,
    BLK_ALU     = 1 << 5,
    BLK_FLAGS   = 1 << 6,
    BLK_WZ      = 1 << 7,
    BLK_BC      = 1 << 8,
    BLK_DE      = 1 << 9,
    BLK_HL      = 1 << 10,
    BLK_SP      = 1 << 11,
    BLK_PC      = 1 << 12,
    BLK_ADDRBUF = 1 << 13,
    BLK_DATABUF = 1 << 14,
    BLK_IOPORT  = 1 << 15
};

/* TTL Control Strobes */
enum {
    STB_SYNC    = 1 << 0,
    STB_DBIN    = 1 << 1,
    STB_WR      = 1 << 2,
    STB_INTA    = 1 << 3,
    STB_INP     = 1 << 4,
    STB_OUT     = 1 << 5,
    STB_ALU_BUS = 1 << 6,
    STB_PC_INC  = 1 << 7
};

typedef struct {
    const char *cycle_tag;
    const char *detail;
    uint16_t blocks;
    uint16_t strobes;
    uint8_t bus_val;
    bool bus_active;
    uint8_t t_cycles;
} MicroStep;

typedef struct {
    uint8_t A, B, C, D, E, H, L, W, Z, IR, TMP;
    uint16_t PC, SP, ADDR_LATCH;
    uint8_t DATA_LATCH;
    uint8_t IN_PORT, OUT_PORT;
    bool S, Z_FLAG, AC, P, CY;
    bool INTE, HLT;
    bool pending_rst1; /* Clock tick -> RST 1 (0008H) */
    bool pending_rst2; /* Input bit  -> RST 2 (0010H) */
    uint16_t changed_mask; /* Newly latched register highlight */
    uint64_t t_states;
    uint8_t mem[MEM_SIZE];
    char line_comment[MEM_SIZE][48]; char stack_tag[MEM_SIZE][8];
    MicroStep usteps[6];
    int ustep_count;
    int ustep_idx;
} CPU8080;

bool load_program_file(CPU8080 *cpu, const char *filename);
void step_micro(CPU8080 *cpu);
void step_instruction(CPU8080 *cpu);
void format_mem_row(const CPU8080 *cpu, uint16_t addr, char *buf, size_t len);

#endif
