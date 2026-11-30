#include "fig42.h"
#include <stdio.h>
#include <string.h>

static void txt_at(SDL_Renderer *ren, TTF_Font *f, const char *s, int x, int y, SDL_Color c) {
    if (!s || !s[0]) return;
    SDL_Surface *sf = TTF_RenderUTF8_Blended(f, s, c);
    if (!sf) return;
    SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, sf);
    SDL_RenderCopy(ren, tx, NULL, &(SDL_Rect){ x, y, sf->w, sf->h });
    SDL_DestroyTexture(tx); SDL_FreeSurface(sf);
}

static void txt_ctr(SDL_Renderer *ren, TTF_Font *f, const char *s, SDL_Rect r, SDL_Color c) {
    if (!s || !s[0]) return;
    SDL_Surface *sf = TTF_RenderUTF8_Blended(f, s, c);
    if (!sf) return;
    SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, sf);
    SDL_RenderCopy(ren, tx, NULL, &(SDL_Rect){ r.x + (r.w - sf->w) / 2, r.y + (r.h - sf->h) / 2, sf->w, sf->h });
    SDL_DestroyTexture(tx); SDL_FreeSurface(sf);
}

static void bin8(uint8_t v, char *out) {
    for (int i = 7; i >= 0; i--) out[7 - i] = ((v >> i) & 1) ? '1' : '0';
    out[8] = '\0';
}

static void draw_led(SDL_Renderer *ren, int cx, int cy, int r, bool on, SDL_Color on_c) {
    SDL_SetRenderDrawColor(ren, on ? on_c.r : 38, on ? on_c.g : 45, on ? on_c.b : 56, 255);
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) SDL_RenderDrawPoint(ren, cx + dx, cy + dy);
        }
    }
}

static void draw_hbus(SDL_Renderer *ren, TTF_Font *f, int x1, int x2, int y, const char *top_lbl, bool active, bool arr_l, bool arr_r) {
    SDL_Color col = active ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x1, y - 1, x2 - x1, active ? 3 : 2 });
    if (arr_l) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x1 + i, y - i, x1 + i, y + i);
    if (arr_r) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x2 - i, y - i, x2 - i, y + i);
    if (top_lbl && top_lbl[0]) txt_at(ren, f, top_lbl, x1 + 12, y - 20, active ? col : (SDL_Color){ 165, 180, 200, 255 });
}

static void draw_vbus(SDL_Renderer *ren, int x, int y1, int y2, bool active, bool arr_up, bool arr_dn) {
    SDL_Color col = active ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x - 1, y1, active ? 3 : 2, y2 - y1 });
    if (arr_up) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x - i, y1 + i, x + i, y1 + i);
    if (arr_dn) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x - i, y2 - i, x + i, y2 - i);
}

static void draw_fbox(SDL_Renderer *ren, TTF_Font *f1, TTF_Font *f2, SDL_Rect r, const char *t1, const char *t2, bool flash_on) {
    SDL_SetRenderDrawColor(ren, flash_on ? 58 : 22, flash_on ? 105 : 27, flash_on ? 72 : 36, 255);
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, flash_on ? 110 : 135, flash_on ? 255 : 150, flash_on ? 165 : 172, 255);
    SDL_RenderDrawRect(ren, &r);
    SDL_Color fg = flash_on ? (SDL_Color){ 160, 255, 195, 255 } : (SDL_Color){ 225, 232, 242, 255 };
    if (t2 && t2[0]) {
        txt_ctr(ren, f1, t1, (SDL_Rect){ r.x, r.y + 3, r.w, r.h / 2 - 3 }, fg);
        txt_ctr(ren, f2, t2, (SDL_Rect){ r.x, r.y + r.h / 2, r.w, r.h / 2 - 3 }, fg);
    } else txt_ctr(ren, f1, t1, r, fg);
}
static void draw_latch(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, SDL_Rect r,
                       const char *name, uint16_t val, int bits, bool strobe_hi, bool flash_on) {
    SDL_Color led_grn = { 80, 235, 140, 255 }, led_red = { 255, 70, 60, 255 };
    SDL_Color fg = flash_on ? (SDL_Color){ 170, 255, 200, 255 } : (SDL_Color){ 225, 232, 242, 255 };
    SDL_SetRenderDrawColor(ren, flash_on ? 58 : 22, flash_on ? 105 : 27, flash_on ? 72 : 36, 255);
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, strobe_hi ? 255 : 135, strobe_hi ? 90 : 150, strobe_hi ? 80 : 172, 255);
    SDL_RenderDrawRect(ren, &r);

    /* Dedicated Strobe Input Line (CLK) entering left side of latch */
    int sy = r.y + r.h / 2;
    SDL_SetRenderDrawColor(ren, strobe_hi ? 255 : 115, strobe_hi ? 70 : 130, strobe_hi ? 60 : 152, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ r.x - 16, sy - 1, 16, strobe_hi ? 3 : 2 });
    draw_led(ren, r.x - 18, sy, 4, strobe_hi, led_red);

    char lbl[48];
    if (bits == 16) snprintf(lbl, sizeof(lbl), "%s=%04XH", name, val);
    else snprintf(lbl, sizeof(lbl), "%s=%02XH", name, val & 0xFF);
    txt_at(ren, f_bd, lbl, r.x + 8, r.y + 4, fg);

    int sp = (bits == 16) ? 14 : 18;
    int lx0 = r.x + r.w - (bits - 1) * sp - 12;
    int ly = r.y + r.h - 11;
    for (int b = bits - 1; b >= 0; b--) {
        int lx = lx0 + (bits - 1 - b) * sp - ((bits == 16 && b < 8) ? 0 : (bits == 16 ? 6 : 0));
        draw_led(ren, lx, ly, 4, (val >> b) & 1, led_grn);
    }
}

static void draw_incoming_code(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, const CPU8080 *cpu) {
    SDL_Rect box = { 20, 560, 390, 178 };
    draw_fbox(ren, f_sm, NULL, box, "", NULL, false);
    txt_at(ren, f_bd, "INCOMING CODE (MNEMONIC + LABEL)", 30, 566, (SDL_Color){ 110, 200, 255, 255 });

    uint16_t addr = cpu->PC & MEM_MASK;
    for (int row = 0; row < 4; row++) {
        char raw[96], mnem[48] = "", line[96];
        format_mem_row(cpu, addr, raw, sizeof(raw));
        /* Extract Mnemonic (after byte column) and Label from line_comment */
        const char *p = (strlen(raw) > 15) ? raw + 15 : raw;
        snprintf(mnem, sizeof(mnem), "%.16s", p);
        for (int k = 15; k >= 0 && mnem[k] == ' '; k--) mnem[k] = '\0';
        const char *cmt = cpu->line_comment[addr];
        snprintf(line, sizeof(line), "%c%04X: %-12s %s", (row == 0) ? '>' : ' ', addr, mnem, cmt);
        SDL_Color c = (row == 0) ? (SDL_Color){ 110, 255, 165, 255 } : (SDL_Color){ 210, 220, 235, 255 };
        txt_at(ren, f_sm, line, 28, 594 + row * 34, c);
        uint8_t op = cpu->mem[addr];
        int len = (op == 0xC3 || op == 0xCD || op == 0x3A || op == 0x32 || op == 0x2A || op == 0x22 || (op & 0xCF) == 0x01) ? 3 :
                  (op == 0xDB || op == 0xD3 || op == 0xFE || op == 0xC6 || op == 0xD6 || (op & 0xC7) == 0x06) ? 2 : 1;
        addr = (addr + len) & MEM_MASK;
    }
}
void render_fig42(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, TTF_Font *f_lg,
                  const CPU8080 *cpu, bool strobe_beat, uint32_t flash_age_ms) {
    SDL_SetRenderDrawColor(ren, 14, 18, 24, 255);
    SDL_RenderClear(ren);
    const MicroStep *u = (cpu->ustep_idx < cpu->ustep_count) ? &cpu->usteps[cpu->ustep_idx] : NULL;
    uint16_t bm = u ? u->blocks : 0, sm = u ? u->strobes : 0, cm = cpu->changed_mask;
    bool flash = strobe_beat && (flash_age_ms < 240);
    char b_hi[9],b_lo[9],b_dat[9],lbl[64],lbl2[64];

    txt_at(ren, f_lg, "INTEL 8080 FUNCTIONAL BLOCK DIAGRAM (PAGE 4-2) - BUS SETUP & LATCH STROBE MONITOR", 24, 10, (SDL_Color){ 110, 200, 255, 255 });
    SDL_SetRenderDrawColor(ren, 90, 108, 132, 255);
    SDL_RenderDrawRect(ren, &(SDL_Rect){ 430, 42, 1465, 830 });

    /* Left Column: External EPROM, RAM, Incoming Code (Mnemonic + Label) & Hex I/O Latches */
    bool is_ep = (cpu->ADDR_LATCH < 0x0200) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));
    bool is_rm = (cpu->ADDR_LATCH >= 0x0200) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));
    snprintf(lbl, sizeof(lbl), "A=%04XH  D=%02XH", cpu->ADDR_LATCH, cpu->DATA_LATCH);
    draw_fbox(ren, f_bd, f_sm, (SDL_Rect){ 20, 64, 250, 96 }, "EPROM (0000H-01FFH)", is_ep ? lbl : "PROGRAM & VECTORS", is_ep && flash);
    draw_fbox(ren, f_bd, f_sm, (SDL_Rect){ 20, 174, 250, 96 }, "RAM (0200H-07FFH)", is_rm ? lbl : "VARS, COINS & STACK", is_rm && (sm & STB_WR) && flash);
    draw_incoming_code(ren, f_sm, f_bd, cpu);

    /* Lower-Left Input & Output Latches in Hex */
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 38, 756, 175, 58 }, "IN 00H", cpu->IN_PORT, 8, strobe_beat && (sm & STB_INP), (sm & STB_INP) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 235, 756, 175, 58 }, "OUT 00H", cpu->OUT_PORT, 8, strobe_beat && (sm & STB_OUT), (sm & STB_OUT) && flash);

    /* External Address & Data Single-Line Buses with Binary Above */
    bin8(cpu->ADDR_LATCH >> 8, b_hi); bin8(cpu->ADDR_LATCH & 0xFF, b_lo);
    snprintf(lbl, sizeof(lbl), "A15-A0: %s %s (%04XH)", b_hi, b_lo, cpu->ADDR_LATCH);
    draw_hbus(ren, f_sm, 270, 1310, 745, lbl, bm & BLK_ADDRBUF, true, false);
    draw_vbus(ren, 295, 112, 745, bm & BLK_ADDRBUF, true, false);
    bin8(cpu->DATA_LATCH, b_dat);
    snprintf(lbl, sizeof(lbl), "D7-D0: %s (%02XH)", b_dat, cpu->DATA_LATCH);
    draw_hbus(ren, f_sm, 270, 1590, 825, lbl, bm & BLK_DATABUF, true, true);
    draw_vbus(ren, 335, 135, 825, bm & BLK_DATABUF, true, true);

    /* 8-Bit Internal Data Bus Spine */
    bin8(u ? u->bus_val : 0, b_dat);
    if (u && u->bus_active) snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  %s  (%02XH)", b_dat, u->bus_val);
    else snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  00000000  (HI-Z)");
    draw_hbus(ren, f_bd, 465, 1790, 78, lbl, u && u->bus_active, true, true);
    /* Left Die Section: Accumulator, Acc Latch, Temp Reg, ALU, Flags, Decimal Adjust */
    draw_vbus(ren, 550, 78, 122, bm & BLK_ACC, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 480, 122, 210, 58 }, "ACC", cpu->A, 8, strobe_beat && (cm & BLK_ACC), (cm & BLK_ACC) && flash);
    draw_vbus(ren, 550, 180, 218, bm & BLK_ACC, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 480, 218, 165, 56 }, "ACT", cpu->A, 8, false, false);
    draw_vbus(ren, 735, 78, 218, bm & BLK_TMP, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 665, 218, 165, 56 }, "TMP", cpu->TMP, 8, strobe_beat && (cm & BLK_TMP), (cm & BLK_TMP) && flash);
    draw_vbus(ren, 550, 274, 340, bm & BLK_ALU, false, true);
    draw_vbus(ren, 735, 274, 340, bm & BLK_ALU, false, true);
    draw_fbox(ren, f_lg, f_sm, (SDL_Rect){ 495, 340, 290, 88 }, "ALU (8)", "ARITH / LOGIC / CMP", (bm & BLK_ALU) && flash);
    draw_vbus(ren, 452, 78, 384, bm & BLK_ALU, true, false);
    draw_hbus(ren, f_sm, 452, 495, 384, NULL, bm & BLK_ALU, true, false);
    draw_vbus(ren, 825, 78, 490, bm & BLK_FLAGS, true, true);
    snprintf(lbl2, sizeof(lbl2), "S=%d Z=%d AC=%d P=%d CY=%d", cpu->S, cpu->Z_FLAG, cpu->AC, cpu->P, cpu->CY);
    draw_fbox(ren, f_sm, f_bd, (SDL_Rect){ 615, 490, 225, 68 }, "FLAG FLIP-FLOPS (5)", lbl2, (cm & BLK_FLAGS) && flash);
    draw_hbus(ren, f_sm, 565, 615, 524, NULL, bm & BLK_FLAGS, true, true);
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 465, 490, 100, 68 }, "DECIMAL\nADJUST", NULL, false);

    /* Center Die Section: IR -> Instruction Decoder -> Timing & Control */
    draw_vbus(ren, 1030, 78, 122, bm & BLK_IR, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 895, 122, 285, 58 }, "IR", cpu->IR, 8, strobe_beat && (cm & BLK_IR), (cm & BLK_IR) && flash);
    draw_vbus(ren, 1030, 180, 218, bm & BLK_DECODER, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 880, 218, 300, 74 }, "INSTRUCTION DECODER", "& MACHINE CYCLE ENCODING", (bm & BLK_DECODER) && flash);
    draw_vbus(ren, 1030, 292, 336, true, false, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 880, 336, 300, 290 }, "TIMING & CONTROL", NULL, false);
    const char *sigs[] = { "SYNC", "DBIN", "WR'", "INTA", "INP", "OUT", "INTE", "HLT" };
    bool sact[] = { strobe_beat && (sm & STB_SYNC), strobe_beat && (sm & STB_DBIN), strobe_beat && (sm & STB_WR), strobe_beat && (sm & STB_INTA), strobe_beat && (sm & STB_INP), strobe_beat && (sm & STB_OUT), cpu->INTE, cpu->HLT };
    for (int i = 0; i < 8; i++) draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 900 + (i % 2) * 140, 396 + (i / 2) * 52, 124, 38 }, sigs[i], NULL, sact[i]);

    /* Right Die Section: MUX -> Register Array LED Latches -> Inc/Dec -> Buffers */
    bool reg_any = bm & (BLK_WZ | BLK_BC | BLK_DE | BLK_HL | BLK_SP | BLK_PC);
    draw_vbus(ren, 1510, 78, 114, reg_any, true, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1350, 114, 320, 36 }, "MULTIPLEXER (MUX)", NULL, false);
    draw_vbus(ren, 1510, 150, 174, reg_any, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 174, 190, 52 }, "W", cpu->W, 8, strobe_beat && (cm & BLK_WZ), (cm & BLK_WZ) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1525, 174, 190, 52 }, "Z", cpu->Z, 8, strobe_beat && (cm & BLK_WZ), (cm & BLK_WZ) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 232, 190, 52 }, "B", cpu->B, 8, strobe_beat && (cm & BLK_BC), (cm & BLK_BC) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1525, 232, 190, 52 }, "C", cpu->C, 8, strobe_beat && (cm & BLK_BC), (cm & BLK_BC) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 290, 190, 52 }, "D", cpu->D, 8, strobe_beat && (cm & BLK_DE), (cm & BLK_DE) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1525, 290, 190, 52 }, "E", cpu->E, 8, strobe_beat && (cm & BLK_DE), (cm & BLK_DE) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 348, 190, 52 }, "H", cpu->H, 8, strobe_beat && (cm & BLK_HL), (cm & BLK_HL) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1525, 348, 190, 52 }, "L", cpu->L, 8, strobe_beat && (cm & BLK_HL), (cm & BLK_HL) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 406, 400, 54 }, "SP", cpu->SP, 16, strobe_beat && (cm & BLK_SP), (cm & BLK_SP) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1315, 466, 400, 54 }, "PC", cpu->PC, 16, strobe_beat && ((cm & BLK_PC) || (sm & STB_PC_INC)), ((cm & BLK_PC) || (sm & STB_PC_INC)) && flash);
    draw_vbus(ren, 1510, 520, 548, bm & BLK_ADDRBUF, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 1315, 548, 400, 56 }, "INCREMENTER / DECREMENTER", "ADDRESS LATCH (16)", false);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1265, 650, 315, 62 }, "ADDR", cpu->ADDR_LATCH, 16, strobe_beat && (bm & BLK_ADDRBUF), (bm & BLK_ADDRBUF) && flash);
    draw_vbus(ren, 1790, 78, 650, bm & BLK_DATABUF, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1615, 650, 255, 62 }, "DATA", cpu->DATA_LATCH, 8, strobe_beat && (cm & BLK_DATABUF), (cm & BLK_DATABUF) && flash);

    /* Bottom Two-Beat Timing Banner */
    snprintf(lbl, sizeof(lbl), "%s  |  PHASE: %s", u ? u->cycle_tag : "READY", strobe_beat ? "[2/2] STROBE & LATCH CLOCK-IN" : "[1/2] DATA SETUP ON BUS");
    draw_fbox(ren, f_lg, f_bd, (SDL_Rect){ 20, 892, 1875, 92 }, lbl, u ? u->detail : "SPACE: Beat 1 (Bus Setup) -> Beat 2 (Strobe + Brief Flash)", false);
    SDL_RenderPresent(ren);
}
