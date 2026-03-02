#ifndef MODEL_H
#define MODEL_H

#include "dicoor.h"
#include <vector>

// Camera class
class Camera {
public:
    Camera();
    Camera(const Rotation& rot, const Translation& pos, int angle, int w, int h);
    
    Rotation rotation;
    Translation position;
    int view_angle;
    int width;
    int height;
    int depth;
};

class World {
public:
    World();
    ~World();
    
    void addObject(Object* obj);
    void removeObject(Object* obj);
    void renderOrtho(BMPImage* image, Camera* camera);
    void renderLight(BMPImage* image, Camera* camera) ;
    void renderDiffuse(BMPImage* image, Camera* camera) ;
    void renderPerspective(BMPImage* image, Camera* camera) ;

    Point getLineIntersection(const Line& line1, const Line& line2);
    Point getLinePlaneIntersection(const Line& line, const Plane& plane);
    Point getLineCubeIntersection(const Line& line, const Cube& cube);
    Point getLineSphereIntersection(const Line& line, const Sphere& sphere) ;
    Vector3D getSurfaceNormal(const Line& line, const Plane& plane);
    Vector3D getSurfaceNormal(const Line& line, const Cube& cube);
    Vector3D getSurfaceNormal(const Line& line, const Sphere& sphere);

    // Point World::getLineSphereIntersection(const Line& line, const Plane& plane);
    
private:
    std::vector<Object*> objects;
};




Camera* create_camera();
void ortho_project(Camera* camera, BMPImage* image, const Cube& cube);

#endif // MODEL_H
