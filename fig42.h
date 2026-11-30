#ifndef FIG42_H
#define FIG42_H
#include "cpu8080.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

void render_fig42(SDL_Renderer *ren, TTF_Font *f_sm, TTF_Font *f_bd, TTF_Font *f_lg,
                  const CPU8080 *cpu, bool strobe_beat, uint32_t flash_age_ms);
#endif
