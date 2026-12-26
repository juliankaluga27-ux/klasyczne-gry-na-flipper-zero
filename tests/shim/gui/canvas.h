// Atrapa canvas Flippera do testow na komputerze
#pragma once
#include <stdint.h>
#include <stddef.h>
typedef struct Canvas Canvas;
typedef enum { ColorWhite, ColorBlack, ColorXOR } Color;
typedef enum { FontPrimary, FontSecondary } Font;
size_t canvas_width(const Canvas* c);
size_t canvas_height(const Canvas* c);
void canvas_clear(Canvas* c);
void canvas_set_color(Canvas* c, Color k);
void canvas_set_font(Canvas* c, Font f);
void canvas_draw_dot(Canvas* c, int32_t x, int32_t y);
void canvas_draw_box(Canvas* c, int32_t x, int32_t y, size_t w, size_t h);
void canvas_draw_str(Canvas* c, int32_t x, int32_t y, const char* s);
uint16_t canvas_string_width(Canvas* c, const char* s);
