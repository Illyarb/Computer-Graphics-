#ifndef DICOOR_H
#define DICOOR_H

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <vector>

#pragma pack(push, 1) 

typedef struct {
    uint16_t signature;      // 'BM'
    uint32_t fileSize;       // Size of the BMP file in bytes
    uint16_t reserved1;      // Reserved, must be 0
    uint16_t reserved2;      // Reserved, must be 0
    uint32_t dataOffset;     // Offset to the start of image data
} BMPFileHeader;

typedef struct {
    uint32_t headerSize;     // Size of this header (40 bytes)
    int32_t  width;          // Width of the image
    int32_t  height;         // Height of the image
    uint16_t planes;         // Number of color planes (must be 1)
    uint16_t bitsPerPixel;   // Number of bits per pixel
    uint32_t compression;    // Compression method (0 = uncompressed)
    uint32_t imageSize;      // Size of the image data
    int32_t  xPixelsPerMeter;// Horizontal resolution
    int32_t  yPixelsPerMeter;// Vertical resolution
    uint32_t colorsUsed;     // Number of colors in the palette
    uint32_t colorsImportant;// Number of important colors
} BMPInfoHeader;

#pragma pack(pop)

class Vector3D {
public:
    Vector3D() : x(0), y(0), z(0) {}
    Vector3D(int xVal, int yVal, int zVal) : x(xVal), y(yVal), z(zVal) {}
    
    int x;
    int y;
    int z;
};

class Point : public Vector3D {
public:
    Point() : Vector3D() {}
    Point(int xVal, int yVal, int zVal) : Vector3D(xVal, yVal, zVal) {}
};

class Rotation : public Vector3D {
public:
    Rotation() : Vector3D() {}
    Rotation(int xVal, int yVal, int zVal) : Vector3D(xVal, yVal, zVal) {}
};

class Translation : public Vector3D {
public:
    Translation() : Vector3D() {}
    Translation(int xVal, int yVal, int zVal) : Vector3D(xVal, yVal, zVal) {}
};

class RGBColor {
public:
    RGBColor() : r(0), g(0), b(0) {}
    RGBColor(unsigned char red, unsigned char green, unsigned char blue) 
        : r(red), g(green), b(blue) {}
    
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

class BMPImage {
public:
    BMPImage(int w, int h, int bpp);
    ~BMPImage();
    
    int width;
    int height;
    int bytesPerPixel;
    unsigned char *data;
};

class Object {
public:
    Object() : position(), rotation(), color() {}
    Object(const Point& pos) : position(pos), rotation(), color() {}
    Object(const Point& pos, const Rotation& rot) 
        : position(pos), rotation(rot), color() {}
    Object(const Point& pos, const Rotation& rot, const RGBColor& col) 
        : position(pos), rotation(rot), color(col) {}
    
    virtual ~Object() {}
    
    virtual void draw(BMPImage* image) const = 0;
    
    Point position;
    Rotation rotation;
    RGBColor color;
};

class Line : public Object {
public:
    Line() : Object(), p1(), p2() {}
    Line(const Point& point1, const Point& point2) 
        : Object(), p1(point1), p2(point2) {}
    Line(const Point& point1, const Point& point2, const RGBColor& col) 
        : Object(Point(), Rotation(), col), p1(point1), p2(point2) {}
    
    void draw(BMPImage* image) const override;
    
    Point p1;
    Point p2;
};

class Triangle : public Object {
public:
    Triangle() : Object(), v1(), v2(), v3() {}
    Triangle(const Point& p1, const Point& p2, const Point& p3) 
        : Object(), v1(p1), v2(p2), v3(p3) {}
    Triangle(const Point& p1, const Point& p2, const Point& p3, const RGBColor& col) 
        : Object(Point(), Rotation(), col), v1(p1), v2(p2), v3(p3) {}
    
    void draw(BMPImage* image) const override;
    
    Point v1;
    Point v2;
    Point v3;
};

class Circle : public Object {
public:
    Circle() : Object(), radius(0) {}
    Circle(const Point& c, int r) : Object(c), radius(r) {}
    Circle(const Point& c, int r, const RGBColor& col) 
        : Object(c, Rotation(), col), radius(r) {}
    
    void draw(BMPImage* image) const override;
    
    int radius;
};

class LightPoint : public Object {
public:
	LightPoint() : Object(), position(), color() {}
	LightPoint(const Point& pos, const RGBColor& col) 
		: Object(pos), position(pos), color(col) {}
	void draw(BMPImage* image) const override;

	Point position;
	RGBColor color;
};

	

class Cube : public Object {
public:
    Cube() : Object(), height(0), width(0), length(0) {}
    Cube(int h, int w, int l) : Object(), height(h), width(w), length(l) {}
    Cube(const Point& pos, int h, int w, int l) 
        : Object(pos), height(h), width(w), length(l) {}
    Cube(const Point& pos, int h, int w, int l, const RGBColor& col) 
        : Object(pos, Rotation(), col), height(h), width(w), length(l) {}
    
    void draw(BMPImage* image) const override;
    
    int height;
    int width;
    int length;
};

class Sphere : public Object {
public:
    Sphere() : Object(), radius(0) {}
    Sphere(const Point& c, int r) : Object(c), radius(r) {}
    Sphere(const Point& c, int r, const RGBColor& col) 
        : Object(c, Rotation(), col), radius(r) {}
    
    void draw(BMPImage* image) const override;
    
    int radius;
};

class  Plane : public Object {
public:
    Plane() : Object(), normal(), d(0) {}
    // Plane(const Vector3D& n, int dVal) : Object(), normal(n), d(dVal) {}
    Plane(const Vector3D& n, int dVal, int width, int height) 
	: Object(Point(), Rotation(), RGBColor()), normal(n), d(dVal) {}
 //    Plane(const Vector3D& n, int dVal, const RGBColor& col) 
	// : Object(Point(), Rotation(), col), normal(n), d(dVal) {}
    void draw(BMPImage* image) const override;
    Vector3D normal;
    int d;
};


#endif
