#pragma once

#include "render/atlas.hpp"

#include <SDL3/SDL.h>

namespace uw {

float text_width(const char* text);

void draw_text(SDL_Renderer* renderer, SDL_Texture* font, float x, float y, const char* text,
               Uint8 r, Uint8 g, Uint8 b, Uint8 a);

float serif_width(const Atlas& atlas, const char* text, float scale, float tracking = 0.0f);

void draw_serif(SDL_Renderer* renderer, const Atlas& atlas, float x, float y, const char* text,
                float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a, float tracking = 0.0f);

void draw_serif_centered(SDL_Renderer* renderer, const Atlas& atlas, float cx, float y,
                         const char* text, float scale, Uint8 r, Uint8 g, Uint8 b, Uint8 a,
                         float tracking = 0.0f);

void draw_diamond(SDL_Renderer* renderer, float cx, float cy, float radius, Uint8 r, Uint8 g,
                  Uint8 b, Uint8 a);

void draw_rule(SDL_Renderer* renderer, float cx, float y, float half_w, Uint8 r, Uint8 g, Uint8 b,
               Uint8 a);

void draw_modal_panel(SDL_Renderer* renderer, float x, float y, float width, float height,
                      float alpha = 1.0f);

void draw_action_button(SDL_Renderer* renderer, const Atlas& atlas, const SDL_FRect& r,
                        const char* label, bool hovered, bool danger, float alpha = 1.0f);

} // namespace uw
