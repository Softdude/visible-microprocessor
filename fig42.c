
#include "fig42.h"
#include <stdio.h>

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

static void draw_hbus(SDL_Renderer *ren, TTF_Font *f, int x1, int x2, int y, const char *top_lbl, bool active, bool arr_l, bool arr_r) {
    SDL_Color col = active ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x1, y - 1, x2 - x1, active ? 3 : 2 });
    if (arr_l) {
        for (int i = 0; i < 7; i++) SDL_RenderDrawLine(ren, x1 + i, y - i, x1 + i, y + i);
    }
    if (arr_r) {
        for (int i = 0; i < 7; i++) SDL_RenderDrawLine(ren, x2 - i, y - i, x2 - i, y + i);
    }
    if (top_lbl && top_lbl[0]) txt_at(ren, f, top_lbl, x1 + 14, y - 22, active ? col : (SDL_Color){ 165, 180, 200, 255 });
}

static void draw_vbus(SDL_Renderer *ren, int x, int y1, int y2, bool active, bool arr_up, bool arr_dn) {
    SDL_Color col = active ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x - 1, y1, active ? 3 : 2, y2 - y1 });
    if (arr_up) {
        for (int i = 0; i < 7; i++) SDL_RenderDrawLine(ren, x - i, y1 + i, x + i, y1 + i);
    }
    if (arr_dn) {
        for (int i = 0; i < 7; i++) SDL_RenderDrawLine(ren, x - i, y2 - i, x + i, y2 - i);
    }
}

static void draw_fbox(SDL_Renderer *ren, TTF_Font *f1, TTF_Font *f2, SDL_Rect r, const char *t1, const char *t2, bool active, bool changed) {
    SDL_Color bg = changed ? (SDL_Color){ 28, 72, 48, 255 } : (active ? (SDL_Color){ 68, 56, 22, 255 } : (SDL_Color){ 22, 27, 36, 255 });
    SDL_Color bd = changed ? (SDL_Color){ 85, 240, 145, 255 } : (active ? (SDL_Color){ 255, 200, 50, 255 } : (SDL_Color){ 135, 150, 172, 255 });
    SDL_Color fg = changed ? (SDL_Color){ 120, 255, 170, 255 } : (active ? (SDL_Color){ 255, 215, 80, 255 } : (SDL_Color){ 225, 232, 242, 255 });
    SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, bd.r, bd.g, bd.b, 255);
    SDL_RenderDrawRect(ren, &r);
    if (active || changed) SDL_RenderDrawRect(ren, &(SDL_Rect){ r.x + 1, r.y + 1, r.w - 2, r.h - 2 });
    if (t2 && t2[0]) {
        txt_ctr(ren, f1, t1, (SDL_Rect){ r.x, r.y + 4, r.w, r.h / 2 - 4 }, fg);
        txt_ctr(ren, f2, t2, (SDL_Rect){ r.x, r.y + r.h / 2, r.w, r.h / 2 - 4 }, fg);
    } else {
        txt_ctr(ren, f1, t1, r, fg);
    }
}
void render_fig42(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, TTF_Font *f_lg, const CPU8080 *cpu) {
    SDL_SetRenderDrawColor(ren, 14, 18, 24, 255);
    SDL_RenderClear(ren);

    const MicroStep *u = (cpu->ustep_idx < cpu->ustep_count) ? &cpu->usteps[cpu->ustep_idx] : NULL;
    uint16_t bm = u ? u->blocks : 0, sm = u ? u->strobes : 0, cm = cpu->changed_mask;
    char b_hi[9], b_lo[9], b_dat[9], lbl[80], lbl2[80];

    txt_at(ren, f_lg, "INTEL 8080 FUNCTIONAL BLOCK DIAGRAM (MANUAL PAGE 4-2) WITH EXTERNAL EPROM & RAM", 24, 10, (SDL_Color){ 110, 200, 255, 255 });

    /* Outer 8080 Chip Boundary (Right 3/4 of Screen) */
    SDL_SetRenderDrawColor(ren, 90, 108, 132, 255);
    SDL_RenderDrawRect(ren, &(SDL_Rect){ 430, 42, 1465, 830 });
    txt_at(ren, f_sm, "INTEL 8080 CPU", 442, 46, (SDL_Color){ 140, 160, 185, 255 });

    /* Far-Left External Memory Column: EPROM (0000H-01FFH) & RAM (0200H-07FFH) */
    bool is_eprom = (cpu->ADDR_LATCH < 0x0200) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));
    bool is_ram   = (cpu->ADDR_LATCH >= 0x0200) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));
    snprintf(lbl, sizeof(lbl), "ADDR=%04XH  DATA=%02XH", cpu->ADDR_LATCH, cpu->DATA_LATCH);
    draw_fbox(ren, f_bd, f_sm, (SDL_Rect){ 20, 150, 250, 130 }, "EPROM (0000H-01FFH)", is_eprom ? lbl : "PROGRAM & VECTORS", is_eprom, false);
    draw_fbox(ren, f_bd, f_sm, (SDL_Rect){ 20, 470, 250, 130 }, "RAM (0200H-07FFH)", is_ram ? lbl : "VARS, COINS & STACK", is_ram, is_ram && (sm & STB_WR));

    /* Single-Line External Address Bus (A15-A0) & External Data Bus (D7-D0) with Binary Above */
    bin8(cpu->ADDR_LATCH >> 8, b_hi); bin8(cpu->ADDR_LATCH & 0xFF, b_lo);
    snprintf(lbl, sizeof(lbl), "A15-A0: %s %s (%04XH)", b_hi, b_lo, cpu->ADDR_LATCH);
    draw_hbus(ren, f_sm, 270, 1310, 745, lbl, bm & BLK_ADDRBUF, true, false);
    draw_vbus(ren, 295, 215, 745, bm & BLK_ADDRBUF, true, false);

    bin8(cpu->DATA_LATCH, b_dat);
    snprintf(lbl, sizeof(lbl), "D7-D0: %s (%02XH)", b_dat, cpu->DATA_LATCH);
    draw_hbus(ren, f_sm, 270, 1590, 815, lbl, bm & BLK_DATABUF, true, true);
    draw_vbus(ren, 335, 250, 815, bm & BLK_DATABUF, true, true);

    /* Top Spine: 8-BIT INTERNAL DATA BUS with Live Binary Readout Above Line */
    bin8(u ? u->bus_val : 0, b_dat);
    if (u && u->bus_active) snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  %s  (%02XH)", b_dat, u->bus_val);
    else snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  00000000  (HI-Z)");
    draw_hbus(ren, f_bd, 465, 1790, 78, lbl, u && u->bus_active, true, true);
    /* Left Die Section (Page 4-2): Accumulator, Acc Latch, Temp Reg, ALU, Decimal Adjust, Flags */
    draw_vbus(ren, 540, 78, 125, bm & BLK_ACC, true, true);
    snprintf(lbl, sizeof(lbl), "ACCUMULATOR (8) = %02XH", cpu->A);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 465, 125, 225, 56 }, lbl, NULL, bm & BLK_ACC, cm & BLK_ACC);

    draw_vbus(ren, 540, 181, 222, bm & BLK_ACC, false, true);
    snprintf(lbl, sizeof(lbl), "ACC LATCH = %02XH", cpu->A);
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 465, 222, 165, 52 }, lbl, NULL, bm & BLK_ACC, false);

    draw_vbus(ren, 725, 78, 222, bm & BLK_TMP, false, true);
    snprintf(lbl, sizeof(lbl), "TEMP REG = %02XH", cpu->TMP);
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 645, 222, 165, 52 }, lbl, NULL, bm & BLK_TMP, cm & BLK_TMP);

    draw_vbus(ren, 540, 274, 345, bm & BLK_ALU, false, true);
    draw_vbus(ren, 725, 274, 345, bm & BLK_ALU, false, true);
    draw_fbox(ren, f_lg, f_sm, (SDL_Rect){ 485, 345, 290, 92 }, "ALU (8)", "ARITH / LOGIC / CMP", bm & BLK_ALU, false);

    /* ALU Feedback Arrow Left & Up into 8-Bit Internal Data Bus */
    draw_vbus(ren, 452, 78, 392, bm & BLK_ALU, true, false);
    draw_hbus(ren, f_sm, 452, 485, 392, NULL, bm & BLK_ALU, true, false);

    /* Flag Flip-Flops & Decimal Adjust (Page 4-2) */
    draw_vbus(ren, 815, 78, 495, bm & BLK_FLAGS, true, true);
    snprintf(lbl, sizeof(lbl), "FLAG FLIP-FLOPS (5)");
    snprintf(lbl2, sizeof(lbl2), "S=%d Z=%d AC=%d P=%d CY=%d", cpu->S, cpu->Z_FLAG, cpu->AC, cpu->P, cpu->CY);
    draw_fbox(ren, f_sm, f_bd, (SDL_Rect){ 615, 495, 225, 68 }, lbl, lbl2, bm & BLK_FLAGS, cm & BLK_FLAGS);
    draw_hbus(ren, f_sm, 565, 615, 528, NULL, bm & BLK_FLAGS, true, true);
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 465, 495, 100, 68 }, "DECIMAL\nADJUST", NULL, false, false);

    /* Center Die Section (Page 4-2): IR -> Instruction Decoder -> Timing & Control */
    draw_vbus(ren, 1030, 78, 125, bm & BLK_IR, false, true);
    snprintf(lbl, sizeof(lbl), "INSTRUCTION REG (8) = %02XH", cpu->IR);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 880, 125, 300, 56 }, lbl, NULL, bm & BLK_IR, cm & BLK_IR);

    draw_vbus(ren, 1030, 181, 222, bm & BLK_DECODER, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 880, 222, 300, 76 }, "INSTRUCTION DECODER", "& MACHINE CYCLE ENCODING", bm & BLK_DECODER, false);

    draw_vbus(ren, 1030, 298, 345, true, false, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 880, 345, 300, 285 }, "TIMING & CONTROL", NULL, false, false);

    /* Authentic Intel 8080 Control Signals & Strobes inside/along Timing & Control */
    const char *sigs[] = { "SYNC", "DBIN", "WR'", "INTA", "INP", "OUT", "INTE", "HLT" };
    bool sact[] = { sm & STB_SYNC, sm & STB_DBIN, sm & STB_WR, sm & STB_INTA, sm & STB_INP, sm & STB_OUT, cpu->INTE, cpu->HLT };
    for (int i = 0; i < 8; i++) {
        int sx = 900 + (i % 2) * 140, sy = 405 + (i / 2) * 52;
        draw_fbox(ren, f_bd, NULL, (SDL_Rect){ sx, sy, 124, 38 }, sigs[i], NULL, sact[i], false);
    }
    /* Right Die Section (Page 4-2): MUX -> Register Array -> Inc/Dec Latch -> Buffers */
    bool reg_any = bm & (BLK_WZ | BLK_BC | BLK_DE | BLK_HL | BLK_SP | BLK_PC);
    draw_vbus(ren, 1510, 78, 118, reg_any, true, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1350, 118, 320, 38 }, "MULTIPLEXER (MUX)", NULL, reg_any, false);
    draw_vbus(ren, 1510, 156, 182, reg_any, true, true);

    snprintf(lbl, sizeof(lbl), "W = %02XH", cpu->W); snprintf(lbl2, sizeof(lbl2), "Z = %02XH", cpu->Z);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 182, 195, 42 }, lbl, NULL, bm & BLK_WZ, cm & BLK_WZ);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1515, 182, 195, 42 }, lbl2, NULL, bm & BLK_WZ, cm & BLK_WZ);

    snprintf(lbl, sizeof(lbl), "B = %02XH", cpu->B); snprintf(lbl2, sizeof(lbl2), "C = %02XH", cpu->C);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 230, 195, 42 }, lbl, NULL, bm & BLK_BC, cm & BLK_BC);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1515, 230, 195, 42 }, lbl2, NULL, bm & BLK_BC, cm & BLK_BC);

    snprintf(lbl, sizeof(lbl), "D = %02XH", cpu->D); snprintf(lbl2, sizeof(lbl2), "E = %02XH", cpu->E);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 278, 195, 42 }, lbl, NULL, bm & BLK_DE, cm & BLK_DE);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1515, 278, 195, 42 }, lbl2, NULL, bm & BLK_DE, cm & BLK_DE);

    snprintf(lbl, sizeof(lbl), "H = %02XH", cpu->H); snprintf(lbl2, sizeof(lbl2), "L = %02XH", cpu->L);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 326, 195, 42 }, lbl, NULL, bm & BLK_HL, cm & BLK_HL);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1515, 326, 195, 42 }, lbl2, NULL, bm & BLK_HL, cm & BLK_HL);

    snprintf(lbl, sizeof(lbl), "STACK POINTER (16) = %04XH", cpu->SP);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 376, 400, 44 }, lbl, NULL, bm & BLK_SP, cm & BLK_SP);

    snprintf(lbl, sizeof(lbl), "PROGRAM COUNTER (16) = %04XH", cpu->PC);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 428, 400, 44 }, lbl, NULL, (bm & BLK_PC) || (sm & STB_PC_INC), cm & BLK_PC);

    /* Incrementer / Decrementer Address Latch & Feedback Loop (Page 4-2) */
    draw_vbus(ren, 1510, 472, 512, bm & BLK_ADDRBUF, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 1310, 512, 400, 62 }, "INCREMENTER / DECREMENTER", "ADDRESS LATCH (16)", (bm & BLK_ADDRBUF) || (sm & STB_PC_INC), false);
    draw_hbus(ren, f_sm, 1710, 1755, 542, NULL, sm & STB_PC_INC, false, true);
    draw_vbus(ren, 1755, 315, 542, sm & STB_PC_INC, true, false);
    draw_hbus(ren, f_sm, 1710, 1755, 315, NULL, sm & STB_PC_INC, true, false);

    /* Address Buffer (16) & Data Bus Buffer/Latch (8) along Bottom Edge */
    draw_vbus(ren, 1430, 574, 665, bm & BLK_ADDRBUF, false, true);
    snprintf(lbl, sizeof(lbl), "ADDR BUF (16) = %04XH", cpu->ADDR_LATCH);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1310, 665, 250, 88 }, lbl, NULL, bm & BLK_ADDRBUF, false);

    draw_vbus(ren, 1790, 78, 665, bm & BLK_DATABUF, true, true);
    snprintf(lbl, sizeof(lbl), "DATA BUF/LATCH = %02XH", cpu->DATA_LATCH);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1590, 665, 275, 88 }, lbl, NULL, bm & BLK_DATABUF, cm & BLK_DATABUF);

    /* Bottom Cycle & Bus Sequence Banner */
    const char *tag = u ? u->cycle_tag : "READY", *det = u ? u->detail : "Press SPACE to step or TAB to flip view";
    draw_fbox(ren, f_lg, f_bd, (SDL_Rect){ 20, 892, 1875, 92 }, tag, det, true, false);
    SDL_RenderPresent(ren);
}
