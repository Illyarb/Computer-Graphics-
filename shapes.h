#ifndef SHAPES_H
#define SHAPES_H

#include "dicoor.h"

// Updated function declaration with class parameters
void draw_simple_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color);
void draw_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2);
void draw_thick_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color, int thickness);
void draw_thick_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2, int thickness);
void draw_thick_aa_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2, int thickness);
void draw_aa_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color);

RGBColor blendColor(const RGBColor& color1, const RGBColor& color2, float factor = 0.5f);

RGBColor makeDarker(const RGBColor& color, float factor);


#endif // SHAPES_H
