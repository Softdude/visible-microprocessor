#ifndef CPU8080_H
#define CPU8080_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#define MEM_SIZE      256
#define ADDR_MAIN     0x0000
#define ADDR_RST7     0x0038
#define ADDR_MINUTES  0x0080
#define ADDR_HOURS    0x0081
#define STACK_TOP     0x00F0

typedef struct {
    uint8_t A, B, C, D, E, H, L;
    uint16_t PC, SP;
    bool S, Z, AC, P, CY;
    bool INTE, INTR, HLT;
    uint64_t t_states;
    uint8_t mem[MEM_SIZE];
} CPU8080;

void load_rtc_program(CPU8080 *cpu);
void step_8080(CPU8080 *cpu);
int disassemble_8080(const uint8_t *mem, uint8_t addr, char *buf, size_t len);

#endif
#include <stdio.h>
#include <string.h>

static bool parity(uint8_t val) {
    int bits = 0;
    for (int i = 0; i < 8; i++) if (val & (1 << i)) bits++;
    return (bits % 2) == 0;
}

static void update_szp(CPU8080 *cpu, uint8_t val) {
    cpu->S = (val & 0x80) != 0;
    cpu->Z = (val == 0);
    cpu->P = parity(val);
}

static uint8_t pack_psw(const CPU8080 *cpu) {
    uint8_t f = 0x02;
    if (cpu->S)  f |= 0x80;
    if (cpu->Z)  f |= 0x40;
    if (cpu->AC) f |= 0x10;
    if (cpu->P)  f |= 0x04;
    if (cpu->CY) f |= 0x01;
    return f;
}

static void unpack_psw(CPU8080 *cpu, uint8_t f) {
    cpu->S  = (f & 0x80) != 0;
    cpu->Z  = (f & 0x40) != 0;
    cpu->AC = (f & 0x10) != 0;
    cpu->P  = (f & 0x04) != 0;
    cpu->CY = (f & 0x01) != 0;
}

static void push16(CPU8080 *cpu, uint16_t val) {
    cpu->SP = (cpu->SP - 1) & 0xFF;
    cpu->mem[cpu->SP] = (val >> 8) & 0xFF;
    cpu->SP = (cpu->SP - 1) & 0xFF;
    cpu->mem[cpu->SP] = val & 0xFF;
}

static uint16_t pop16(CPU8080 *cpu) {
    uint16_t lo = cpu->mem[cpu->SP];
    cpu->SP = (cpu->SP + 1) & 0xFF;
    uint16_t hi = cpu->mem[cpu->SP];
    cpu->SP = (cpu->SP + 1) & 0xFF;
    return (hi << 8) | lo;
}

void load_rtc_program(CPU8080 *cpu) {
    memset(cpu, 0, sizeof(CPU8080));
    cpu->SP = STACK_TOP;
    cpu->PC = ADDR_MAIN;
    cpu->mem[ADDR_MINUTES] = 58;
    cpu->mem[ADDR_HOURS]   = 11;

    uint8_t p = ADDR_MAIN;
    cpu->mem[p++] = 0x31; cpu->mem[p++] = STACK_TOP; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0xFB;
    cpu->mem[p++] = 0x76;
    cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0xC3; cpu->mem[p++] = 0x03; cpu->mem[p++] = 0x00;

    p = ADDR_RST7;
    cpu->mem[p++] = 0xF5;
    cpu->mem[p++] = 0xE5;
    cpu->mem[p++] = 0x21; cpu->mem[p++] = ADDR_MINUTES; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0x34;
    cpu->mem[p++] = 0x7E;
    cpu->mem[p++] = 0xFE; cpu->mem[p++] = 0x3C;
    cpu->mem[p++] = 0xC2; cpu->mem[p++] = 0x52; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0x36; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0x23;
    cpu->mem[p++] = 0x34;
    cpu->mem[p++] = 0x7E;
    cpu->mem[p++] = 0xFE; cpu->mem[p++] = 0x18;
    cpu->mem[p++] = 0xC2; cpu->mem[p++] = 0x52; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0x36; cpu->mem[p++] = 0x00;
    cpu->mem[p++] = 0xE1;
    cpu->mem[p++] = 0xF1;
    cpu->mem[p++] = 0xFB;
    cpu->mem[p++] = 0xC9;
}

int disassemble_8080(const uint8_t *mem, uint8_t addr, char *buf, size_t len) {
    uint8_t op = mem[addr];
    uint8_t d1 = mem[(addr + 1) & 0xFF];
    uint8_t d2 = mem[(addr + 2) & 0xFF];
    uint16_t w = (uint16_t)d1 | ((uint16_t)d2 << 8);

    switch (op) {
        case 0x00: snprintf(buf, len, "NOP"); return 1;
        case 0x21: snprintf(buf, len, "LXI H, %04XH", w); return 3;
        case 0x23: snprintf(buf, len, "INX H"); return 1;
        case 0x31: snprintf(buf, len, "LXI SP, %04XH", w); return 3;
        case 0x34: snprintf(buf, len, "INR M"); return 1;
        case 0x36: snprintf(buf, len, "MVI M, %02XH", d1); return 2;
        case 0x76: snprintf(buf, len, "HLT"); return 1;
        case 0x7E: snprintf(buf, len, "MOV A, M"); return 1;
        case 0xC2: snprintf(buf, len, "JNZ %04XH", w); return 3;
        case 0xC3: snprintf(buf, len, "JMP %04XH", w); return 3;
        case 0xC9: snprintf(buf, len, "RET"); return 1;
        case 0xE1: snprintf(buf, len, "POP H"); return 1;
        case 0xE5: snprintf(buf, len, "PUSH H"); return 1;
        case 0xF1: snprintf(buf, len, "POP PSW"); return 1;
        case 0xF3: snprintf(buf, len, "DI"); return 1;
        case 0xF5: snprintf(buf, len, "PUSH PSW"); return 1;
        case 0xFB: snprintf(buf, len, "EI"); return 1;
        case 0xFE: snprintf(buf, len, "CPI %02XH", d1); return 2;
        default:   snprintf(buf, len, "DB %02XH", op); return 1;
    }
}

void step_8080(CPU8080 *cpu) {
    if (cpu->INTR && cpu->INTE) {
        cpu->INTR = false; cpu->INTE = false; cpu->HLT = false;
        push16(cpu, cpu->PC); cpu->PC = ADDR_RST7; cpu->t_states += 11;
        return;
    }
    if (cpu->HLT) { cpu->t_states += 4; return; }

    uint8_t op = cpu->mem[cpu->PC & 0xFF];
    cpu->PC = (cpu->PC + 1) & 0xFF;

    switch (op) {
        case 0x00: cpu->t_states += 4; break;
        case 0x21: cpu->L = cpu->mem[cpu->PC & 0xFF]; cpu->H = cpu->mem[(cpu->PC + 1) & 0xFF]; cpu->PC = (cpu->PC + 2) & 0xFF; cpu->t_states += 10; break;
        case 0x23: { uint16_t hl = (((uint16_t)cpu->H << 8) | cpu->L) + 1; cpu->H = hl >> 8; cpu->L = hl & 0xFF; cpu->t_states += 5; break; }
        case 0x31: { uint8_t lo = cpu->mem[cpu->PC & 0xFF], hi = cpu->mem[(cpu->PC + 1) & 0xFF]; cpu->SP = ((uint16_t)hi << 8) | lo; cpu->PC = (cpu->PC + 2) & 0xFF; cpu->t_states += 10; break; }
        case 0x34: { uint8_t old = cpu->mem[cpu->L], res = old + 1; cpu->mem[cpu->L] = res; cpu->AC = ((old & 0x0F) + 1) > 0x0F; update_szp(cpu, res); cpu->t_states += 10; break; }
        case 0x36: cpu->mem[cpu->L] = cpu->mem[cpu->PC & 0xFF]; cpu->PC = (cpu->PC + 1) & 0xFF; cpu->t_states += 10; break;
        case 0x76: cpu->HLT = true; cpu->t_states += 7; break;
        case 0x7E: cpu->A = cpu->mem[cpu->L]; cpu->t_states += 7; break;
        case 0xC2: { uint8_t lo = cpu->mem[cpu->PC & 0xFF], hi = cpu->mem[(cpu->PC + 1) & 0xFF]; cpu->PC = (cpu->PC + 2) & 0xFF; if (!cpu->Z) cpu->PC = lo; (void)hi; cpu->t_states += 10; break; }
        case 0xC3: { uint8_t lo = cpu->mem[cpu->PC & 0xFF], hi = cpu->mem[(cpu->PC + 1) & 0xFF]; cpu->PC = lo; (void)hi; cpu->t_states += 10; break; }
        case 0xC9: cpu->PC = pop16(cpu) & 0xFF; cpu->t_states += 10; break;
        case 0xE1: { uint16_t v = pop16(cpu); cpu->L = v & 0xFF; cpu->H = v >> 8; cpu->t_states += 10; break; }
        case 0xE5: push16(cpu, ((uint16_t)cpu->H << 8) | cpu->L); cpu->t_states += 11; break;
        case 0xF1: { uint16_t v = pop16(cpu); unpack_psw(cpu, v & 0xFF); cpu->A = v >> 8; cpu->t_states += 10; break; }
        case 0xF3: cpu->INTE = false; cpu->t_states += 4; break;
        case 0xF5: push16(cpu, ((uint16_t)cpu->A << 8) | pack_psw(cpu)); cpu->t_states += 11; break;
        case 0xFB: cpu->INTE = true; cpu->t_states += 4; break;
        case 0xFE: { uint8_t imm = cpu->mem[cpu->PC & 0xFF]; cpu->PC = (cpu->PC + 1) & 0xFF; uint8_t res = cpu->A - imm; cpu->CY = (cpu->A < imm); cpu->AC = ((cpu->A & 0x0F) >= (imm & 0x0F)); update_szp(cpu, res); cpu->t_states += 7; break; }
        default:   cpu->t_states += 4; break;
    }
}
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>

#define ROWS_PER_COL 16

static const char *FONT_PATH      = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
static const char *FONT_BOLD_PATH = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf";

static void draw_text(SDL_Renderer *ren, TTF_Font *font, const char *txt, int x, int y, SDL_Color col) {
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, txt, col);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_Rect dst = { x, y, surf->w, surf->h };
    SDL_RenderCopy(ren, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_text_centered(SDL_Renderer *ren, TTF_Font *font, const char *txt, SDL_Rect box, SDL_Color col) {
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, txt, col);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(ren, surf);
    SDL_Rect dst = { box.x + (box.w - surf->w) / 2, box.y + (box.h - surf->h) / 2, surf->w, surf->h };
    SDL_RenderCopy(ren, tex, NULL, &dst);
    SDL_DestroyTexture(tex);
    SDL_FreeSurface(surf);
}

static void draw_bit_leds(SDL_Renderer *ren, int x, int y, uint16_t val, int bits) {
    SDL_Color on_col  = { 255, 190, 40, 255 };
    SDL_Color off_col = { 45, 52, 64, 255 };
    for (int i = bits - 1; i >= 0; i--) {
        bool bit = (val >> i) & 1;
        SDL_SetRenderDrawColor(ren, bit ? on_col.r : off_col.r,
                                    bit ? on_col.g : off_col.g,
                                    bit ? on_col.b : off_col.b, 255);
        int idx = (bits - 1) - i;
        int gap = (bits == 16 && idx >= 8) ? 6 : 0;
        SDL_Rect led = { x + idx * 14 + gap, y + 5, 10, 14 };
        SDL_RenderFillRect(ren, &led);
    }
}

static void draw_status_box(SDL_Renderer *ren, TTF_Font *font_bold, int x, int y, int w, int h,
                            const char *label, bool active, SDL_Color active_bg) {
    SDL_Color dim_bg     = { 32, 38, 48, 255 };
    SDL_Color dim_border = { 70, 80, 96, 255 };
    SDL_Color act_border = { 255, 240, 180, 255 };
    SDL_Color dim_txt    = { 110, 122, 140, 255 };
    SDL_Color act_txt    = { 15, 20, 28, 255 };

    SDL_Rect box = { x, y, w, h };
    if (active) {
        SDL_SetRenderDrawColor(ren, active_bg.r, active_bg.g, active_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, act_border.r, act_border.g, act_border.b, 255);
        SDL_RenderDrawRect(ren, &box);
        draw_text_centered(ren, font_bold, label, box, act_txt);
    } else {
        SDL_SetRenderDrawColor(ren, dim_bg.r, dim_bg.g, dim_bg.b, 255);
        SDL_RenderFillRect(ren, &box);
        SDL_SetRenderDrawColor(ren, dim_border.r, dim_border.g, dim_border.b, 255);
        SDL_RenderDrawRect(ren, &box);
        draw_text_centered(ren, font_bold, label, box, dim_txt);
    }
}

static void byte_to_bin(uint8_t val, char *out) {
    for (int i = 7; i >= 0; i--) out[7 - i] = ((val >> i) & 1) ? '1' : '0';
    out[8] = '\0';
}
int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) return 1;
    if (TTF_Init() != 0) return 1;

    SDL_Window *win = SDL_CreateWindow("Visible Intel 8080 Microprocessor - 1-Min RTC",
                                       SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       1340, 720, SDL_WINDOW_MAXIMIZED | SDL_WINDOW_RESIZABLE);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren, 1340, 720);

    TTF_Font *font      = TTF_OpenFont(FONT_PATH, 16);
    TTF_Font *font_bold = TTF_OpenFont(FONT_BOLD_PATH, 16);
    TTF_Font *font_hdr  = TTF_OpenFont(FONT_BOLD_PATH, 18);
    TTF_Font *font_clk  = TTF_OpenFont(FONT_BOLD_PATH, 26);

    CPU8080 cpu;
    load_rtc_program(&cpu);

    bool running = true, auto_run = true;
    uint32_t last_step_ms = SDL_GetTicks(), last_rtc_ms = SDL_GetTicks();

    SDL_Color c_bg = { 18, 22, 28, 255 }, c_panel = { 26, 31, 40, 255 };
    SDL_Color c_border = { 65, 75, 92, 255 }, c_title = { 110, 200, 255, 255 };
    SDL_Color c_text = { 225, 232, 240, 255 }, c_muted = { 130, 142, 160, 255 };
    SDL_Color c_hi_row = { 48, 68, 96, 255 }, c_flag_on = { 255, 195, 50, 255 };
    SDL_Color c_ctrl_on = { 80, 220, 130, 255 };

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                    case SDLK_q: case SDLK_ESCAPE: running = false; break;
                    case SDLK_SPACE: auto_run = false; step_8080(&cpu); break;
                    case SDLK_r: auto_run = !auto_run; break;
                    case SDLK_t: cpu.INTR = true; break;
                    case SDLK_BACKSPACE: load_rtc_program(&cpu); last_rtc_ms = SDL_GetTicks(); break;
                }
            }
        }

        uint32_t now = SDL_GetTicks();
        if (now - last_rtc_ms >= 60000) { cpu.INTR = true; last_rtc_ms += 60000; }
        if (auto_run && (now - last_step_ms >= 250)) { step_8080(&cpu); last_step_ms = now; }

        SDL_SetRenderDrawColor(ren, c_bg.r, c_bg.g, c_bg.b, 255);
        SDL_RenderClear(ren);

        int top_y = 20, col_h = 610, row_h = 32;
        SDL_Rect p_cpu = { 20, top_y, 380, col_h }, p_bin = { 415, top_y, 260, col_h };
        SDL_Rect p_asm = { 690, top_y, 330, col_h }, p_stack = { 1035, top_y, 285, col_h };
        SDL_Rect *panels[4] = { &p_cpu, &p_bin, &p_asm, &p_stack };
        const char *titles[4] = { "INTEL 8080 PROCESSOR", "RAM (BINARY)", "INSTRUCTION (HEX)", "STACK (SP)" };

        for (int i = 0; i < 4; i++) {
            SDL_SetRenderDrawColor(ren, c_panel.r, c_panel.g, c_panel.b, 255);
            SDL_RenderFillRect(ren, panels[i]);
            SDL_SetRenderDrawColor(ren, c_border.r, c_border.g, c_border.b, 255);
            SDL_RenderDrawRect(ren, panels[i]);
            draw_text(ren, font_hdr, titles[i], panels[i]->x + 14, top_y + 12, c_title);
        }

        int ry = top_y + 48;
        const char *rnames[7] = { "A ", "B ", "C ", "D ", "E ", "H ", "L " };
        uint8_t rvals[7] = { cpu.A, cpu.B, cpu.C, cpu.D, cpu.E, cpu.H, cpu.L };
        char line[128];

        for (int i = 0; i < 7; i++) {
            snprintf(line, sizeof(line), "%s: %02XH", rnames[i], rvals[i]);
            draw_text(ren, font_bold, line, p_cpu.x + 16, ry, c_text);
            draw_bit_leds(ren, p_cpu.x + 125, ry - 2, rvals[i], 8);
            ry += row_h;
        }

        snprintf(line, sizeof(line), "PC: %04XH", cpu.PC);
        draw_text(ren, font_bold, line, p_cpu.x + 16, ry, c_text);
        draw_bit_leds(ren, p_cpu.x + 125, ry - 2, cpu.PC, 16);
        ry += row_h;

        snprintf(line, sizeof(line), "SP: %04XH", cpu.SP);
        draw_text(ren, font_bold, line, p_cpu.x + 16, ry, c_text);
        draw_bit_leds(ren, p_cpu.x + 125, ry - 2, cpu.SP, 16);
        ry += row_h + 6;

        draw_text(ren, font, "FLAGS:", p_cpu.x + 16, ry + 5, c_muted);
        const char *fnames[5] = { "S", "Z", "AC", "P", "CY" };
        bool fvals[5] = { cpu.S, cpu.Z, cpu.AC, cpu.P, cpu.CY };
        for (int i = 0; i < 5; i++)
            draw_status_box(ren, font_bold, p_cpu.x + 92 + i * 54, ry, 46, 28, fnames[i], fvals[i], c_flag_on);
        ry += row_h + 8;

        draw_text(ren, font, "CTRL :", p_cpu.x + 16, ry + 5, c_muted);
        const char *cnames[3] = { "INTE", "INTR", "HLT" };
        bool cvals[3] = { cpu.INTE, cpu.INTR, cpu.HLT };
        for (int i = 0; i < 3; i++)
            draw_status_box(ren, font_bold, p_cpu.x + 92 + i * 90, ry, 80, 28, cnames[i], cvals[i], c_ctrl_on);
        ry += row_h + 12;

        snprintf(line, sizeof(line), "T-STATES: %llu", (unsigned long long)cpu.t_states);
        draw_text(ren, font, line, p_cpu.x + 16, ry, c_muted);
        ry += row_h + 6;

        uint32_t sec_elapsed = (now - last_rtc_ms) / 1000;
        snprintf(line, sizeof(line), "RTC %02u:%02u (:%02u)", cpu.mem[ADDR_HOURS], cpu.mem[ADDR_MINUTES], sec_elapsed);
        draw_text(ren, font_clk, line, p_cpu.x + 16, ry, c_flag_on);

        uint8_t base_addr = (cpu.PC >= ADDR_RST7) ? ADDR_RST7 : ADDR_MAIN;
        uint8_t cur_addr = base_addr;
        ry = top_y + 48;

        for (int row = 0; row < ROWS_PER_COL; row++) {
            char asm_txt[64];
            int inst_len = disassemble_8080(cpu.mem, cur_addr, asm_txt, sizeof(asm_txt));
            bool is_pc = (cur_addr == (cpu.PC & 0xFF));
            if (is_pc) {
                SDL_Rect hi1 = { p_bin.x + 6, ry - 3, p_bin.w - 12, 26 };
                SDL_Rect hi2 = { p_asm.x + 6, ry - 3, p_asm.w - 12, 26 };
                SDL_SetRenderDrawColor(ren, c_hi_row.r, c_hi_row.g, c_hi_row.b, 255);
                SDL_RenderFillRect(ren, &hi1);
                SDL_RenderFillRect(ren, &hi2);
            }
            char bin_str[16];
            byte_to_bin(cpu.mem[cur_addr], bin_str);
            snprintf(line, sizeof(line), "%04XH  %s", cur_addr, bin_str);
            draw_text(ren, is_pc ? font_bold : font, line, p_bin.x + 16, ry, is_pc ? c_flag_on : c_text);
            snprintf(line, sizeof(line), "%s%s", is_pc ? "> " : "  ", asm_txt);
            draw_text(ren, is_pc ? font_bold : font, line, p_asm.x + 16, ry, is_pc ? c_flag_on : c_text);
            cur_addr = (cur_addr + inst_len) & 0xFF;
            ry += row_h;
        }

        ry = top_y + 48;
        for (int row = 0; row < ROWS_PER_COL; row++) {
            uint8_t s_addr = (STACK_TOP - row) & 0xFF;
            bool is_sp = (s_addr == (cpu.SP & 0xFF));
            if (is_sp) {
                SDL_Rect hi = { p_stack.x + 6, ry - 3, p_stack.w - 12, 26 };
                SDL_SetRenderDrawColor(ren, c_hi_row.r, c_hi_row.g, c_hi_row.b, 255);
                SDL_RenderFillRect(ren, &hi);
            }
            snprintf(line, sizeof(line), "%04XH: %02XH %s", s_addr, cpu.mem[s_addr], is_sp ? "<-- SP" : "");
            draw_text(ren, is_sp ? font_bold : font, line, p_stack.x + 16, ry, is_sp ? c_ctrl_on : c_text);
            ry += row_h;
        }

        snprintf(line, sizeof(line), "[SPACE] Step  [R] Run/Pause (%s)  [T] Trigger 1-Min RTC  [BACKSPACE] Reset  [Q] Quit",
                 auto_run ? "RUNNING" : "PAUSED");
        draw_text(ren, font, line, 24, 655, c_muted);
        SDL_RenderPresent(ren);
    }

    TTF_CloseFont(font); TTF_CloseFont(font_bold); TTF_CloseFont(font_hdr); TTF_CloseFont(font_clk);
    SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); TTF_Quit(); SDL_Quit();
    return 0;
}

