#include "model.h"
#include <cmath>
#include <algorithm> 
#include "shapes.h"
#include "bitmap_operations.h"
#include <iostream>
#include <set>
#include <cfloat>
#include <array>
#include <limits>
#include <cmath>

Camera::Camera() : 
	rotation(), 
	position(), 
	view_angle(0), 
	width(0), 
	height(0) {}

	Camera::Camera(const Rotation& rot, const Translation& pos, int angle, int w, int h) :
		rotation(rot),
		position(pos),
		view_angle(angle),
		width(w),
		height(h) {}

		Camera* create_camera() {
			Rotation rotation(0, 0, -1);
			Point position(500, 350, -1000);


			Camera* camera = new Camera();
			camera->rotation = rotation;
			camera->position = Translation(position.x, position.y, position.z);
			camera->view_angle = 120;
			camera->width = 1000;
			camera->height = 760;
			camera->depth = 10;

			return camera;
		}


World::World() {}

World::~World() {
	// Clean up all objects
	for (Object* obj : objects) {
		delete obj;
	}
	objects.clear();
}

void World::addObject(Object* obj) {
	objects.push_back(obj);
}

void World::removeObject(Object* obj) {
	auto it = std::find(objects.begin(), objects.end(), obj);
	if (it != objects.end()) {
		objects.erase(it);
	}
}

Point World::getLineCubeIntersection(const Line& line, const Cube& cube) {
    Point result(0, 0, 0); // Default no intersection
    float minDist = 1e30f;
    bool foundIntersection = false;
    
    // Define cube planes
    struct CubePlane {
        Vector3D normal;
        float d;
        float minX, maxX, minY, maxY, minZ, maxZ; // Boundaries for the face
    };
    
    // Define the 6 faces of the cube
    CubePlane planes[6] = {
        // Front face (-Z)
        {Vector3D(0, 0, -1), float(cube.position.z),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z)},
         
        // Back face (+Z)
        {Vector3D(0, 0, 1), -float(cube.position.z + cube.length),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z + cube.length), float(cube.position.z + cube.length)},
         
        // Left face (-X)
        {Vector3D(-1, 0, 0), float(cube.position.x),
         float(cube.position.x), float(cube.position.x),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        // Right face (+X)
        {Vector3D(1, 0, 0), -float(cube.position.x + cube.width),
         float(cube.position.x + cube.width), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        // Bottom face (-Y)
        {Vector3D(0, -1, 0), float(cube.position.y),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        // Top face (+Y)
        {Vector3D(0, 1, 0), -float(cube.position.y + cube.height),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y + cube.height), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)}
    };
    
    // Line direction vector
    Vector3D dir;
    dir.x = line.p2.x - line.p1.x;
    dir.y = line.p2.y - line.p1.y;
    dir.z = line.p2.z - line.p1.z;
    
    // For each plane of the cube
    for (int i = 0; i < 6; i++) {
        // Calculate dot product of line direction and plane normal
        float denom = dir.x * planes[i].normal.x + 
                     dir.y * planes[i].normal.y + 
                     dir.z * planes[i].normal.z;
        
        // Skip if line is parallel to plane
        if (fabs(denom) < 0.0001f) continue;
        
        // Calculate t value (parameter along the line)
        float numer = -(planes[i].normal.x * line.p1.x + 
                       planes[i].normal.y * line.p1.y + 
                       planes[i].normal.z * line.p1.z + 
                       planes[i].d);
        
        float t = numer / denom;
        
        // Skip if intersection is behind the ray
        if (t < 0.0001f) continue;
        
        // Calculate intersection point
        Point p;
        p.x = line.p1.x + t * dir.x;
        p.y = line.p1.y + t * dir.y;
        p.z = line.p1.z + t * dir.z;
        
        // Check if point is within the face boundaries
        if (p.x >= planes[i].minX - 0.001f && p.x <= planes[i].maxX + 0.001f &&
            p.y >= planes[i].minY - 0.001f && p.y <= planes[i].maxY + 0.001f &&
            p.z >= planes[i].minZ - 0.001f && p.z <= planes[i].maxZ + 0.001f) {
            
            // Calculate distance from ray origin
            float dist = t * t * (dir.x*dir.x + dir.y*dir.y + dir.z*dir.z);
            
            // Keep if it's the closest intersection
            if (dist < minDist) {
                minDist = dist;
                result = p;
                foundIntersection = true;
            }
        }
    }
    
    // Return the closest intersection or (0,0,0) if none
    return result;
}

Point World::getLinePlaneIntersection(const Line& line, const Plane& plane ) {
	Vector3D lineDirection;
	lineDirection.x = line.p2.x - line.p1.x;
	lineDirection.y = line.p2.y - line.p1.y;
	lineDirection.z = line.p2.z - line.p1.z;
	Vector3D planeNormal = plane.normal;
	//Manually caluclate the dot product
	float dotProduct = lineDirection.x * planeNormal.x + lineDirection.y * planeNormal.y + lineDirection.z * planeNormal.z;
	Point intersection;
	if (dotProduct == 0) 
		return intersection;

	float t = (plane.d - (planeNormal.x * line.p1.x + planeNormal.y * line.p1.y + planeNormal.z * line.p1.z)) / dotProduct;
	intersection.x = line.p1.x + t * lineDirection.x;
	intersection.y = line.p1.y + t * lineDirection.y;
	intersection.z = line.p1.z + t * lineDirection.z;
	return intersection;
}
Point World::getLineSphereIntersection(const Line& line, const Sphere& sphere) {
	Point result;

	// Direction vector of the line
	Vector3D dir;
	dir.x = line.p2.x - line.p1.x;
	dir.y = line.p2.y - line.p1.y;
	dir.z = line.p2.z - line.p1.z;

	// Vector from line start to sphere center
	Vector3D oc;
	oc.x = line.p1.x - sphere.position.x;
	oc.y = line.p1.y - sphere.position.y;
	oc.z = line.p1.z - sphere.position.z;

	// Coefficients for the quadratic equation
	float a = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
	float b = 2.0f * (oc.x * dir.x + oc.y * dir.y + oc.z * dir.z);
	float c = oc.x * oc.x + oc.y * oc.y + oc.z * oc.z - sphere.radius * sphere.radius;

	// Calculate discriminant
	float discriminant = b * b - 4 * a * c;

	// Check if the line intersects the sphere
	if (discriminant < 0) {
		return result; // No intersection
	}

	// Calculate the two possible t values
	float t1 = (-b - sqrt(discriminant)) / (2 * a);
	float t2 = (-b + sqrt(discriminant)) / (2 * a);

	// Choose the smallest positive t value (first intersection)
	float t = (t1 > 0) ? t1 : t2;
	if (t < 0) return result; // Both intersections behind the line's start point

	// Calculate the intersection point
	result.x = line.p1.x + t * dir.x;
	result.y = line.p1.y + t * dir.y;
	result.z = line.p1.z + t * dir.z;

	return result;
}

Vector3D World::getSurfaceNormal(const Line& line, const Plane& plane) {
    return plane.normal;
}

Vector3D World::getSurfaceNormal(const Line& line, const Cube& cube) {
    Point intersection = getLineCubeIntersection(line, cube);
    
    if (intersection.x == 0 && intersection.y == 0 && intersection.z == 0) {
        return Vector3D(0, 0, 0);
    }
    
    struct CubePlane {
        Vector3D normal;
        float d;
        float minX, maxX, minY, maxY, minZ, maxZ;
    };
    
    CubePlane planes[6] = {
        {Vector3D(0, 0, -1), float(cube.position.z),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z)},
         
        {Vector3D(0, 0, 1), -float(cube.position.z + cube.length),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z + cube.length), float(cube.position.z + cube.length)},
         
        {Vector3D(-1, 0, 0), float(cube.position.x),
         float(cube.position.x), float(cube.position.x),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        {Vector3D(1, 0, 0), -float(cube.position.x + cube.width),
         float(cube.position.x + cube.width), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        {Vector3D(0, -1, 0), float(cube.position.y),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y), float(cube.position.y),
         float(cube.position.z), float(cube.position.z + cube.length)},
         
        {Vector3D(0, 1, 0), -float(cube.position.y + cube.height),
         float(cube.position.x), float(cube.position.x + cube.width),
         float(cube.position.y + cube.height), float(cube.position.y + cube.height),
         float(cube.position.z), float(cube.position.z + cube.length)}
    };
    
    const float epsilon = 0.01f;
    
    for (int i = 0; i < 6; i++) {
        if (intersection.x >= planes[i].minX - epsilon && intersection.x <= planes[i].maxX + epsilon &&
            intersection.y >= planes[i].minY - epsilon && intersection.y <= planes[i].maxY + epsilon &&
            intersection.z >= planes[i].minZ - epsilon && intersection.z <= planes[i].maxZ + epsilon) {
            
            // Additional check: point should be very close to the plane
            float distToPlane = abs(planes[i].normal.x * intersection.x + 
                                   planes[i].normal.y * intersection.y + 
                                   planes[i].normal.z * intersection.z + 
                                   planes[i].d);
            
            if (distToPlane < epsilon) {
                return planes[i].normal;
            }
        }
    }
    
    return Vector3D(0, 0, 0);
}

Vector3D World::getSurfaceNormal(const Line& line, const Sphere& sphere) {
    Point intersection = getLineSphereIntersection(line, sphere);
    
    // If no intersection (returned as origin), return zero normal
    if (intersection.x == 0 && intersection.y == 0 && intersection.z == 0) {
        return Vector3D(0, 0, 0);
    }
    
    // Calculate vector from sphere center to intersection point
    Vector3D normal;
    normal.x = intersection.x - sphere.position.x;
    normal.y = intersection.y - sphere.position.y;
    normal.z = intersection.z - sphere.position.z;
    
    // Normalize the vector to get unit normal
    float length = sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    
    if (length > 0.0001f) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    } else {
        // If somehow we get zero length (shouldn't happen), return default
        return Vector3D(0, 0, 1);
    }
    
    return normal;
}



void World::renderLight(BMPImage* image, Camera* camera) {
    // Set the view plane parameters
    int viewPlaneX = camera->position.x;
    int viewPlaneY = camera->position.y;
    int viewPlaneZ = camera->position.z;
    Vector3D viewPlaneNormal = camera->rotation;
    int viewPlaneDistance = camera->depth;
    Plane viewPlane(viewPlaneNormal, viewPlaneDistance, image->width, image->height);
    
    // Generate rays using Fibonacci sphere
    const int numRays = 10000;
    
    // Find light sources
    for (Object* obj : objects) {
        if (LightPoint* light = dynamic_cast<LightPoint*>(obj)) {
            // Golden ratio for Fibonacci sphere
            const float phi = (1.0f + sqrt(5.0f)) / 2.0f;
            
            // Generate rays in all directions from the light
            for (int i = 0; i < numRays; i++) {
                // Calculate point on unit sphere using Fibonacci algorithm
                float y = 1.0f - (i / float(numRays - 1)) * 2.0f; // y goes from 1 to -1
                float radius = sqrt(1.0f - y * y); // radius at y
                float theta = 2.0f * M_PI * i / phi; // Golden angle increment
                
                float x = cos(theta) * radius;
                float z = sin(theta) * radius;
                
                // Create ray (line) from light source in the direction of the point on the sphere
                Point rayEnd(
                    light->position.x + x * 10000,
                    light->position.y + y * 10000,
                    light->position.z + z * 10000
                );
                
                Line ray(light->position, rayEnd);
                
                // Variables to track closest intersection
                bool hasIntersection = false;
                Point closestIntersection;
                float minDistance = 1e30f;
                RGBColor objColor;
                Object* hitObj = nullptr;
                
                // Check for intersections with all objects
                for (Object* sceneObj : objects) {
                    // Skip the light source itself
                    if (sceneObj == light) continue;
                    
                    Point intersection;
                    
                    // Check for cube intersections
                    if (Cube* cube = dynamic_cast<Cube*>(sceneObj)) {
                        intersection = getLineCubeIntersection(ray, *cube);
                        
                        // Check for valid cube intersections
                        float dx = intersection.x - light->position.x;
                        float dy = intersection.y - light->position.y;
                        float dz = intersection.z - light->position.z;
                        float distSq = dx*dx + dy*dy + dz*dz;
                        
                        if (distSq > 0.1f) {  // If not at origin and not too close to light
                            if (distSq < minDistance) {
                                minDistance = distSq;
                                closestIntersection = intersection;
                                hasIntersection = true;
                                objColor = cube->color;
                                hitObj = cube;
                            }
                        }
                    }
                    // Check for sphere intersections
                    else if (Sphere* sphere = dynamic_cast<Sphere*>(sceneObj)) {
                        intersection = getLineSphereIntersection(ray, *sphere);
                        
                        if (intersection.x != 0 || intersection.y != 0 || intersection.z != 0) {
                            float dx = intersection.x - light->position.x;
                            float dy = intersection.y - light->position.y;
                            float dz = intersection.z - light->position.z;
                            float distSq = dx*dx + dy*dy + dz*dz;
                            
                            if (distSq < minDistance) {
                                minDistance = distSq;
                                closestIntersection = intersection;
                                hasIntersection = true;
                                objColor = sphere->color;
                                hitObj = sphere;
                            }
                        }
                    }
                }
                
                // If we found an intersection, show RAY DIRECTION as color
                if (hasIntersection) {
                    // SHOW RAY DIRECTION AS COLOR
                    RGBColor finalColor;
                    finalColor.r = static_cast<unsigned char>((1.0f + x) * 127.5f); // -1..1 -> 0..255
                    finalColor.g = static_cast<unsigned char>((1.0f + y) * 127.5f); // -1..1 -> 0..255
                    finalColor.b = static_cast<unsigned char>(( 1.0f + z) * 127.5f); // -1..1 -> 0..255
										    //
										    //
                    finalColor = blendColor(objColor, finalColor, 0.4 ); // Blend with object color
                    // Project onto view plane
                    Line projectionLine(closestIntersection, Point(viewPlaneX, viewPlaneY, viewPlaneZ));
                    Point viewIntersection = getLinePlaneIntersection(projectionLine, viewPlane);
                    
                    // Check if projected point is within image bounds
                    if (viewIntersection.x >= 0 && viewIntersection.x < image->width && 
                        viewIntersection.y >= 0 && viewIntersection.y < image->height) {
                        set_pixel(image, viewIntersection.x, viewIntersection.y, finalColor);
                    }
                }
            }
        }
    }
}



void World::renderDiffuse(BMPImage* image, Camera* camera) {
}
// void World::renderLight(BMPImage* image, Camera* camera) {
//     // Set the view plane parameters
//     int viewPlaneX = camera->position.x;
//     int viewPlaneY = camera->position.y;
//     int viewPlaneZ = camera->position.z;
//     Vector3D viewPlaneNormal = camera->rotation;
//     int viewPlaneDistance = camera->depth;
//     Plane viewPlane(viewPlaneNormal, viewPlaneDistance, image->width, image->height);
//     
//     // Generate rays using Fibonacci sphere
//     const int numRays = 30000;
//     
//     // Find light sources
//     for (Object* obj : objects) {
//         if (LightPoint* light = dynamic_cast<LightPoint*>(obj)) {
//             // Golden ratio for Fibonacci sphere
//             const float phi = (1.0f + sqrt(5.0f)) / 2.0f;
//             
//             // Generate rays in all directions from the light
//             for (int i = 0; i < numRays; i++) {
//                 // Calculate point on unit sphere using Fibonacci algorithm
//                 float y = 1.0f - (i / float(numRays - 1)) * 2.0f; // y goes from 1 to -1
//                 float radius = sqrt(1.0f - y * y); // radius at y
//                 float theta = 2.0f * M_PI * i / phi; // Golden angle increment
//                 
//                 float x = cos(theta) * radius;
//                 float z = sin(theta) * radius;
//                 
//                 // Create ray (line) from light source in the direction of the point on the sphere
//                 Point rayEnd(
//                     light->position.x + x * 10000,
//                     light->position.y + y * 10000,
//                     light->position.z + z * 10000
//                 );
//                 
//                 Line ray(light->position, rayEnd);
//                 
//                 // Variables to track closest intersection
//                 bool hasIntersection = false;
//                 Point closestIntersection;
//                 float minDistance = 1e30f;
//                 RGBColor intersectionColor = light->color;
//                 
//                 // Check for intersections with all objects
//                 for (Object* sceneObj : objects) {
//                     // Skip the light source itself
//                     if (sceneObj == light) continue;
//                     
//                     Point intersection;
//                     
//                     // Check for cube intersections
//                     if (Cube* cube = dynamic_cast<Cube*>(sceneObj)) {
//                         intersection = getLineCubeIntersection(ray, *cube);
//                         
//                         // A more reliable check for valid cube intersections
//                         float dx = intersection.x - light->position.x;
//                         float dy = intersection.y - light->position.y;
//                         float dz = intersection.z - light->position.z;
//                         float distSq = dx*dx + dy*dy + dz*dz;
//                         
//                         if (distSq > 0.1f) {  // If not at origin and not too close to light
//                             if (distSq < minDistance) {
//                                 minDistance = distSq;
//                                 closestIntersection = intersection;
//                                 hasIntersection = true;
//                                 intersectionColor = cube->color;
//                             }
//                         }
//                     }
//                     // Check for sphere intersections
//                     else if (Sphere* sphere = dynamic_cast<Sphere*>(sceneObj)) {
//                         intersection = getLineSphereIntersection(ray, *sphere);
//                         
//                         // Keep the original sphere intersection check that works
//                         if (intersection.x != 0 || intersection.y != 0 || intersection.z != 0) {
//                             float dx = intersection.x - light->position.x;
//                             float dy = intersection.y - light->position.y;
//                             float dz = intersection.z - light->position.z;
//                             float distSq = dx*dx + dy*dy + dz*dz;
//                             
//                             if (distSq < minDistance) {
//                                 minDistance = distSq;
//                                 closestIntersection = intersection;
//                                 hasIntersection = true;
//                                 intersectionColor = sphere->color;
//                             }
//                         }
//                     }
//                 }
//                 
//                 // If we found an intersection, project it onto view plane and color the pixel
//                 if (hasIntersection) {
//                     Line projectionLine(closestIntersection, Point(viewPlaneX, viewPlaneY, viewPlaneZ));
//                     Point viewIntersection = getLinePlaneIntersection(projectionLine, viewPlane);
//                     
//                     // Check if projected point is within image bounds
//                     if (viewIntersection.x >= 0 && viewIntersection.x < image->width && 
//                         viewIntersection.y >= 0 && viewIntersection.y < image->height) {
//                         // Color the pixel with the intersection object's color
//                         set_pixel(image, viewIntersection.x, viewIntersection.y, intersectionColor);
//                     }
//                 }
//             }
//         }
//     }
// }


void World::renderPerspective(BMPImage* image, Camera* camera) {
    // Set the view plane parameters (similar to renderLight)
    int viewPlaneX = camera->position.x;
    int viewPlaneY = camera->position.y;
    int viewPlaneZ = camera->position.z;
    Vector3D viewPlaneNormal = camera->rotation;
    int viewPlaneDistance = camera->depth;
    Plane viewPlane(viewPlaneNormal, viewPlaneDistance, image->width, image->height);
    
    // Loop through all the objects in the world
    for (Object* obj : objects) {
        if (LightPoint* light = dynamic_cast<LightPoint*>(obj)) {
            // Project point onto view plane by drawing line from point to camera
            Line projectionLine(light->position, Point(viewPlaneX, viewPlaneY, viewPlaneZ));
            Point intersection = getLinePlaneIntersection(projectionLine, viewPlane);
            
            if (intersection.x >= 0 && intersection.x < image->width && 
                intersection.y >= 0 && intersection.y < image->height) {
                set_pixel(image, intersection.x, intersection.y, light->color);
            }
        }
        
        if (Sphere* sphere = dynamic_cast<Sphere*>(obj)) {
            // Number of points to generate on the sphere
            const int numPoints = 50;
            const int K = 6; // Number of nearest neighbors to connect to each point

            // Generate points using Fibonacci sphere algorithm
            std::vector<Point> spherePoints(numPoints);
            std::vector<Point> projectedPoints(numPoints);
            std::vector<bool> isVisible(numPoints, false);

            // Golden ratio
            const float phi = (1.0f + sqrt(5.0f)) / 2.0f;

            // Generate all points on the sphere
            for (int i = 0; i < numPoints; i++) {
                float y = 1.0f - (i / float(numPoints - 1)) * 2.0f; // y goes from 1 to -1
                float radius = sqrt(1.0f - y * y); // radius at y

                float theta = 2.0f * M_PI * i / phi; // Golden angle increment

                float x = cos(theta) * radius;
                float z = sin(theta) * radius;

                // Transform point to sphere's position and scale
                spherePoints[i] = Point(
                    sphere->position.x + x * sphere->radius,
                    sphere->position.y + y * sphere->radius,
                    sphere->position.z + z * sphere->radius
                );

                // Project point onto view plane by drawing line from point to camera
                Line projectionLine(spherePoints[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
                Point intersection = getLinePlaneIntersection(projectionLine, viewPlane);

                // Check if point is visible and within image bounds
                if (intersection.x >= 0 && intersection.x < image->width && 
                    intersection.y >= 0 && intersection.y < image->height) {
                    projectedPoints[i] = Point(intersection.x, intersection.y, 0);
                    isVisible[i] = true;
                }
            }

            // Helper function to calculate Euclidean distance
            auto distance = [](const Point& a, const Point& b) -> float {
                float dx = a.x - b.x;
                float dy = a.y - b.y;
                float dz = a.z - b.z;
                return sqrt(dx*dx + dy*dy + dz*dz);
            };

            // For each visible point, connect to its K nearest neighbors
            std::set<std::pair<int, int>> drawnLines;

            for (int i = 0; i < numPoints; i++) {
                if (!isVisible[i]) continue;

                // Find K nearest neighbors
                std::vector<std::pair<float, int>> distances;
                for (int j = 0; j < numPoints; j++) {
                    if (i != j && isVisible[j]) {
                        float dist = distance(spherePoints[i], spherePoints[j]);
                        distances.push_back({dist, j});
                    }
                }

                // Sort by distance
                std::sort(distances.begin(), distances.end());

                // Connect to K nearest neighbors
                for (int k = 0; k < std::min(K, (int)distances.size()); k++) {
                    int j = distances[k].second;

                    // Ensure we haven't drawn this line already
                    int minIdx = std::min(i, j);
                    int maxIdx = std::max(i, j);
                    std::pair<int, int> linePair(minIdx, maxIdx);

                    if (drawnLines.find(linePair) == drawnLines.end()) {
                        draw_aa_line(
                            image,
                            projectedPoints[i].x, projectedPoints[i].y,
                            projectedPoints[j].x, projectedPoints[j].y,
                            sphere->color
                        );

                        drawnLines.insert(linePair);
                    }
                }
            }
        }

        if (Line* line = dynamic_cast<Line*>(obj)) {
            // Project both endpoints of the line
            Point projectedPoints[2];
            Point linePoints[2] = {line->p1, line->p2};

            for (int i = 0; i < 2; ++i) {
                Line projectionLine(linePoints[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
                Point intersection = getLinePlaneIntersection(projectionLine, viewPlane);

                if (intersection.x >= 0 && intersection.x < image->width && 
                    intersection.y >= 0 && intersection.y < image->height) {
                    projectedPoints[i] = Point(intersection.x, intersection.y, 0);
                    // Optional: mark the endpoints
                    set_pixel(image, intersection.x, intersection.y, line->color);
                }
            }

            // Draw the line using the projected endpoints
            draw_line_inter(image,
                projectedPoints[0].x, projectedPoints[0].y,
                projectedPoints[1].x, projectedPoints[1].y,
                line->color, RGBColor(0, 225, 128));
        }

        if (Cube* cube = dynamic_cast<Cube*>(obj)) {
            Point cubeCorners[8] = {
                Point(cube->position.x, cube->position.y, cube->position.z),
                Point(cube->position.x + cube->width, cube->position.y, cube->position.z),
                Point(cube->position.x, cube->position.y + cube->height, cube->position.z),
                Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z),
                Point(cube->position.x, cube->position.y, cube->position.z + cube->length),
                Point(cube->position.x + cube->width, cube->position.y, cube->position.z + cube->length),
                Point(cube->position.x, cube->position.y + cube->height, cube->position.z + cube->length),
                Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z + cube->length)
            };
            Point projectedCorners[8];
            
            for (int i = 0; i < 8; ++i) {
                // Calculate the intersection with the view plane
                Line line(cubeCorners[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
                Point intersection = getLinePlaneIntersection(line, viewPlane);
                if (intersection.x >= 0 && intersection.x < image->width && intersection.y >= 0 && intersection.y < image->height) {
                    projectedCorners[i] = Point(intersection.x, intersection.y, 0);
                    set_pixel(image, intersection.x, intersection.y, cube->color);
                }
            }

            int edges[12][2] = {
                {0, 1}, {1, 3}, {3, 2}, {2, 0},  // bottom face
                {4, 5}, {5, 7}, {7, 6}, {6, 4},  // top face
                {0, 4}, {1, 5}, {2, 6}, {3, 7}   // vertical edges
            };

            for (int i = 0; i < 12; ++i) {
                int a = edges[i][0];
                int b = edges[i][1];
                draw_aa_line(image,
                    projectedCorners[a].x, projectedCorners[a].y,
                    projectedCorners[b].x, projectedCorners[b].y,
                    cube->color);
            }
        }
    }
}

void World::renderOrtho(BMPImage* image, Camera* camera) {
    // For orthographic projection, we don't use a view plane intersection
    // Instead, we directly map 3D coordinates to 2D screen coordinates
    
    // Normalize view direction
    Vector3D viewDirection = camera->rotation;
    float length = sqrt(viewDirection.x * viewDirection.x + viewDirection.y * viewDirection.y + viewDirection.z * viewDirection.z);
    if (length > 0.001f) {
        viewDirection.x /= length;
        viewDirection.y /= length;
        viewDirection.z /= length;
    }
    
    // Create orthogonal basis vectors for the camera
    Vector3D up(0, 1, 0);  // Assume Y is up
    Vector3D right;
    // right = viewDirection × up
    right.x = viewDirection.y * up.z - viewDirection.z * up.y;
    right.y = viewDirection.z * up.x - viewDirection.x * up.z;
    right.z = viewDirection.x * up.y - viewDirection.y * up.x;
    
    // Normalize right vector
    length = sqrt(right.x * right.x + right.y * right.y + right.z * right.z);
    if (length > 0.001f) {
        right.x /= length;
        right.y /= length;
        right.z /= length;
    }
    
    // Recalculate up vector to ensure orthogonality
    // up = right × viewDirection
    up.x = right.y * viewDirection.z - right.z * viewDirection.y;
    up.y = right.z * viewDirection.x - right.x * viewDirection.z;
    up.z = right.x * viewDirection.y - right.y * viewDirection.x;
    
    // Lambda function to project 3D point to 2D screen coordinates
    auto projectPoint = [&](const Point& worldPoint) -> Point {
        // Translate relative to camera position
        Vector3D relative;
        relative.x = worldPoint.x - camera->position.x;
        relative.y = worldPoint.y - camera->position.y;
        relative.z = worldPoint.z - camera->position.z;
        
        // Project onto camera's right and up vectors (orthographic projection)
        float screenX = relative.x * right.x + relative.y * right.y + relative.z * right.z;
        float screenY = relative.x * up.x + relative.y * up.y + relative.z * up.z;
        
        // Map to screen coordinates (center the view)
        int pixelX = static_cast<int>(screenX + image->width / 2);
        int pixelY = static_cast<int>(screenY + image->height / 2);
        
        return Point(pixelX, pixelY, 0);
    };
    
    // Loop through all the objects in the world
    for (Object* obj : objects) {
        if (LightPoint* light = dynamic_cast<LightPoint*>(obj)) {
            Point projected = projectPoint(light->position);
            
            if (projected.x >= 0 && projected.x < image->width && 
                projected.y >= 0 && projected.y < image->height) {
                set_pixel(image, projected.x, projected.y, light->color);
            }
        }
        
        if (Sphere* sphere = dynamic_cast<Sphere*>(obj)) {
            // Number of points to generate on the sphere
            const int numPoints = 50;
            const int K = 6; // Number of nearest neighbors to connect to each point

            // Generate points using Fibonacci sphere algorithm
            std::vector<Point> spherePoints(numPoints);
            std::vector<Point> projectedPoints(numPoints);
            std::vector<bool> isVisible(numPoints, false);

            // Golden ratio
            const float phi = (1.0f + sqrt(5.0f)) / 2.0f;

            // Generate all points on the sphere
            for (int i = 0; i < numPoints; i++) {
                float y = 1.0f - (i / float(numPoints - 1)) * 2.0f; // y goes from 1 to -1
                float radius = sqrt(1.0f - y * y); // radius at y

                float theta = 2.0f * M_PI * i / phi; // Golden angle increment

                float x = cos(theta) * radius;
                float z = sin(theta) * radius;

                // Transform point to sphere's position and scale
                spherePoints[i] = Point(
                    sphere->position.x + x * sphere->radius,
                    sphere->position.y + y * sphere->radius,
                    sphere->position.z + z * sphere->radius
                );

                // Orthographic projection
                Point projected = projectPoint(spherePoints[i]);

                // Check if point is visible and within image bounds
                if (projected.x >= 0 && projected.x < image->width && 
                    projected.y >= 0 && projected.y < image->height) {
                    projectedPoints[i] = projected;
                    isVisible[i] = true;
                }
            }

            // Helper function to calculate Euclidean distance
            auto distance = [](const Point& a, const Point& b) -> float {
                float dx = a.x - b.x;
                float dy = a.y - b.y;
                float dz = a.z - b.z;
                return sqrt(dx*dx + dy*dy + dz*dz);
            };

            // For each visible point, connect to its K nearest neighbors
            std::set<std::pair<int, int>> drawnLines;

            for (int i = 0; i < numPoints; i++) {
                if (!isVisible[i]) continue;

                // Find K nearest neighbors
                std::vector<std::pair<float, int>> distances;
                for (int j = 0; j < numPoints; j++) {
                    if (i != j && isVisible[j]) {
                        float dist = distance(spherePoints[i], spherePoints[j]);
                        distances.push_back({dist, j});
                    }
                }

                // Sort by distance
                std::sort(distances.begin(), distances.end());

                // Connect to K nearest neighbors
                for (int k = 0; k < std::min(K, (int)distances.size()); k++) {
                    int j = distances[k].second;

                    // Ensure we haven't drawn this line already
                    int minIdx = std::min(i, j);
                    int maxIdx = std::max(i, j);
                    std::pair<int, int> linePair(minIdx, maxIdx);

                    if (drawnLines.find(linePair) == drawnLines.end()) {
                        draw_aa_line(
                            image,
                            projectedPoints[i].x, projectedPoints[i].y,
                            projectedPoints[j].x, projectedPoints[j].y,
                            sphere->color
                        );

                        drawnLines.insert(linePair);
                    }
                }
            }
        }

        if (Line* line = dynamic_cast<Line*>(obj)) {
            // Project both endpoints of the line using orthographic projection
            Point projectedPoints[2];
            Point linePoints[2] = {line->p1, line->p2};

            for (int i = 0; i < 2; ++i) {
                projectedPoints[i] = projectPoint(linePoints[i]);
                
                if (projectedPoints[i].x >= 0 && projectedPoints[i].x < image->width && 
                    projectedPoints[i].y >= 0 && projectedPoints[i].y < image->height) {
                    // Optional: mark the endpoints
                    set_pixel(image, projectedPoints[i].x, projectedPoints[i].y, line->color);
                }
            }

            // Draw the line using the projected endpoints
            draw_line_inter(image,
                projectedPoints[0].x, projectedPoints[0].y,
                projectedPoints[1].x, projectedPoints[1].y,
                line->color, RGBColor(0, 225, 128));
        }

        if (Cube* cube = dynamic_cast<Cube*>(obj)) {
            Point cubeCorners[8] = {
                Point(cube->position.x, cube->position.y, cube->position.z),
                Point(cube->position.x + cube->width, cube->position.y, cube->position.z),
                Point(cube->position.x, cube->position.y + cube->height, cube->position.z),
                Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z),
                Point(cube->position.x, cube->position.y, cube->position.z + cube->length),
                Point(cube->position.x + cube->width, cube->position.y, cube->position.z + cube->length),
                Point(cube->position.x, cube->position.y + cube->height, cube->position.z + cube->length),
                Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z + cube->length)
            };
            Point projectedCorners[8];
            
            for (int i = 0; i < 8; ++i) {
                projectedCorners[i] = projectPoint(cubeCorners[i]);
                
                if (projectedCorners[i].x >= 0 && projectedCorners[i].x < image->width && 
                    projectedCorners[i].y >= 0 && projectedCorners[i].y < image->height) {
                    set_pixel(image, projectedCorners[i].x, projectedCorners[i].y, cube->color);
                }
            }

            int edges[12][2] = {
                {0, 1}, {1, 3}, {3, 2}, {2, 0},  // bottom face
                {4, 5}, {5, 7}, {7, 6}, {6, 4},  // top face
                {0, 4}, {1, 5}, {2, 6}, {3, 7}   // vertical edges
            };

            for (int i = 0; i < 12; ++i) {
                int a = edges[i][0];
                int b = edges[i][1];
                draw_aa_line(image,
                    projectedCorners[a].x, projectedCorners[a].y,
                    projectedCorners[b].x, projectedCorners[b].y,
                    cube->color);
            }
        }
    }
}


// void World::renderOrtho(BMPImage* image, Camera* camera) {
// 	// Set the view plane
// 	int viewPlaneX = camera->position.x;
// 	int viewPlaneY = camera->position.y;
// 	int viewPlaneZ = camera->position.z;
// 	// Set the view plane normal
// 	Vector3D viewPlaneNormal = camera->rotation;
// 	// Set the view plane distance
// 	int viewPlaneDistance = camera->depth;	
// 	// Define Plane for the view plane. 
// 	Plane plane(viewPlaneNormal, viewPlaneDistance, image->width, image->height); 
// 	// Loop through all the objects in the world
// 	for (Object* obj : objects) {
// 		if (LightPoint* light = dynamic_cast<LightPoint*>(obj)) {
// 			set_pixel(image, light->position.x, light->position.y, light->color);
// 			// const int numPoint = 200000
// 			//
// 			// std::vector<Point> spherePoints(numPoints);
// 			// std::vector<Point> projectedPoints(numPoints);
// 			// std::vector<bool> isVisible(numPoints, false);
// 			//
// 			// // Golden ratio
// 			// const float phi = (1.0f + sqrt(5.0f)) / 2.0f;
//
// 			// // Generate all points on the sphere
// 			// for (int i = 0; i < numPoints; i++) {
// 			// 	float y = 1.0f - (i / float(numPoints - 1)) * 2.0f; // y goes from 1 to -1
// 			// 	float radius = sqrt(1.0f - y * y); // radius at y
// 			//
// 			// 	float theta = 2.0f * M_PI * i / phi; // Golden angle increment
// 			//
// 			// 	float x = cos(theta) * radius;
// 			// 	float z = sin(theta) * radius;
// 			//
// 			// 	// Transform point to sphere's position and scale
// 			// 	spherePoints[i] = Point(
// 			// 			sphere->position.x + x * sphere->radius,
// 			// 			sphere->position.y + y * sphere->radius,
// 			// 			sphere->position.z + z * sphere->radius
// 			// 			);
// 			//
// 			// 	// Project point onto view plane
// 			// 	Line projectionLine(spherePoints[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
// 			// 	Point intersection = getLinePlaneIntersection(projectionLine, plane);
// 			// }
//
//
//
//
// 		}
// 		if (Sphere* sphere = dynamic_cast<Sphere*>(obj)) {
// 			// Number of points to generate on the sphere
// 			const int numPoints = 50; // Adjust for desired detail level
// 			const int K = 6; // Number of nearest neighbors to connect to each point
//
// 			// Generate points using Fibonacci sphere algorithm
// 			std::vector<Point> spherePoints(numPoints);
// 			std::vector<Point> projectedPoints(numPoints);
// 			std::vector<bool> isVisible(numPoints, false);
//
// 			// Golden ratio
// 			const float phi = (1.0f + sqrt(5.0f)) / 2.0f;
//
// 			// Generate all points on the sphere
// 			for (int i = 0; i < numPoints; i++) {
// 				float y = 1.0f - (i / float(numPoints - 1)) * 2.0f; // y goes from 1 to -1
// 				float radius = sqrt(1.0f - y * y); // radius at y
//
// 				float theta = 2.0f * M_PI * i / phi; // Golden angle increment
//
// 				float x = cos(theta) * radius;
// 				float z = sin(theta) * radius;
//
// 				// Transform point to sphere's position and scale
// 				spherePoints[i] = Point(
// 						sphere->position.x + x * sphere->radius,
// 						sphere->position.y + y * sphere->radius,
// 						sphere->position.z + z * sphere->radius
// 						);
//
// 				// Project point onto view plane
// 				Line projectionLine(spherePoints[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
// 				Point intersection = getLinePlaneIntersection(projectionLine, plane);
//
// 				// Check if point is visible and within image bounds
// 				if (intersection.x >= 0 && intersection.x < image->width && 
// 						intersection.y >= 0 && intersection.y < image->height) {
// 					projectedPoints[i] = Point(intersection.x, intersection.y, 0);
// 					isVisible[i] = true;
// 				}
// 			}
//
// 			// Helper function to calculate Euclidean distance
// 			auto distance = [](const Point& a, const Point& b) -> float {
// 				float dx = a.x - b.x;
// 				float dy = a.y - b.y;
// 				float dz = a.z - b.z;
// 				return sqrt(dx*dx + dy*dy + dz*dz);
// 			};
//
// 			// For each visible point, connect to its K nearest neighbors
// 			// Use a set to avoid drawing the same line twice
// 			std::set<std::pair<int, int>> drawnLines;
//
// 			for (int i = 0; i < numPoints; i++) {
// 				if (!isVisible[i]) continue;
//
// 				// Find K nearest neighbors
// 				std::vector<std::pair<float, int>> distances;
// 				for (int j = 0; j < numPoints; j++) {
// 					if (i != j && isVisible[j]) {
// 						float dist = distance(spherePoints[i], spherePoints[j]);
// 						distances.push_back({dist, j});
// 					}
// 				}
//
// 				// Sort by distance
// 				std::sort(distances.begin(), distances.end());
//
// 				// Connect to K nearest neighbors
// 				for (int k = 0; k < std::min(K, (int)distances.size()); k++) {
// 					int j = distances[k].second;
//
// 					// Ensure we haven't drawn this line already
// 					int minIdx = std::min(i, j);
// 					int maxIdx = std::max(i, j);
// 					std::pair<int, int> linePair(minIdx, maxIdx);
//
// 					if (drawnLines.find(linePair) == drawnLines.end()) {
// 						draw_aa_line(
// 								image,
// 								projectedPoints[i].x, projectedPoints[i].y,
// 								projectedPoints[j].x, projectedPoints[j].y,
// 								sphere->color
// 							    );
//
// 						drawnLines.insert(linePair);
// 					}
// 				}
// 			}
// 		}
//
//
// 		if (Line* line = dynamic_cast<Line*>(obj)) {
// 			// Project both endpoints of the line
// 			Point projectedPoints[2];
// 			Point linePoints[2] = {line->p1, line->p2};
//
// 			for (int i = 0; i < 2; ++i) {
// 				Line projectionLine(linePoints[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
// 				Point intersection = getLinePlaneIntersection(projectionLine, plane);
//
// 				if (intersection.x >= 0 && intersection.x < image->width && 
// 						intersection.y >= 0 && intersection.y < image->height) {
// 					projectedPoints[i] = Point(intersection.x, intersection.y, 0);
// 					// Optional: mark the endpoints
// 					set_pixel(image, intersection.x, intersection.y, line->color);
// 				}
// 			}
//
// 			// Draw the line using the projected endpoints
// 			draw_line_inter(image,
// 					projectedPoints[0].x, projectedPoints[0].y,
// 					projectedPoints[1].x, projectedPoints[1].y,
// 					line->color, RGBColor(0, 225, 128));
// 		}
//
// 		if (Cube* cube = dynamic_cast<Cube*>(obj)) {
// 			Point cubeCorners[8] = {
// 				Point(cube->position.x, cube->position.y, cube->position.z),
// 				Point(cube->position.x + cube->width, cube->position.y, cube->position.z),
// 				Point(cube->position.x, cube->position.y + cube->height, cube->position.z),
// 				Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z),
// 				Point(cube->position.x, cube->position.y, cube->position.z + cube->length),
// 				Point(cube->position.x + cube->width, cube->position.y, cube->position.z + cube->length),
// 				Point(cube->position.x, cube->position.y + cube->height, cube->position.z + cube->length),
// 				Point(cube->position.x + cube->width, cube->position.y + cube->height, cube->position.z + cube->length)
// 			};
// 			Point projectedCorners[8];
// 			for (int i = 0; i < 8; ++i) {
// 				// Calculate the intersection with the view plane
// 				std::cout << "Cube corner: " << cubeCorners[i].x << ", " << cubeCorners[i].y << ", " << cubeCorners[i].z << std::endl;
// 				Line line(cubeCorners[i], Point(viewPlaneX, viewPlaneY, viewPlaneZ));
// 				Point intersection = getLinePlaneIntersection(line, plane);
// 				if (intersection.x >= 0 && intersection.x < image->width && intersection.y >= 0 && intersection.y < image->height) {
// 					std::cout << "Intersection: " << intersection.x << ", " << intersection.y << ", " << intersection.z << std::endl;
// 					projectedCorners[i] = Point(intersection.x, intersection.y, 0);
// 					set_pixel(image, intersection.x, intersection.y, cube->color);
// 				}
//
// 			}
//
// 			int edges[12][2] = {
// 				{0, 1}, {1, 3}, {3, 2}, {2, 0},  // bottom face
// 				{4, 5}, {5, 7}, {7, 6}, {6, 4},  // top face
// 				{0, 4}, {1, 5}, {2, 6}, {3, 7}   // vertical edges
// 			};
//
// 			for (int i = 0; i < 12; ++i) {
// 				int a = edges[i][0];
// 				int b = edges[i][1];
// 				draw_aa_line(image,
// 						projectedCorners[a].x, projectedCorners[a].y,
// 						projectedCorners[b].x, projectedCorners[b].y,
// 						cube->color);
// 			}
//
//
//
// 		}
//
// 	}
//
//
//
//
//
// }





