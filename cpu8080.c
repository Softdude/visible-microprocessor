#include "cpu8080.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool parity(uint8_t val) { int b = 0; for (int i = 0; i < 8; i++) if (val & (1 << i)) b++; return (b % 2) == 0; }
static void update_szp(CPU8080 *c, uint8_t v) { c->S = (v & 0x80) != 0; c->Z_FLAG = (v == 0); c->P = parity(v); }
static uint8_t pack_psw(const CPU8080 *c) { return 0x02 | (c->S?0x80:0) | (c->Z_FLAG?0x40:0) | (c->AC?0x10:0) | (c->P?0x04:0) | (c->CY?1:0); }
static void unpack_psw(CPU8080 *c, uint8_t f) { c->S=(f&0x80)!=0; c->Z_FLAG=(f&0x40)!=0; c->AC=(f&0x10)!=0; c->P=(f&0x04)!=0; c->CY=(f&1)!=0; }
static void push16(CPU8080 *c, uint16_t v) { c->SP=(c->SP-1)&MEM_MASK; c->mem[c->SP]=v>>8; c->SP=(c->SP-1)&MEM_MASK; c->mem[c->SP]=v&0xFF; }
static uint16_t pop16(CPU8080 *c) { uint16_t l=c->mem[c->SP]; c->SP=(c->SP+1)&MEM_MASK; uint16_t h=c->mem[c->SP]; c->SP=(c->SP+1)&MEM_MASK; return (h<<8)|l; }
bool load_program_file(CPU8080 *cpu, const char *filename) {
    memset(cpu, 0, sizeof(CPU8080));
    cpu->SP = 0x0000; cpu->PC = ADDR_RST0;
    FILE *fp = fopen(filename, "r");
    if (!fp) return false;
    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        char *cmt = strchr(line, ';'), saved[64] = {0};
        if (cmt) {
            char *c = cmt + 1; while (*c == ' ' || *c == '\t') c++;
            snprintf(saved, sizeof(saved), "%s", c);
            saved[strcspn(saved, "\r\n")] = '\0'; *cmt = '\0';
        }
        char *col = strchr(line, ':');
        if (!col) continue;
        *col = '\0';
        char *ap = col - 1; while (ap > line && isxdigit((unsigned char)*(ap-1))) ap--; uint16_t addr = (uint16_t)strtoul(ap, NULL, 16) & MEM_MASK;
        if (saved[0]) snprintf(cpu->line_comment[addr], 64, "%s", saved);
        for (char *tok = strtok(col + 1, " \t\r\n"); tok; tok = strtok(NULL, " \t\r\n")) {
            cpu->mem[addr & MEM_MASK] = (uint8_t)strtoul(tok, NULL, 16);
            addr = (addr + 1) & MEM_MASK;
        }
    }
    fclose(fp); return true;
}
void format_mem_row(const CPU8080 *cpu, uint16_t addr, char *buf, size_t len) {
    addr &= MEM_MASK;
    if (cpu->line_comment[addr][0]) { snprintf(buf, len, "%s", cpu->line_comment[addr]); return; }
    uint8_t op = cpu->mem[addr], d1 = cpu->mem[(addr + 1) & MEM_MASK], d2 = cpu->mem[(addr + 2) & MEM_MASK];
    uint16_t w = (uint16_t)d1 | ((uint16_t)d2 << 8);
    switch (op) {
        case 0x00: snprintf(buf, len, "NOP"); break;
        case 0x21: snprintf(buf, len, "LXI H, %04XH", w); break;
        case 0x23: snprintf(buf, len, "INX H"); break;
        case 0x31: snprintf(buf, len, "LXI SP, %04XH", w); break;
        case 0x32: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->A; cpu->mem[a] = cpu->A; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x3A: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->mem[a]; cpu->A = cpu->mem[a]; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ACC | BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x34: snprintf(buf, len, "INR M"); break;
        case 0x36: snprintf(buf, len, "MVI M, %02XH", d1); break;
        case 0x3E: snprintf(buf, len, "MVI A, %02XH", d1); break;
        case 0x47: snprintf(buf, len, "MOV B, A"); break;
        case 0x76: snprintf(buf, len, "HLT"); break;
        case 0x77: snprintf(buf, len, "MOV M, A"); break;
        case 0x78: snprintf(buf, len, "MOV A, B"); break;
        case 0x7E: snprintf(buf, len, "MOV A, M"); break;
        case 0xC1: snprintf(buf, len, "POP B"); break;
        case 0xC2: snprintf(buf, len, "JNZ %04XH", w); break;
        case 0xC3: snprintf(buf, len, "JMP %04XH", w); break;
        case 0xC5: snprintf(buf, len, "PUSH B"); break;
        case 0xC6: snprintf(buf, len, "ADI %02XH", d1); break;
        case 0xC9: snprintf(buf, len, "RET"); break;
        case 0xCA: snprintf(buf, len, "JZ %04XH", w); break;
        case 0xD3: snprintf(buf, len, "OUT %02XH", d1); break;
        case 0xD6: snprintf(buf, len, "SUI %02XH", d1); break;
        case 0xDA: snprintf(buf, len, "JC %04XH", w); break;
        case 0xDB: snprintf(buf, len, "IN %02XH", d1); break;
        case 0xE1: snprintf(buf, len, "POP H"); break;
        case 0xE5: snprintf(buf, len, "PUSH H"); break;
        case 0xE6: snprintf(buf, len, "ANI %02XH", d1); break;
        case 0xF1: snprintf(buf, len, "POP PSW"); break;
        case 0xF5: snprintf(buf, len, "PUSH PSW"); break;
        case 0xFB: snprintf(buf, len, "EI"); break;
        case 0xFE: snprintf(buf, len, "CPI %02XH", d1); break;
        default:   snprintf(buf, len, "DB %02XH", op); break;
    }
}
static void add_u(CPU8080 *cpu, const char *tag, const char *det, uint16_t blk, uint16_t stb, uint8_t bus, bool act, uint8_t tc) {
    if (cpu->ustep_count < 6) {
        cpu->usteps[cpu->ustep_count++] = (MicroStep){ tag, det, blk, stb, bus, act, tc };
    }
}

static void build_microsteps(CPU8080 *cpu) {
    cpu->ustep_count = 0;
    cpu->ustep_idx = 0;

    if (cpu->INTE && (cpu->pending_rst1 || cpu->pending_rst2)) {
        bool is_r1 = cpu->pending_rst1;
        uint8_t vec_op = is_r1 ? 0xCF : 0xD7; /* RST 1 = CFH (0008H), RST 2 = D7H (0010H) */
        add_u(cpu, is_r1 ? "M1: INTA (RST 1)" : "M1: INTA (RST 2)",
              is_r1 ? "Clock Tick -> Jam RST 1 (CFH) into IR" : "Coin Input -> Jam RST 2 (D7H) into IR",
              BLK_DATABUF | BLK_IBUS | BLK_IR | BLK_DECODER, STB_SYNC | STB_INTA, vec_op, true, 5);
        add_u(cpu, "M2/M3: PUSH PC", "SP-- -> AddrBuf; Push PC onto Stack",
              BLK_SP | BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS, STB_WR, cpu->PC & 0xFF, true, 6);
        return;
    }
    if (cpu->HLT) {
        add_u(cpu, "HALT STATE", "CPU Halted - Waiting for RST 1 or RST 2", 0, STB_SYNC, 0x00, false, 4);
        return;
    }

    uint8_t op = cpu->mem[cpu->PC & MEM_MASK];
    uint8_t d1 = cpu->mem[(cpu->PC + 1) & MEM_MASK];
    uint8_t d2 = cpu->mem[(cpu->PC + 2) & MEM_MASK];
    uint16_t hl = ((uint16_t)cpu->H << 8) | cpu->L;

    add_u(cpu, "M1: OPCODE FETCH", "PC -> AddrBuf; DBIN reads Mem[PC] -> IR",
          BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_IR | BLK_DECODER,
          STB_SYNC | STB_DBIN | STB_PC_INC, op, true, 4);

    switch (op) {
        case 0x21: case 0x31: case 0xC2: case 0xC3: case 0xCA: case 0xDA:
            add_u(cpu, "M2: READ LOW (Z)", "PC+1 -> AddrBuf; Low Byte -> WZ.Z",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_WZ, STB_DBIN | STB_PC_INC, d1, true, 3);
            add_u(cpu, "M3: READ HIGH (W)", "PC+2 -> AddrBuf; High Byte -> WZ.W -> Reg/PC",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_WZ | BLK_HL | BLK_SP, STB_DBIN | STB_PC_INC, d2, true, 3);
            break;
        case 0x32: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->A; cpu->mem[a] = cpu->A; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x3A: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->mem[a]; cpu->A = cpu->mem[a]; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ACC | BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x34:
            add_u(cpu, "M2: MEM READ (HL)", "HL -> AddrBuf; DBIN loads Mem[HL] -> TMP",
                  BLK_HL | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_TMP, STB_DBIN, cpu->mem[hl & MEM_MASK], true, 3);
            add_u(cpu, "M3: ALU INC & WR", "TMP+1 -> ALU -> Flags; WR' writes Mem[HL]",
                  BLK_TMP | BLK_ALU | BLK_FLAGS | BLK_IBUS | BLK_DATABUF | BLK_ADDRBUF, STB_ALU_BUS | STB_WR, (cpu->mem[hl & MEM_MASK] + 1) & 0xFF, true, 3);
            break;
        case 0x36: case 0x3E:
            add_u(cpu, "M2: READ IMM8", "PC+1 -> AddrBuf; DBIN reads Imm8 -> Bus",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_ACC, STB_DBIN | STB_PC_INC, d1, true, 3);
            break;
        case 0x77:
            add_u(cpu, "M2: MEM WRITE (HL)", "HL -> AddrBuf; ACC -> Bus -> Mem[HL]",
                  BLK_HL | BLK_ACC | BLK_IBUS | BLK_DATABUF | BLK_ADDRBUF, STB_WR, cpu->A, true, 3);
            break;
        case 0x7E:
            add_u(cpu, "M2: MEM READ (HL)", "HL -> AddrBuf; DBIN loads Mem[HL] -> ACC",
                  BLK_HL | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_ACC, STB_DBIN, cpu->mem[hl & MEM_MASK], true, 3);
            break;
        case 0xC6: case 0xD6: case 0xE6: case 0xFE:
            add_u(cpu, "M2: IMM8 -> TMP", "PC+1 -> AddrBuf; DBIN reads Imm8 -> TMP",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_TMP, STB_DBIN | STB_PC_INC, d1, true, 3);
            add_u(cpu, "EXEC: ALU OP", "ACC & TMP -> ALU -> Flags / ACC",
                  BLK_ACC | BLK_TMP | BLK_ALU | BLK_FLAGS | BLK_IBUS, STB_ALU_BUS, cpu->A, true, 2);
            break;
        case 0xD3:
            add_u(cpu, "M2: PORT ADDR", "PC+1 -> AddrBuf; Port 00H",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS, STB_DBIN | STB_PC_INC, d1, true, 3);
            add_u(cpu, "M3: OUT PORT", "ACC -> Data Bus -> OUT_PORT Latch",
                  BLK_ACC | BLK_IBUS | BLK_DATABUF | BLK_IOPORT, STB_OUT | STB_WR, cpu->A, true, 3);
            break;
        case 0xDB:
            add_u(cpu, "M2: PORT ADDR", "PC+1 -> AddrBuf; Port 00H",
                  BLK_PC | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS, STB_DBIN | STB_PC_INC, d1, true, 3);
            add_u(cpu, "M3: IN PORT", "IN_PORT -> Data Bus -> ACC",
                  BLK_IOPORT | BLK_DATABUF | BLK_IBUS | BLK_ACC, STB_INP | STB_DBIN, cpu->IN_PORT, true, 3);
            break;
        case 0xC5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "B"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "C"); case 0xE5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "H"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "L"); case 0xF5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "A"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "PSW");
            add_u(cpu, "M2/M3: PUSH REG", "SP-2 -> AddrBuf; WR' pushes Pair to Stack",
                  BLK_SP | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_ACC | BLK_BC | BLK_HL, STB_WR, cpu->A, true, 6);
            break;
        case 0xC1: case 0xC9: case 0xE1: case 0xF1:
            add_u(cpu, "M2/M3: POP REG", "SP -> AddrBuf; DBIN pops Stack -> Pair/PC",
                  BLK_SP | BLK_ADDRBUF | BLK_DATABUF | BLK_IBUS | BLK_PC | BLK_ACC | BLK_BC | BLK_HL, STB_DBIN, cpu->mem[cpu->SP & MEM_MASK], true, 6);
            break;
        default:
            add_u(cpu, "EXEC: INTERNAL", "Internal Register / Flag Update", BLK_DECODER | BLK_ACC | BLK_BC | BLK_HL, STB_SYNC, op, false, 1);
            break;
    }
}

static void execute_architectural_op(CPU8080 *cpu) {
    cpu->changed_mask = 0;

    if (cpu->INTE && (cpu->pending_rst1 || cpu->pending_rst2)) {
        bool is_r1 = cpu->pending_rst1;
        if (is_r1) cpu->pending_rst1 = false;
        else cpu->pending_rst2 = false;
        cpu->INTE = false; cpu->HLT = false;
        cpu->IR = is_r1 ? 0xCF : 0xD7;
        push16(cpu, cpu->PC);
        cpu->PC = is_r1 ? ADDR_RST1 : ADDR_RST2;
        cpu->changed_mask = BLK_IR | BLK_SP | BLK_PC;
        return;
    }
    if (cpu->HLT) return;

    uint8_t op = cpu->mem[cpu->PC & MEM_MASK];
    uint16_t hl = ((uint16_t)cpu->H << 8) | cpu->L;
    cpu->IR = op; cpu->ADDR_LATCH = cpu->PC; cpu->DATA_LATCH = op;
    cpu->PC = (cpu->PC + 1) & MEM_MASK;
    cpu->changed_mask = BLK_IR | BLK_PC;

    switch (op) {
        case 0x21: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->L = cpu->Z; cpu->H = cpu->W; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_WZ | BLK_HL; break;
        case 0x23: { uint16_t n = hl + 1; cpu->H = n >> 8; cpu->L = n & 0xFF; cpu->changed_mask |= BLK_HL; break; }
        case 0x31: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->SP = (((uint16_t)cpu->W << 8) | cpu->Z) & MEM_MASK; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_WZ | BLK_SP; break;
        case 0x32: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->A; cpu->mem[a] = cpu->A; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x3A: { uint16_t a = (uint16_t)cpu->mem[cpu->PC] | ((uint16_t)cpu->mem[(cpu->PC+1)&MEM_MASK]<<8); cpu->ADDR_LATCH = a; cpu->DATA_LATCH = cpu->mem[a]; cpu->A = cpu->mem[a]; cpu->PC = (cpu->PC + 2) & MEM_MASK; cpu->changed_mask |= BLK_ACC | BLK_ADDRBUF | BLK_DATABUF; break; }
        case 0x34: { uint8_t old = cpu->mem[hl & MEM_MASK], res = old + 1; cpu->TMP = old; cpu->ADDR_LATCH = hl; cpu->DATA_LATCH = res; cpu->mem[hl & MEM_MASK] = res; cpu->AC = ((old & 0x0F) + 1) > 0x0F; update_szp(cpu, res); cpu->changed_mask |= BLK_TMP | BLK_FLAGS | BLK_DATABUF; break; }
        case 0x36: cpu->TMP = cpu->mem[cpu->PC & MEM_MASK]; cpu->ADDR_LATCH = hl; cpu->DATA_LATCH = cpu->TMP; cpu->mem[hl & MEM_MASK] = cpu->TMP; cpu->PC = (cpu->PC + 1) & MEM_MASK; cpu->changed_mask |= BLK_TMP | BLK_DATABUF; break;
        case 0x3E: cpu->A = cpu->mem[cpu->PC & MEM_MASK]; cpu->DATA_LATCH = cpu->A; cpu->PC = (cpu->PC + 1) & MEM_MASK; cpu->changed_mask |= BLK_ACC; break;
        case 0x47: cpu->B = cpu->A; cpu->changed_mask |= BLK_BC; break;
        case 0x76: cpu->HLT = true; break;
        case 0x77: cpu->ADDR_LATCH = hl; cpu->DATA_LATCH = cpu->A; cpu->mem[hl & MEM_MASK] = cpu->A; cpu->changed_mask |= BLK_DATABUF; break;
        case 0x78: cpu->A = cpu->B; cpu->changed_mask |= BLK_ACC; break;
        case 0x7E: cpu->ADDR_LATCH = hl; cpu->A = cpu->mem[hl & MEM_MASK]; cpu->DATA_LATCH = cpu->A; cpu->changed_mask |= BLK_ACC; break;
        case 0xB7: update_szp(cpu, cpu->A); cpu->CY = false; cpu->AC = false; break;
        case 0xC1: { uint16_t v = pop16(cpu); cpu->C = v & 0xFF; cpu->B = v >> 8; cpu->changed_mask |= BLK_BC | BLK_SP; break; }
        case 0xC2: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->PC = (cpu->PC + 2) & MEM_MASK; if (!cpu->Z_FLAG) cpu->PC = (((uint16_t)cpu->W << 8) | cpu->Z) & MEM_MASK; cpu->changed_mask |= BLK_WZ; break;
        case 0xC3: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->PC = (((uint16_t)cpu->W << 8) | cpu->Z) & MEM_MASK; cpu->changed_mask |= BLK_WZ; break;
        case 0xC5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "B"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "C"); push16(cpu, ((uint16_t)cpu->B << 8) | cpu->C); cpu->changed_mask |= BLK_SP; break;
        case 0xC6: { uint8_t imm = cpu->mem[cpu->PC & MEM_MASK]; cpu->TMP = imm; cpu->PC = (cpu->PC + 1) & MEM_MASK; uint16_t s = cpu->A + imm; cpu->CY = s > 0xFF; cpu->AC = ((cpu->A & 0x0F) + (imm & 0x0F)) > 0x0F; cpu->A = s & 0xFF; update_szp(cpu, cpu->A); cpu->changed_mask |= BLK_ACC | BLK_TMP | BLK_FLAGS; break; }
        case 0xC9: cpu->PC = pop16(cpu) & MEM_MASK; cpu->changed_mask |= BLK_SP; break;
        case 0xCA: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->PC = (cpu->PC + 2) & MEM_MASK; if (cpu->Z_FLAG) cpu->PC = (((uint16_t)cpu->W << 8) | cpu->Z) & MEM_MASK; cpu->changed_mask |= BLK_WZ; break;
        case 0xD3: cpu->PC = (cpu->PC + 1) & MEM_MASK; cpu->OUT_PORT = cpu->A; cpu->DATA_LATCH = cpu->A; cpu->changed_mask |= BLK_IOPORT; break;
        case 0xD6: { uint8_t imm = cpu->mem[cpu->PC & MEM_MASK]; cpu->TMP = imm; cpu->PC = (cpu->PC + 1) & MEM_MASK; uint8_t res = cpu->A - imm; cpu->CY = cpu->A < imm; cpu->AC = (cpu->A & 0x0F) >= (imm & 0x0F); cpu->A = res; update_szp(cpu, res); cpu->changed_mask |= BLK_ACC | BLK_TMP | BLK_FLAGS; break; }
        case 0xDA: cpu->Z = cpu->mem[cpu->PC & MEM_MASK]; cpu->W = cpu->mem[(cpu->PC + 1) & MEM_MASK]; cpu->PC = (cpu->PC + 2) & MEM_MASK; if (cpu->CY) cpu->PC = (((uint16_t)cpu->W << 8) | cpu->Z) & MEM_MASK; cpu->changed_mask |= BLK_WZ; break;
        case 0xDB: cpu->PC = (cpu->PC + 1) & MEM_MASK; cpu->A = cpu->IN_PORT; cpu->DATA_LATCH = cpu->IN_PORT; cpu->IN_PORT = 0; cpu->changed_mask |= BLK_ACC | BLK_IOPORT; break;
        case 0xE1: { uint16_t v = pop16(cpu); cpu->L = v & 0xFF; cpu->H = v >> 8; cpu->changed_mask |= BLK_HL | BLK_SP; break; }
        case 0xE5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "H"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "L"); push16(cpu, hl); cpu->changed_mask |= BLK_SP; break;
        case 0xE6: { uint8_t imm = cpu->mem[cpu->PC & MEM_MASK]; cpu->TMP = imm; cpu->PC = (cpu->PC + 1) & MEM_MASK; cpu->A &= imm; cpu->CY = false; cpu->AC = true; update_szp(cpu, cpu->A); cpu->changed_mask |= BLK_ACC | BLK_TMP | BLK_FLAGS; break; }
        case 0xF1: { uint16_t v = pop16(cpu); unpack_psw(cpu, v & 0xFF); cpu->A = v >> 8; cpu->changed_mask |= BLK_ACC | BLK_FLAGS | BLK_SP; break; }
        case 0xF5: strcpy(cpu->stack_tag[(cpu->SP-1)&0xFFFF], "A"); strcpy(cpu->stack_tag[(cpu->SP-2)&0xFFFF], "PSW"); push16(cpu, ((uint16_t)cpu->A << 8) | pack_psw(cpu)); cpu->changed_mask |= BLK_SP; break;
        case 0xFB: cpu->INTE = true; break;
        case 0xFE: { uint8_t imm = cpu->mem[cpu->PC & MEM_MASK]; cpu->TMP = imm; cpu->PC = (cpu->PC + 1) & MEM_MASK; uint8_t res = cpu->A - imm; cpu->CY = cpu->A < imm; cpu->AC = (cpu->A & 0x0F) >= (imm & 0x0F); update_szp(cpu, res); cpu->changed_mask |= BLK_TMP | BLK_FLAGS; break; }
        default: break;
    }
}

void step_micro(CPU8080 *cpu) {
    if (cpu->ustep_count == 0 || cpu->ustep_idx >= cpu->ustep_count) build_microsteps(cpu);
    cpu->t_states += cpu->usteps[cpu->ustep_idx].t_cycles;
    cpu->ustep_idx++;
    if (cpu->ustep_idx >= cpu->ustep_count) execute_architectural_op(cpu);
}

void step_instruction(CPU8080 *cpu) {
    if (cpu->ustep_count == 0 || cpu->ustep_idx >= cpu->ustep_count) build_microsteps(cpu);
    while (cpu->ustep_idx < cpu->ustep_count) {
        cpu->t_states += cpu->usteps[cpu->ustep_idx].t_cycles;
        cpu->ustep_idx++;
    }
    execute_architectural_op(cpu);
}
