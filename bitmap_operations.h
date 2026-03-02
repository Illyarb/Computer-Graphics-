#ifndef BITMAP_OPERATIONS_H
#define BITMAP_OPERATIONS_H

#include "dicoor.h"

// Function declarations now use class names
BMPImage* create_bmp(int width, int height, int bitsPerPixel);
void set_pixel(BMPImage* image, int x, int y, const RGBColor& color);
int write_bmp(const char* filename, BMPImage* image);
BMPImage* read_bmp(const char* filename);
void get_pixel(BMPImage* image, int x, int y, unsigned char* r, unsigned char* g, unsigned char* b);
void free_bmp(BMPImage* image);
void clear_bmp(BMPImage* image);

#endif
