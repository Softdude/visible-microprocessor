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

static void draw_led(SDL_Renderer *ren, int cx, int cy, int r, bool on, SDL_Color oc) {
    SDL_SetRenderDrawColor(ren, on ? oc.r : 38, on ? oc.g : 45, on ? oc.b : 56, 255);
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++)
            if (dx * dx + dy * dy <= r * r) SDL_RenderDrawPoint(ren, cx + dx, cy + dy);
}

static void draw_hbus(SDL_Renderer *ren, TTF_Font *f, int x1, int x2, int y, const char *lbl, bool act, bool al, bool ar) {
    SDL_Color col = act ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x1, y - 1, x2 - x1 + 1, act ? 3 : 2 });
    if (al) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x1 + i, y - i, x1 + i, y + i);
    if (ar) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x2 - i, y - i, x2 - i, y + i);
    if (lbl && lbl[0]) txt_at(ren, f, lbl, x1 + 14, y - 20, act ? col : (SDL_Color){ 165, 180, 200, 255 });
}

static void draw_vbus(SDL_Renderer *ren, int x, int y1, int y2, bool act, bool au, bool ad) {
    SDL_Color col = act ? (SDL_Color){ 80, 235, 140, 255 } : (SDL_Color){ 115, 130, 152, 255 };
    SDL_SetRenderDrawColor(ren, col.r, col.g, col.b, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ x - 1, y1, act ? 3 : 2, y2 - y1 + 1 });
    if (au) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x - i, y1 + i, x + i, y1 + i);
    if (ad) for (int i = 0; i < 6; i++) SDL_RenderDrawLine(ren, x - i, y2 - i, x + i, y2 - i);
}

static void draw_fbox(SDL_Renderer *ren, TTF_Font *f1, TTF_Font *f2, SDL_Rect r, const char *t1, const char *t2, bool flash) {
    SDL_SetRenderDrawColor(ren, flash ? 58 : 22, flash ? 105 : 27, flash ? 72 : 36, 255);
    SDL_RenderFillRect(ren, &r);
    SDL_SetRenderDrawColor(ren, flash ? 110 : 135, flash ? 255 : 150, flash ? 165 : 172, 255);
    SDL_RenderDrawRect(ren, &r);
    SDL_Color fg = flash ? (SDL_Color){ 160, 255, 195, 255 } : (SDL_Color){ 225, 232, 242, 255 };
    if (t2 && t2[0]) {
        txt_ctr(ren, f1, t1, (SDL_Rect){ r.x, r.y + 4, r.w, r.h / 2 - 4 }, fg);
        txt_ctr(ren, f2, t2, (SDL_Rect){ r.x, r.y + r.h / 2, r.w, r.h / 2 - 4 }, fg);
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

    int sy = r.y + r.h / 2;
    SDL_SetRenderDrawColor(ren, strobe_hi ? 255 : 115, strobe_hi ? 70 : 130, strobe_hi ? 60 : 152, 255);
    SDL_RenderFillRect(ren, &(SDL_Rect){ r.x - 16, sy - 1, 16, strobe_hi ? 3 : 2 });
    draw_led(ren, r.x - 18, sy, 4, strobe_hi, led_red);

    char lbl[32];
    if (bits == 16) snprintf(lbl, sizeof(lbl), "%s=%04XH", name, val);
    else snprintf(lbl, sizeof(lbl), "%s=%02XH", name, val & 0xFF);
    txt_at(ren, f_bd, lbl, r.x + 8, r.y + 4, fg);

    int sp = (bits == 16) ? 14 : 18, lx0 = r.x + r.w - (bits - 1) * sp - 12, ly = r.y + r.h - 10;
    for (int b = bits - 1; b >= 0; b--) {
        int lx = lx0 + (bits - 1 - b) * sp - ((bits == 16 && b < 8) ? 0 : (bits == 16 ? 6 : 0));
        draw_led(ren, lx, ly, 4, (val >> b) & 1, led_grn);
    }
}

static void draw_eprom_and_ram(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, const CPU8080 *cpu, bool flash, uint16_t bm, uint16_t sm) {
    bool is_ep = (cpu->ADDR_LATCH < 0x8000) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));
    bool is_rm = (cpu->ADDR_LATCH >= 0x8000) && ((bm & BLK_ADDRBUF) || (bm & BLK_DATABUF));

    /* EPROM Block (0000H-7FFFH) showing incoming Mnemonic + Symbolic Variable/Label */
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 20, 62, 345, 224 }, "", NULL, is_ep && flash);
    txt_at(ren, f_bd, "EPROM (0000H-7FFFH) - CODE STREAM", 28, 68, (SDL_Color){ 110, 200, 255, 255 });
    uint16_t addr = cpu->PC;
    for (int row = 0; row < 5; row++) {
        char raw[80], mnem[24] = "", line[80];
        format_mem_row(cpu, addr, raw, sizeof(raw));
        const char *p = (strlen(raw) > 15) ? raw + 15 : raw;
        snprintf(mnem, sizeof(mnem), "%.14s", p);
        for (int k = 13; k >= 0 && mnem[k] == ' '; k--) mnem[k] = '\0';
        const char *txt = cpu->line_comment[addr][0] ? cpu->line_comment[addr] : mnem;
        snprintf(line, sizeof(line), "%c%04XH  %.18s", (row == 0) ? '>' : ' ', addr, txt);
        txt_at(ren, f_sm, line, 26, 98 + row * 36, (row == 0) ? (SDL_Color){ 110, 255, 165, 255 } : (SDL_Color){ 210, 220, 235, 255 });
        uint8_t op = cpu->mem[addr];
        int len = (op == 0xC3 || op == 0xCD || op == 0x3A || op == 0x32 || op == 0x2A || op == 0x22 || (op & 0xCF) == 0x01) ? 3 :
                  (op == 0xDB || op == 0xD3 || op == 0xFE || op == 0xC6 || op == 0xD6 || (op & 0xC7) == 0x06) ? 2 : 1;
        addr = (uint16_t)(addr + len);
    }

    /* RAM Block (8000H-FFFFH) showing Variable Name & Live Hex Value (No Notes) */
    draw_fbox(ren, f_sm, NULL, (SDL_Rect){ 20, 300, 345, 240 }, "", NULL, is_rm && (sm & STB_WR) && flash);
    txt_at(ren, f_bd, "RAM (8000H-FFFFH) - VARIABLES", 28, 306, (SDL_Color){ 110, 200, 255, 255 });
    const char *vnames[5] = { "minutes", "hours", "coins", "flavor", "change" };
    for (int i = 0; i < 5; i++) {
        uint16_t va = (uint16_t)(0x8000 + i);
        char vline[48];
        snprintf(vline, sizeof(vline), "%04XH  %-10s = %02XH", va, vnames[i], cpu->mem[va]);
        bool hit = (cpu->ADDR_LATCH == va) && is_rm;
        txt_at(ren, f_bd, vline, 30, 338 + i * 38, hit ? (SDL_Color){ 110, 255, 165, 255 } : (SDL_Color){ 225, 232, 242, 255 });
    }
}
void render_fig42(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, TTF_Font *f_lg,
                  const CPU8080 *cpu, bool strobe_beat, uint32_t flash_age_ms) {
    SDL_SetRenderDrawColor(ren, 14, 18, 24, 255); SDL_RenderClear(ren);
    const MicroStep *u = (cpu->ustep_idx < cpu->ustep_count) ? &cpu->usteps[cpu->ustep_idx] : NULL;
    uint16_t bm = u ? u->blocks : 0, sm = u ? u->strobes : 0, cm = cpu->changed_mask;
    bool flash = strobe_beat && (flash_age_ms < 240);
    char b_hi[16], b_lo[16], b_dat[16], lbl[64], lbl2[64];

    char rtc2[sizeof(void*)*4]; snprintf(rtc2, sizeof(rtc2), "RTC CLOCK: %02d:%02d", cpu->mem[0x8001], cpu->mem[0x8000]); txt_at(ren, f_lg, rtc2, 1650, 10, (SDL_Color){ 255, 195, 50, 255 });
    txt_at(ren, f_lg, "INTEL 8080 FUNCTIONAL BLOCK DIAGRAM (PAGE 4-2) - BUS SETUP & LATCH STROBE MONITOR", 24, 10, (SDL_Color){ 110, 200, 255, 255 });
    SDL_SetRenderDrawColor(ren, 90, 108, 132, 255);
    SDL_RenderDrawRect(ren, &(SDL_Rect){ 430, 42, 1465, 830 });

    /* Left Column: EPROM (Code + Mnemonic/Label) -> RAM (Variables + Hex) -> IN/OUT Hex Latches */
    draw_eprom_and_ram(ren, f_sm, f_bd, cpu, flash, bm, sm);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 38, 560, 152, 58 }, "IN 00H", cpu->IN_PORT, 8, strobe_beat && (sm & STB_INP), (sm & STB_INP) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 213, 560, 152, 58 }, "OUT 00H", cpu->OUT_PORT, 8, strobe_beat && (sm & STB_OUT), (sm & STB_OUT) && flash);

    /* Unbroken Orthogonal External Address (A15-A0) & Data (D7-D0) Buses */
    bin8(cpu->ADDR_LATCH >> 8, b_hi); bin8(cpu->ADDR_LATCH & 0xFF, b_lo);
    snprintf(lbl, sizeof(lbl), "A15-A0: %s %s (%04XH)", b_hi, b_lo, cpu->ADDR_LATCH);
    draw_hbus(ren, f_sm, 398, 1320, 765, lbl, bm & BLK_ADDRBUF, true, false);
    draw_vbus(ren, 398, 120, 765, bm & BLK_ADDRBUF, false, false);
    draw_hbus(ren, f_sm, 365, 398, 120, NULL, bm & BLK_ADDRBUF, true, false);
    draw_hbus(ren, f_sm, 365, 398, 360, NULL, bm & BLK_ADDRBUF, true, false);

    bin8(cpu->DATA_LATCH, b_dat);
    snprintf(lbl, sizeof(lbl), "D7-D0: %s (%02XH)", b_dat, cpu->DATA_LATCH);
    draw_hbus(ren, f_sm, 382, 1745, 835, lbl, bm & BLK_DATABUF, true, true);
    draw_vbus(ren, 382, 160, 835, bm & BLK_DATABUF, false, false);
    draw_hbus(ren, f_sm, 365, 382, 160, NULL, bm & BLK_DATABUF, true, true);
    draw_hbus(ren, f_sm, 365, 382, 410, NULL, bm & BLK_DATABUF, true, true);
    draw_hbus(ren, f_sm, 365, 382, 588, NULL, bm & BLK_DATABUF, true, true);

    /* 8-Bit Internal Data Bus Spine */
    bin8(u ? u->bus_val : 0, b_dat);
    if (u && u->bus_active) snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  %s  (%02XH)", b_dat, u->bus_val);
    else snprintf(lbl, sizeof(lbl), "8-BIT INTERNAL DATA BUS:  00000000  (HI-Z)");
    draw_hbus(ren, f_bd, 465, 1745, 78, lbl, u && u->bus_active, true, true);

    /* Left Die Section: Accumulator, Acc Latch, Temp Reg, ALU, Flags, Stacked DECIMAL / ADJUST */
    draw_vbus(ren, 550, 78, 122, bm & BLK_ACC, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 480, 122, 210, 56 }, "ACC", cpu->A, 8, strobe_beat && (cm & BLK_ACC), (cm & BLK_ACC) && flash);
    draw_vbus(ren, 550, 178, 214, bm & BLK_ACC, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 480, 214, 165, 54 }, "ACT", cpu->A, 8, false, false);
    draw_vbus(ren, 735, 78, 214, bm & BLK_TMP, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 665, 214, 165, 54 }, "TMP", cpu->TMP, 8, strobe_beat && (cm & BLK_TMP), (cm & BLK_TMP) && flash);
    draw_vbus(ren, 550, 268, 335, bm & BLK_ALU, false, true);
    draw_vbus(ren, 735, 268, 335, bm & BLK_ALU, false, true);
    draw_fbox(ren, f_lg, f_sm, (SDL_Rect){ 495, 335, 290, 88 }, "ALU (8)", "ARITH / LOGIC / CMP", (bm & BLK_ALU) && flash);
    draw_vbus(ren, 452, 78, 378, bm & BLK_ALU, true, false);
    draw_hbus(ren, f_sm, 452, 495, 378, NULL, bm & BLK_ALU, true, false);
    draw_vbus(ren, 825, 78, 485, bm & BLK_FLAGS, true, true);
    snprintf(lbl2, sizeof(lbl2), "S=%d Z=%d AC=%d P=%d CY=%d", cpu->S, cpu->Z_FLAG, cpu->AC, cpu->P, cpu->CY);
    draw_fbox(ren, f_sm, f_bd, (SDL_Rect){ 615, 485, 225, 68 }, "FLAG FLIP-FLOPS (5)", lbl2, (cm & BLK_FLAGS) && flash);
    draw_hbus(ren, f_sm, 565, 615, 518, NULL, bm & BLK_FLAGS, true, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 465, 485, 100, 68 }, "DECIMAL", "ADJUST", false);

    /* Center Die Section: IR -> Instruction Decoder -> Timing & Control */
    draw_vbus(ren, 1030, 78, 122, bm & BLK_IR, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 895, 122, 285, 56 }, "IR", cpu->IR, 8, strobe_beat && (cm & BLK_IR), (cm & BLK_IR) && flash);
    draw_vbus(ren, 1030, 178, 214, bm & BLK_DECODER, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 880, 214, 300, 72 }, "INSTRUCTION DECODER", "& MACHINE CYCLE ENCODING", (bm & BLK_DECODER) && flash);
    draw_vbus(ren, 1030, 286, 330, true, false, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 880, 330, 300, 290 }, "TIMING & CONTROL", NULL, false);
    const char *sigs[] = { "SYNC", "DBIN", "WR'", "INTA", "INP", "OUT", "INTE", "HLT" };
    bool sact[] = { strobe_beat && (sm & STB_SYNC), strobe_beat && (sm & STB_DBIN), strobe_beat && (sm & STB_WR), strobe_beat && (sm & STB_INTA), strobe_beat && (sm & STB_INP), strobe_beat && (sm & STB_OUT), cpu->INTE, cpu->HLT };
    for (int i = 0; i < 8; i++) draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 900 + (i % 2) * 140, 390 + (i / 2) * 52, 124, 38 }, sigs[i], NULL, sact[i]);

    /* Right Die Section: MUX -> Register Array -> Inc/Dec -> ADDR REG -> Level ADDRESS & DATA BUFFERS */
    bool reg_any = bm & (BLK_WZ | BLK_BC | BLK_DE | BLK_HL | BLK_SP | BLK_PC);
    draw_vbus(ren, 1480, 78, 110, reg_any, true, true);
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1320, 110, 320, 34 }, "MULTIPLEXER (MUX)", NULL, false);
    draw_vbus(ren, 1480, 144, 166, reg_any, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 166, 190, 50 }, "W", cpu->W, 8, strobe_beat && (cm & BLK_WZ), (cm & BLK_WZ) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1495, 166, 190, 50 }, "Z", cpu->Z, 8, strobe_beat && (cm & BLK_WZ), (cm & BLK_WZ) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 222, 190, 50 }, "B", cpu->B, 8, strobe_beat && (cm & BLK_BC), (cm & BLK_BC) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1495, 222, 190, 50 }, "C", cpu->C, 8, strobe_beat && (cm & BLK_BC), (cm & BLK_BC) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 278, 190, 50 }, "D", cpu->D, 8, strobe_beat && (cm & BLK_DE), (cm & BLK_DE) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1495, 278, 190, 50 }, "E", cpu->E, 8, strobe_beat && (cm & BLK_DE), (cm & BLK_DE) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 334, 190, 50 }, "H", cpu->H, 8, strobe_beat && (cm & BLK_HL), (cm & BLK_HL) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1495, 334, 190, 50 }, "L", cpu->L, 8, strobe_beat && (cm & BLK_HL), (cm & BLK_HL) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 390, 400, 52 }, "SP", cpu->SP, 16, strobe_beat && (cm & BLK_SP), (cm & BLK_SP) && flash);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 448, 400, 52 }, "PC", cpu->PC, 16, strobe_beat && ((cm & BLK_PC) || (sm & STB_PC_INC)), ((cm & BLK_PC) || (sm & STB_PC_INC)) && flash);
    draw_vbus(ren, 1480, 500, 524, bm & BLK_ADDRBUF, false, true);
    draw_fbox(ren, f_sm, f_sm, (SDL_Rect){ 1285, 524, 400, 50 }, "INCREMENTER / DECREMENTER", "ADDRESS LATCH (16)", false);
    draw_vbus(ren, 1480, 574, 598, bm & BLK_ADDRBUF, false, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1285, 598, 400, 56 }, "ADDR REG", cpu->ADDR_LATCH, 16, strobe_beat && (bm & BLK_ADDRBUF), (bm & BLK_ADDRBUF) && flash);
    draw_vbus(ren, 1480, 654, 735, bm & BLK_ADDRBUF, false, true);

    /* Level Bottom Buffers: ADDRESS BUFFER (16) & DATA BUF/LATCH (8) both at y=735, h=56 */
    draw_fbox(ren, f_bd, NULL, (SDL_Rect){ 1320, 735, 300, 56 }, "ADDRESS BUFFER (16)", NULL, (bm & BLK_ADDRBUF) && flash);
    draw_vbus(ren, 1745, 78, 735, bm & BLK_DATABUF, true, true);
    draw_latch(ren, f_sm, f_bd, (SDL_Rect){ 1655, 735, 225, 56 }, "DATA BUF", cpu->DATA_LATCH, 8, strobe_beat && (cm & BLK_DATABUF), (cm & BLK_DATABUF) && flash);
    draw_vbus(ren, 1745, 791, 835, bm & BLK_DATABUF, true, true);

    /* Bottom Two-Beat Timing Banner */
    snprintf(lbl, sizeof(lbl), "%s  |  PHASE: %s", u ? u->cycle_tag : "READY", strobe_beat ? "[2/2] STROBE & LATCH CLOCK-IN" : "[1/2] DATA SETUP ON BUS");
    draw_fbox(ren, f_lg, f_bd, (SDL_Rect){ 20, 892, 1875, 92 }, lbl, u ? u->detail : "SPACE: Beat 1 (Bus Setup) -> Beat 2 (Strobe + Brief Flash)", false);
    SDL_RenderPresent(ren);
}

