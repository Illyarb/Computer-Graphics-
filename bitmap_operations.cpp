#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "bitmap_operations.h"

// BMPImage constructor implementation
BMPImage::BMPImage(int w, int h, int bpp) {
    width = w;
    height = h;
    bytesPerPixel = bpp / 8;
    
    // Calculate row padding (rows must be aligned to 4-byte boundaries)
    int rowPadding = (4 - (width * bytesPerPixel) % 4) % 4;
    int rowSize = width * bytesPerPixel + rowPadding;
    
    // Allocate memory for the image data
    data = new unsigned char[rowSize * height]();
}

// BMPImage destructor
BMPImage::~BMPImage() {
    delete[] data;
}

BMPImage* create_bmp(int width, int height, int bitsPerPixel) {
    return new BMPImage(width, height, bitsPerPixel);
}

void set_pixel(BMPImage* image, int x, int y, const RGBColor& color) {
    if (x < 0 || x >= image->width || y < 0 || y >= image->height) {
        return; // Out of bounds
    }
    
    // BMP stores images bottom-up, so we need to flip the y-coordinate
    y = image->height - 1 - y;
    
    // Calculate row padding
    int rowPadding = (4 - (image->width * image->bytesPerPixel) % 4) % 4;
    int rowSize = image->width * image->bytesPerPixel + rowPadding;
    
    // Calculate the position in the data array
    int position = y * rowSize + x * image->bytesPerPixel;
    
    // Set the pixel values (BMP uses BGR format)
    image->data[position] = color.b;     // Blue
    image->data[position + 1] = color.g; // Green
    image->data[position + 2] = color.r; // Red
}

int write_bmp(const char* filename, BMPImage* image) {
    FILE* fp = fopen(filename, "wb");
    if (!fp) {
        return 0;
    }
    
    int rowPadding = (4 - (image->width * image->bytesPerPixel) % 4) % 4;
    int rowSize = image->width * image->bytesPerPixel + rowPadding;
    int dataSize = rowSize * image->height;
    BMPFileHeader fileHeader;
    fileHeader.signature = 0x4D42;  // 'BM'
    fileHeader.fileSize = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader) + dataSize;
    fileHeader.reserved1 = 0;
    fileHeader.reserved2 = 0;
    fileHeader.dataOffset = sizeof(BMPFileHeader) + sizeof(BMPInfoHeader);

    BMPInfoHeader infoHeader;
    infoHeader.headerSize = sizeof(BMPInfoHeader);
    infoHeader.width = image->width;
    infoHeader.height = image->height;
    infoHeader.planes = 1;
    infoHeader.bitsPerPixel = image->bytesPerPixel * 8;
    infoHeader.compression = 0;  // No compression
    infoHeader.imageSize = dataSize;
    infoHeader.xPixelsPerMeter = 2835;  // 72 DPI
    infoHeader.yPixelsPerMeter = 2835;  // 72 DPI
    infoHeader.colorsUsed = 0;
    infoHeader.colorsImportant = 0;
    // Write headers
    fwrite(&fileHeader, sizeof(BMPFileHeader), 1, fp);
    fwrite(&infoHeader, sizeof(BMPInfoHeader), 1, fp);
    // Write image data
    fwrite(image->data, dataSize, 1, fp);
    fclose(fp);
    return 1;
}

// Read BMP from file
BMPImage* read_bmp(const char* filename) {
    FILE* fp = fopen(filename, "rb");
    if (!fp) {
        return nullptr;
    }
    // Read file header
    BMPFileHeader fileHeader;
    fread(&fileHeader, sizeof(BMPFileHeader), 1, fp);
    // Check signature
    if (fileHeader.signature != 0x4D42) {  // 'BM'
        fclose(fp);
        return nullptr;
    }
    // Read info header
    BMPInfoHeader infoHeader;
    fread(&infoHeader, sizeof(BMPInfoHeader), 1, fp);
    
    // Only support 24-bit or 32-bit images for simplicity
    if (infoHeader.bitsPerPixel != 24 && infoHeader.bitsPerPixel != 32) {
        fclose(fp);
        return nullptr;
    }
    
    // Create image
    BMPImage* image = create_bmp(infoHeader.width, infoHeader.height, infoHeader.bitsPerPixel);
    
    // Seek to the beginning of the pixel data
    fseek(fp, fileHeader.dataOffset, SEEK_SET);
    
    // Calculate row padding
    int rowPadding = (4 - (image->width * image->bytesPerPixel) % 4) % 4;
    int rowSize = image->width * image->bytesPerPixel + rowPadding;
    
    // Read image data
    fread(image->data, rowSize * image->height, 1, fp);
    
    fclose(fp);
    return image;
}

// Get a pixel from the BMP image
void get_pixel(BMPImage* image, int x, int y, unsigned char* r, unsigned char* g, unsigned char* b) {
    if (x < 0 || x >= image->width || y < 0 || y >= image->height) {
        *r = *g = *b = 0;
        return; // Out of bounds
    }
    
    // BMP stores images bottom-up, so we need to flip the y-coordinate
    y = image->height - 1 - y;
    
    // Calculate row padding
    int rowPadding = (4 - (image->width * image->bytesPerPixel) % 4) % 4;
    int rowSize = image->width * image->bytesPerPixel + rowPadding;
    
    // Calculate the position in the data array
    int position = y * rowSize + x * image->bytesPerPixel;
    
    // Get the pixel values (BMP uses BGR format)
    *b = image->data[position];     // Blue
    *g = image->data[position + 1]; // Green
    *r = image->data[position + 2]; // Red
}

// Free BMP image - now we'll use delete instead of free
void free_bmp(BMPImage* image) {
    if (image) {
        delete image;
    }
}
void clear_bmp(BMPImage* image) {
    if (!image) {
        return; // Null check
    }
    
    // Create a black color (RGB values of 0)
    RGBColor black = {0, 0, 0};
    
    // Iterate through all pixels and set them to black
    for (int y = 0; y < image->height; y++) {
        for (int x = 0; x < image->width; x++) {
            set_pixel(image, x, y, black);
        }
    }
}


