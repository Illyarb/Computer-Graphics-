#include "shapes.h"
#include "dicoor.h"
#include "bitmap_operations.h"
#include <cmath>


RGBColor blendColor(const RGBColor& color1, const RGBColor& color2, float factor) {
    // Clamp factor
    factor = std::max(0.0f, std::min(1.0f, factor));
    
    // Convert to linear space (gamma correction)
    auto toLinear = [](unsigned char c) {
        float f = c / 255.0f;
        return f <= 0.04045f ? f / 12.92f : std::pow((f + 0.055f) / 1.055f, 2.4f);
    };
    
    auto toSrgb = [](float c) {
        c = std::max(0.0f, std::min(1.0f, c));
        float srgb = c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f/2.4f) - 0.055f;
        return static_cast<unsigned char>(srgb * 255.0f + 0.5f);
    };
    
    // Blend in linear space
    float r1 = toLinear(color1.r), g1 = toLinear(color1.g), b1 = toLinear(color1.b);
    float r2 = toLinear(color2.r), g2 = toLinear(color2.g), b2 = toLinear(color2.b);
    
    float r = r1 * (1.0f - factor) + r2 * factor;
    float g = g1 * (1.0f - factor) + g2 * factor;
    float b = b1 * (1.0f - factor) + b2 * factor;
    
    return RGBColor(toSrgb(r), toSrgb(g), toSrgb(b));
}


RGBColor makeDarker(const RGBColor& color, float factor) {
    // Ensure factor is between 0.0 and 1.0
    factor = std::max(0.0f, std::min(1.0f, factor));
    
    unsigned char r = static_cast<unsigned char>(color.r * (1.0f - factor));
    unsigned char g = static_cast<unsigned char>(color.g * (1.0f - factor));
    unsigned char b = static_cast<unsigned char>(color.b * (1.0f - factor));
    
    return RGBColor(r, g, b);
}
void blend_pixel(BMPImage* image, int x, int y, const RGBColor& color, float intensity) {
    if (x < 0 || y < 0 || x >= image->width || y >= image->height) return;
    
    unsigned char r, g, b;
    get_pixel(image, x, y, &r, &g, &b);
    
    unsigned char new_r = static_cast<unsigned char>(color.r * intensity + r * (1.0f - intensity));
    unsigned char new_g = static_cast<unsigned char>(color.g * intensity + g * (1.0f - intensity));
    unsigned char new_b = static_cast<unsigned char>(color.b * intensity + b * (1.0f - intensity));
    
    set_pixel(image, x, y, RGBColor{new_r, new_g, new_b});
}

void draw_simple_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    
    while (true) {
        set_pixel(image, x1, y1, color);
        
        if (x1 == x2 && y1 == y2) break;
        
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void draw_thick_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color, int thickness) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    
    float line_length = sqrt(dx * dx + dy * dy);
    if (line_length < 0.001f) {
        set_pixel(image, x1, y1, color);
        return;
    }
    
    float nx = -sy * (thickness / 2.0f) / line_length;
    float ny = sx * (thickness / 2.0f) / line_length;
    
    for (int i = -(thickness-1)/2; i <= thickness/2; i++) {
        int offset_x1 = static_cast<int>(x1 + i * nx);
        int offset_y1 = static_cast<int>(y1 + i * ny);
        int offset_x2 = static_cast<int>(x2 + i * nx);
        int offset_y2 = static_cast<int>(y2 + i * ny);
        
        draw_simple_line(image, offset_x1, offset_y1, offset_x2, offset_y2, color);
    }
}

void draw_aa_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color) {
    bool steep = abs(y2 - y1) > abs(x2 - x1);
    
    if (steep) {
        std::swap(x1, y1);
        std::swap(x2, y2);
    }
    
    if (x1 > x2) {
        std::swap(x1, x2);
        std::swap(y1, y2);
    }
    
    int dx = x2 - x1;
    int dy = y2 - y1;
    float gradient = (dx == 0) ? 1.0f : static_cast<float>(dy) / dx;
    
    float xend = round(x1);
    float yend = y1 + gradient * (xend - x1);
    float xgap = 1.0f - fmod(x1 + 0.5f, 1.0f);
    
    int xpxl1 = static_cast<int>(xend);
    int ypxl1 = static_cast<int>(yend);
    
    if (steep) {
        blend_pixel(image, ypxl1, xpxl1, color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, ypxl1 + 1, xpxl1, color, fmod(yend, 1.0f) * xgap);
    } else {
        blend_pixel(image, xpxl1, ypxl1, color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, xpxl1, ypxl1 + 1, color, fmod(yend, 1.0f) * xgap);
    }
    
    float intery = yend + gradient;
    
    xend = round(x2);
    yend = y2 + gradient * (xend - x2);
    xgap = fmod(x2 + 0.5f, 1.0f);
    
    int xpxl2 = static_cast<int>(xend);
    int ypxl2 = static_cast<int>(yend);
    
    if (steep) {
        blend_pixel(image, ypxl2, xpxl2, color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, ypxl2 + 1, xpxl2, color, fmod(yend, 1.0f) * xgap);
    } else {
        blend_pixel(image, xpxl2, ypxl2, color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, xpxl2, ypxl2 + 1, color, fmod(yend, 1.0f) * xgap);
    }
    
    for (int x = xpxl1 + 1; x < xpxl2; x++) {
        int y = static_cast<int>(intery);
        
        if (steep) {
            blend_pixel(image, y, x, color, 1.0f - fmod(intery, 1.0f));
            blend_pixel(image, y + 1, x, color, fmod(intery, 1.0f));
        } else {
            blend_pixel(image, x, y, color, 1.0f - fmod(intery, 1.0f));
            blend_pixel(image, x, y + 1, color, fmod(intery, 1.0f));
        }
        
        intery += gradient;
    }
}

void draw_thick_aa_line(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color, int thickness) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    
    float line_length = sqrt(dx * dx + dy * dy);
    if (line_length < 0.001f) {
        blend_pixel(image, x1, y1, color, 1.0f);
        return;
    }
    
    float nx = -dy / line_length;
    float ny = dx / line_length;
    
    for (int i = -(thickness-1)/2; i <= thickness/2; i++) {
        int offset_x1 = static_cast<int>(x1 + i * nx);
        int offset_y1 = static_cast<int>(y1 + i * ny);
        int offset_x2 = static_cast<int>(x2 + i * nx);
        int offset_y2 = static_cast<int>(y2 + i * ny);
        
        draw_aa_line(image, offset_x1, offset_y1, offset_x2, offset_y2, color);
    }
}

void draw_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    
    int start_x = x1;
    int start_y = y1;
    
    while (true) {
        float progress;
        if (dx == 0 && dy == 0) {
            progress = 0.0f;
        } else if (dx > dy) {
            progress = dx > 0 ? (float)abs(x1 - start_x) / dx : 0.0f;
        } else {
            progress = dy > 0 ? (float)abs(y1 - start_y) / dy : 0.0f;
        }
        
        RGBColor inter_color;
        inter_color.r = (unsigned char)(color1.r * (1 - progress) + color2.r * progress);
        inter_color.g = (unsigned char)(color1.g * (1 - progress) + color2.g * progress);
        inter_color.b = (unsigned char)(color1.b * (1 - progress) + color2.b * progress);
        
        set_pixel(image, x1, y1, inter_color);
        
        if (x1 == x2 && y1 == y2) break;
        
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void draw_thick_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2, int thickness) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    
    float line_length = sqrt(dx * dx + dy * dy);
    if (line_length < 0.001f) {
        set_pixel(image, x1, y1, color1);
        return;
    }
    
    float nx = -sy * (thickness / 2.0f) / line_length;
    float ny = sx * (thickness / 2.0f) / line_length;
    
    for (int i = -(thickness-1)/2; i <= thickness/2; i++) {
        int offset_x1 = static_cast<int>(x1 + i * nx);
        int offset_y1 = static_cast<int>(y1 + i * ny);
        int offset_x2 = static_cast<int>(x2 + i * nx);
        int offset_y2 = static_cast<int>(y2 + i * ny);
        
        draw_line_inter(image, offset_x1, offset_y1, offset_x2, offset_y2, color1, color2);
    }
}

void draw_aa_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2) {
    bool steep = abs(y2 - y1) > abs(x2 - x1);
    
    if (steep) {
        std::swap(x1, y1);
        std::swap(x2, y2);
    }
    
    bool reversed = false;
    if (x1 > x2) {
        std::swap(x1, x2);
        std::swap(y1, y2);
        reversed = true;
    }
    
    int dx = x2 - x1;
    int dy = y2 - y1;
    float gradient = (dx == 0) ? 1.0f : static_cast<float>(dy) / dx;
    
    float xend = round(x1);
    float yend = y1 + gradient * (xend - x1);
    float xgap = 1.0f - fmod(x1 + 0.5f, 1.0f);
    
    int xpxl1 = static_cast<int>(xend);
    int ypxl1 = static_cast<int>(yend);
    
    float progress = reversed ? 1.0f : 0.0f;
    
    RGBColor inter_color;
    inter_color.r = static_cast<unsigned char>(color1.r * (1 - progress) + color2.r * progress);
    inter_color.g = static_cast<unsigned char>(color1.g * (1 - progress) + color2.g * progress);
    inter_color.b = static_cast<unsigned char>(color1.b * (1 - progress) + color2.b * progress);
    
    if (steep) {
        blend_pixel(image, ypxl1, xpxl1, inter_color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, ypxl1 + 1, xpxl1, inter_color, fmod(yend, 1.0f) * xgap);
    } else {
        blend_pixel(image, xpxl1, ypxl1, inter_color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, xpxl1, ypxl1 + 1, inter_color, fmod(yend, 1.0f) * xgap);
    }
    
    float intery = yend + gradient;
    
    xend = round(x2);
    yend = y2 + gradient * (xend - x2);
    xgap = fmod(x2 + 0.5f, 1.0f);
    
    int xpxl2 = static_cast<int>(xend);
    int ypxl2 = static_cast<int>(yend);
    
    progress = reversed ? 0.0f : 1.0f;
    
    inter_color.r = static_cast<unsigned char>(color1.r * (1 - progress) + color2.r * progress);
    inter_color.g = static_cast<unsigned char>(color1.g * (1 - progress) + color2.g * progress);
    inter_color.b = static_cast<unsigned char>(color1.b * (1 - progress) + color2.b * progress);
    
    if (steep) {
        blend_pixel(image, ypxl2, xpxl2, inter_color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, ypxl2 + 1, xpxl2, inter_color, fmod(yend, 1.0f) * xgap);
    } else {
        blend_pixel(image, xpxl2, ypxl2, inter_color, (1.0f - fmod(yend, 1.0f)) * xgap);
        blend_pixel(image, xpxl2, ypxl2 + 1, inter_color, fmod(yend, 1.0f) * xgap);
    }
    
    for (int x = xpxl1 + 1; x < xpxl2; x++) {
        progress = static_cast<float>(x - xpxl1) / (xpxl2 - xpxl1);
        if (reversed) progress = 1.0f - progress;
        
        inter_color.r = static_cast<unsigned char>(color1.r * (1 - progress) + color2.r * progress);
        inter_color.g = static_cast<unsigned char>(color1.g * (1 - progress) + color2.g * progress);
        inter_color.b = static_cast<unsigned char>(color1.b * (1 - progress) + color2.b * progress);
        
        int y = static_cast<int>(intery);
        
        if (steep) {
            blend_pixel(image, y, x, inter_color, 1.0f - fmod(intery, 1.0f));
            blend_pixel(image, y + 1, x, inter_color, fmod(intery, 1.0f));
        } else {
            blend_pixel(image, x, y, inter_color, 1.0f - fmod(intery, 1.0f));
            blend_pixel(image, x, y + 1, inter_color, fmod(intery, 1.0f));
        }
        
        intery += gradient;
    }
}

void draw_thick_aa_line_inter(BMPImage* image, int x1, int y1, int x2, int y2, const RGBColor& color1, const RGBColor& color2, int thickness) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    
    float line_length = sqrt(dx * dx + dy * dy);
    if (line_length < 0.001f) {
        blend_pixel(image, x1, y1, color1, 1.0f);
        return;
    }
    
    float nx = -dy / line_length;
    float ny = dx / line_length;
    
    for (int i = -(thickness-1)/2; i <= thickness/2; i++) {
        int offset_x1 = static_cast<int>(x1 + i * nx);
        int offset_y1 = static_cast<int>(y1 + i * ny);
        int offset_x2 = static_cast<int>(x2 + i * nx);
        int offset_y2 = static_cast<int>(y2 + i * ny);
        
        draw_aa_line_inter(image, offset_x1, offset_y1, offset_x2, offset_y2, color1, color2);
    }
}

void Line::draw(BMPImage* image) const {
    draw_simple_line(image, p1.x, p1.y, p2.x, p2.y, color);
}

void Triangle::draw(BMPImage* image) const {
    draw_simple_line(image, v1.x, v1.y, v2.x, v2.y, color);
    draw_simple_line(image, v2.x, v2.y, v3.x, v3.y, color);
    draw_simple_line(image, v3.x, v3.y, v1.x, v1.y, color);
}

void Circle::draw(BMPImage* image) const {
    int x = 0;
    int y = radius;
    int p = 1 - radius;
    
    set_pixel(image, position.x + x, position.y + y, color);
    set_pixel(image, position.x - x, position.y + y, color);
    set_pixel(image, position.x + x, position.y - y, color);
    set_pixel(image, position.x - x, position.y - y, color);
    set_pixel(image, position.x + y, position.y + x, color);
    set_pixel(image, position.x - y, position.y + x, color);
    set_pixel(image, position.x + y, position.y - x, color);
    set_pixel(image, position.x - y, position.y - x, color);
    
    while (x < y) {
        x++;
        if (p < 0) {
            p += 2 * x + 1;
        } else {
            y--;
            p += 2 * (x - y) + 1;
        }
        
        set_pixel(image, position.x + x, position.y + y, color);
        set_pixel(image, position.x - x, position.y + y, color);
        set_pixel(image, position.x + x, position.y - y, color);
        set_pixel(image, position.x - x, position.y - y, color);
        set_pixel(image, position.x + y, position.y + x, color);
        set_pixel(image, position.x - y, position.y + x, color);
        set_pixel(image, position.x + y, position.y - x, color);
        set_pixel(image, position.x - y, position.y - x, color);
    }
}

void Cube::draw(BMPImage* image) const {
}

void Sphere::draw(BMPImage* image) const {
    Circle circle(position, radius, color);
    circle.draw(image);
}

void Plane::draw(BMPImage* image) const {
}
void LightPoint::draw (BMPImage* image) const {
}
