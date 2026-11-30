#include "cpu8080.h"
#include "fig42.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <dirent.h>
#include <string.h>

#define ROWS_PER_COL 20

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
    SDL_Color on_col = { 255, 190, 40, 255 }, off_col = { 45, 52, 64, 255 };
    for (int i = bits - 1; i >= 0; i--) {
        bool bit = (val >> i) & 1;
        SDL_SetRenderDrawColor(ren, bit ? on_col.r : off_col.r, bit ? on_col.g : off_col.g, bit ? on_col.b : off_col.b, 255);
        int idx = (bits - 1) - i;
        int gap = (bits == 16 && idx >= 8) ? 6 : 0;
        SDL_Rect led = { x + idx * 14 + gap, y + 4, 10, 14 };
        SDL_RenderFillRect(ren, &led);
    }
}
static void draw_box(SDL_Renderer *ren, TTF_Font *f1, TTF_Font *f2, SDL_Rect box, const char *l1, const char *l2, bool active, SDL_Color hi) {
    SDL_Color bg = active ? hi : (SDL_Color){ 30, 36, 46, 255 };
    SDL_Color bd = active ? (SDL_Color){ 255, 245, 200, 255 } : (SDL_Color){ 75, 85, 102, 255 };
    SDL_Color fg = active ? (SDL_Color){ 15, 20, 28, 255 } : (SDL_Color){ 195, 208, 226, 255 };
    SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(ren, &box);
    SDL_SetRenderDrawColor(ren, bd.r, bd.g, bd.b, 255);
    SDL_RenderDrawRect(ren, &box);
    if (l2 && l2[0]) {
        draw_text_centered(ren, f1, l1, (SDL_Rect){ box.x, box.y + 4, box.w, box.h / 2 - 4 }, fg);
        draw_text_centered(ren, f2, l2, (SDL_Rect){ box.x, box.y + box.h / 2, box.w, box.h / 2 - 4 }, fg);
    } else {
        draw_text_centered(ren, f1, l1, box, fg);
    }
}

static void draw_reg_strobe_row(SDL_Renderer *ren, TTF_Font *f_bd, int x, int y, int w, int h,
                                const char *reg_txt, const char *stb_txt, bool reg_hi, bool stb_on) {
    SDL_Color c_reg = reg_hi ? (SDL_Color){ 80, 225, 135, 255 } : (SDL_Color){ 255, 195, 50, 255 };
    draw_box(ren, f_bd, NULL, (SDL_Rect){ x, y, w - 88, h }, reg_txt, NULL, reg_hi || stb_on, c_reg);
    draw_box(ren, f_bd, NULL, (SDL_Rect){ x + w - 82, y, 82, h }, stb_txt, NULL, stb_on, (SDL_Color){ 255, 100, 80, 255 });
}

static void byte_to_bin(uint8_t val, char *out) {
    for (int i = 7; i >= 0; i--) out[7 - i] = ((val >> i) & 1) ? '1' : '0';
    out[8] = '\0';
}

static char active_hex[128] = "TI_Soda_Machine.hex";
static void cycle_hex_file(void) {
    DIR *d = opendir("."); if (!d) return;
    char list[32][128]; int n = 0; struct dirent *ent;
    while ((ent = readdir(d)) && n < 32) {
        size_t l = strlen(ent->d_name);
        if (l > 4 && strcmp(ent->d_name + l - 4, ".hex") == 0) snprintf(list[n++], 128, "%s", ent->d_name);
    }
    closedir(d); if (n == 0) return;
    int cur = -1;
    for (int i = 0; i < n; i++) if (strcmp(list[i], active_hex) == 0) cur = i;
    snprintf(active_hex, sizeof(active_hex), "%s", list[(cur + 1) % n]);
}
int main(int argc, char *argv[]) {
    if (argc > 1) snprintf(active_hex, sizeof(active_hex), "%s", argv[1]);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0 || TTF_Init() != 0) return 1;

    int num_disp = SDL_GetNumVideoDisplays();
    int disp2 = (num_disp > 1) ? 1 : 0;
    int disp2 = (num_disp > 1) ? 1 : 0;
    SDL_Window *win1 = SDL_CreateWindow("8080 Memory, Unified Code & Stack (Left)",
                                        SDL_WINDOWPOS_CENTERED_DISPLAY(disp2), SDL_WINDOWPOS_CENTERED_DISPLAY(disp2),
                                        1600, 900, SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_Renderer *ren1 = SDL_CreateRenderer(win1, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren1, 1600, 900);

    SDL_Window *win2 = SDL_CreateWindow("Intel 8080 Fig 4-2 TTL Block Diagram (Right)",
                                        SDL_WINDOWPOS_CENTERED_DISPLAY(0), SDL_WINDOWPOS_CENTERED_DISPLAY(0),
                                        1920, 1000, SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_Renderer *ren2 = SDL_CreateRenderer(win2, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(ren2, 1920, 1000);

    TTF_Font *font = TTF_OpenFont(FONT_PATH, 15), *font_bold = TTF_OpenFont(FONT_BOLD_PATH, 15);
    TTF_Font *font_hdr = TTF_OpenFont(FONT_BOLD_PATH, 17), *font_clk = TTF_OpenFont(FONT_BOLD_PATH, 24);

    CPU8080 cpu;
    load_program_file(&cpu, active_hex);

    bool running = true, auto_run = false, micro_mode = true, port_int_en = (strstr(active_hex, "dual") != NULL), show_hw_view = false, strobe_beat = false; uint32_t flash_ms = 0;
    uint32_t last_step_ms = SDL_GetTicks(), last_rtc_ms = SDL_GetTicks();
    SDL_Color c_bg = { 18, 22, 28, 255 }, c_panel = { 26, 31, 40, 255 }, c_border = { 65, 75, 92, 255 };
    SDL_Color c_title = { 110, 200, 255, 255 }, c_text = { 225, 232, 240, 255 }, c_muted = { 130, 142, 160, 255 };
    SDL_Color c_hi_row = { 48, 68, 96, 255 }, c_flag_on = { 255, 195, 50, 255 }, c_ctrl_on = { 80, 220, 130, 255 };

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            else if (e.type == SDL_KEYDOWN) {
                SDL_Keycode k = e.key.keysym.sym;
                if (k == SDLK_q || k == SDLK_ESCAPE) running = false;
                else if (k == SDLK_SPACE) { auto_run = false; micro_mode ? step_micro(&cpu) : step_instruction(&cpu); }
                else if (k == SDLK_r) auto_run = !auto_run;
                else if (k == SDLK_TAB) show_hw_view = !show_hw_view; else if (k == SDLK_m) micro_mode = !micro_mode;
                else if (k == SDLK_i) port_int_en = !port_int_en;
                else if (k == SDLK_t) cpu.pending_rst1 = true;
                else if (k == SDLK_f) { cycle_hex_file(); port_int_en = (strstr(active_hex, "dual") != NULL); load_program_file(&cpu, active_hex); last_rtc_ms = SDL_GetTicks(); }
                else if (k == SDLK_l || k == SDLK_BACKSPACE) { load_program_file(&cpu, active_hex); last_rtc_ms = SDL_GetTicks(); }
                else if (k >= SDLK_1 && k <= SDLK_8) {
                    cpu.IN_PORT |= (1 << (k - SDLK_1));
                    if (port_int_en) cpu.pending_rst2 = true;
                }
            }
        }
        uint32_t now = SDL_GetTicks();
        if (now - last_rtc_ms >= 60000) { cpu.pending_rst1 = true; last_rtc_ms += 60000; }

        bool in_isr = (cpu.PC >= ADDR_RST1 && cpu.PC < ADDR_MAIN) || cpu.pending_rst1 || cpu.pending_rst2;
        uint32_t step_delay = (micro_mode || in_isr) ? 2000 : 300;
        if (auto_run && (now - last_step_ms >= step_delay)) {
            micro_mode ? step_micro(&cpu) : step_instruction(&cpu);
            last_step_ms = now;
        }

        SDL_SetRenderDrawColor(ren1, c_bg.r, c_bg.g, c_bg.b, 255);
        SDL_RenderClear(ren1);

        int top_y = 16, col_h = 830, row_h = 34;
        SDL_Rect p_cpu = { 18, top_y, 430, col_h }, p_mem = { 464, top_y, 760, col_h }, p_stk = { 1240, top_y, 342, col_h };
        SDL_Rect *panels[] = { &p_cpu, &p_mem, &p_stk };
        const char *titles[] = { active_hex, "RAM: ADDR | BINARY | HEX | MNEMONIC / VAR", "HARDWARE STACK (07FFH)" };

        for (int i = 0; i < 3; i++) {
            SDL_SetRenderDrawColor(ren1, c_panel.r, c_panel.g, c_panel.b, 255);
            SDL_RenderFillRect(ren1, panels[i]);
            SDL_SetRenderDrawColor(ren1, c_border.r, c_border.g, c_border.b, 255);
            SDL_RenderDrawRect(ren1, panels[i]);
            draw_text(ren1, font_hdr, titles[i], panels[i]->x + 12, top_y + 10, c_title);
        char rtc1[sizeof(void*)*4]; snprintf(rtc1, sizeof(rtc1), "RTC %02d:%02d", cpu.mem[0x8001], cpu.mem[0x8000]); draw_text(ren1, font_hdr, rtc1, 1455, top_y + 10, c_flag_on);
        }

        int ry = top_y + 46;
        const char *rnames[] = { "A ", "B ", "C ", "D ", "E ", "H ", "L " };
        uint8_t rvals[] = { cpu.A, cpu.B, cpu.C, cpu.D, cpu.E, cpu.H, cpu.L };
        char line[160];
        for (int i = 0; i < 7; i++) {
            snprintf(line, sizeof(line), "%s: %02XH", rnames[i], rvals[i]);
            draw_text(ren1, font_bold, line, p_cpu.x + 14, ry, c_text);
            draw_bit_leds(ren1, p_cpu.x + 120, ry - 2, rvals[i], 8);
            ry += row_h;
        }
        snprintf(line, sizeof(line), "PC: %04XH", cpu.PC);
        draw_text(ren1, font_bold, line, p_cpu.x + 14, ry, c_text);
        draw_bit_leds(ren1, p_cpu.x + 120, ry - 2, cpu.PC, 16);
        ry += row_h;

        snprintf(line, sizeof(line), "SP: %04XH", cpu.SP);
        draw_text(ren1, font_bold, line, p_cpu.x + 14, ry, c_text);
        draw_bit_leds(ren1, p_cpu.x + 120, ry - 2, cpu.SP, 16);
        ry += row_h + 4;

        draw_text(ren1, font, "FLAGS:", p_cpu.x + 14, ry + 5, c_muted);
        const char *fnames[] = { "S", "Z", "AC", "P", "CY" };
        bool fvals[] = { cpu.S, cpu.Z_FLAG, cpu.AC, cpu.P, cpu.CY };
        for (int i = 0; i < 5; i++)
            draw_box(ren1, font_bold, NULL, (SDL_Rect){ p_cpu.x + 88 + i * 64, ry, 56, 26 }, fnames[i], NULL, fvals[i], c_flag_on);
        ry += row_h + 6;

        draw_text(ren1, font, "CTRL :", p_cpu.x + 14, ry + 5, c_muted);
        const char *cnames[] = { "INTE", "RST1", "RST2", "HLT" };
        bool cvals[] = { cpu.INTE, cpu.pending_rst1, cpu.pending_rst2, cpu.HLT };
        for (int i = 0; i < 4; i++)
            draw_box(ren1, font_bold, NULL, (SDL_Rect){ p_cpu.x + 88 + i * 82, ry, 76, 26 }, cnames[i], NULL, cvals[i], c_ctrl_on);
        ry += row_h + 6;

        draw_text(ren1, font, "STEP :", p_cpu.x + 14, ry + 5, c_muted);
        draw_box(ren1, font_bold, NULL, (SDL_Rect){ p_cpu.x + 88, ry, 106, 26 }, "INST (2s)", NULL, !micro_mode, c_ctrl_on);
        draw_box(ren1, font_bold, NULL, (SDL_Rect){ p_cpu.x + 200, ry, 108, 26 }, "MICRO(2s)", NULL, micro_mode, c_flag_on);
        draw_box(ren1, font_bold, NULL, (SDL_Rect){ p_cpu.x + 314, ry, 102, 26 }, port_int_en ? "INT:ON" : "POLL", NULL, port_int_en, c_ctrl_on);
        ry += row_h + 8;

        snprintf(line, sizeof(line), "IN  00H (1-8): %02XH", cpu.IN_PORT);
        draw_text(ren1, font_bold, line, p_cpu.x + 14, ry, c_text);
        draw_bit_leds(ren1, p_cpu.x + 240, ry - 2, cpu.IN_PORT, 8);
        ry += row_h;

        snprintf(line, sizeof(line), "OUT 00H (LED): %02XH", cpu.OUT_PORT);
        draw_text(ren1, font_bold, line, p_cpu.x + 14, ry, c_text);
        draw_bit_leds(ren1, p_cpu.x + 240, ry - 2, cpu.OUT_PORT, 8);
        ry += row_h + 6;

        uint32_t sec_elapsed = (now - last_rtc_ms) / 1000;
        snprintf(line, sizeof(line), "RTC %02u:%02u (:%02u) | COINS:%02uc",
                 cpu.mem[ADDR_HOURS], cpu.mem[ADDR_MINUTES], sec_elapsed, cpu.mem[ADDR_COINS]);
        draw_text(ren1, font_clk, line, p_cpu.x + 14, ry, c_flag_on);

        uint16_t view_base = (cpu.PC >= 7) ? (cpu.PC - 7) : 0;
        ry = top_y + 46;
        for (int row = 0; row < ROWS_PER_COL; row++) {
            uint16_t addr = (view_base + row) & MEM_MASK;
            bool is_pc = (addr == cpu.PC);
            if (is_pc) {
                SDL_SetRenderDrawColor(ren1, c_hi_row.r, c_hi_row.g, c_hi_row.b, 255);
                SDL_RenderFillRect(ren1, &(SDL_Rect){ p_mem.x + 6, ry - 3, p_mem.w - 12, 26 });
            }
            char bin_str[10], desc[80];
            byte_to_bin(cpu.mem[addr], bin_str);
            format_mem_row(&cpu, addr, desc, sizeof(desc));
            snprintf(line, sizeof(line), "%s %04XH  %s  %02XH  %s", is_pc ? ">" : " ", addr, bin_str, cpu.mem[addr], desc);
            draw_text(ren1, is_pc ? font_bold : font, line, p_mem.x + 12, ry, is_pc ? c_flag_on : c_text);
            ry += row_h;
        }

        ry = top_y + 46;
        for (int row = 0; row < ROWS_PER_COL; row++) {
            uint16_t s_addr = (STACK_TOP - row) & MEM_MASK;
            bool is_sp = (s_addr == cpu.SP);
            if (is_sp) {
                SDL_SetRenderDrawColor(ren1, c_hi_row.r, c_hi_row.g, c_hi_row.b, 255);
                SDL_RenderFillRect(ren1, &(SDL_Rect){ p_stk.x + 6, ry - 3, p_stk.w - 12, 26 });
            }
            char sbin[10];
            byte_to_bin(cpu.mem[s_addr], sbin);
            snprintf(line, sizeof(line), "%04XH: %s %02XH %s", s_addr, sbin, cpu.mem[s_addr], is_sp ? "<-SP" : "");
            draw_text(ren1, is_sp ? font_bold : font, line, p_stk.x + 12, ry, is_sp ? c_ctrl_on : c_text);
            ry += row_h;
        }

        snprintf(line, sizeof(line),
                 "[SPACE] Step  [TAB] Flip Screen  [M] Micro/Inst  [R] Run/Pause(%s)  [T] RTC(RST1)  [1-8] InPort(RST2)  [I] PortInt  [L] Reload program.hex  [Q] Quit",
                 auto_run ? "ON" : "OFF");
        draw_text(ren1, font, line, 18, 862, c_muted);
        if (show_hw_view) render_fig42(ren1, font, font_bold, font_hdr, &cpu, strobe_beat, SDL_GetTicks() - flash_ms); else SDL_RenderPresent(ren1);
        render_fig42(ren2, font, font_bold, font_hdr, &cpu, strobe_beat, SDL_GetTicks() - flash_ms);
    }

    TTF_CloseFont(font); TTF_CloseFont(font_bold); TTF_CloseFont(font_hdr); TTF_CloseFont(font_clk);
    SDL_DestroyRenderer(ren1); SDL_DestroyWindow(win1); SDL_DestroyRenderer(ren2); SDL_DestroyWindow(win2);
    TTF_Quit(); SDL_Quit();
    return 0;
}
