#include "bitmap_operations.h"
#include "shapes.h"
#include "model.h"

#include <iostream>
#include <thread>
#include <chrono>

#include <termios.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// Keyboard helpers (unchanged)
// ─────────────────────────────────────────────────────────────────────────────
namespace kb {
    inline void enableRaw()
    {
        static bool enabled = false;
        if (enabled) return;

        termios t{};
        tcgetattr(STDIN_FILENO, &t);
        t.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &t);

        int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);

        enabled = true;
    }

    inline bool kbhit()
    {
        enableRaw();
        int bytes{};
        ioctl(STDIN_FILENO, FIONREAD, &bytes);
        return bytes > 0;
    }

    inline int getch()
    {
        unsigned char ch;
        return read(STDIN_FILENO, &ch, 1) == 1 ? ch : -1;
    }
}

Camera* create_camera();

//──────────────────────────────────────────────────────────────────────────────
// Main – builds an "interesting" scene with 4 cubes, 2 spheres, 2 lights
//──────────────────────────────────────────────────────────────────────────────
int main()
{
    // 24‑bit 1000×760 render target
    BMPImage* image = create_bmp(1000, 760, 24);
    World world;

    // ── Geometry ─────────────────────────────────────────────────────────‖
    // 4 pastel‑toned cubes arranged on a diamond grid
    Cube* cube1 = new Cube(Point(200, 400,  50), 80, 80, 1000, RGBColor(240, 128, 128)); // Light Coral
    Cube* cube2 = new Cube(Point(600, 400,  50), 80, 80, 1000, RGBColor( 32, 178, 170)); // Light Sea‑Green
    Cube* cube3 = new Cube(Point(200, 700,  50), 80, 80, 1000, RGBColor(100, 149, 237)); // Cornflower Blue
    Cube* cube4 = new Cube(Point(600, 700,  50), 80, 80, 1000, RGBColor(255, 215,   0)); // Gold

    // 2 glossy spheres floating above the cubes
    Sphere* sphere1 = new Sphere(Point(400, 350, 200), 150, RGBColor(221, 160, 221));    // Plum
    Sphere* sphere2 = new Sphere(Point(400, 650, 150), 100, RGBColor(127, 255, 212));    // Aquamarine

    // ── Lighting ─────────────────────────────────────────────────────────‖
    LightPoint* keyLight  = new LightPoint(Point(400, 150, -100), RGBColor(255, 255, 255)); // white key light
    LightPoint* fillLight = new LightPoint(Point(800, 600,   50), RGBColor(200, 180, 255)); // lavender fill light

    // ── Assemble world ───────────────────────────────────────────────────‖
    world.addObject(cube1);   world.addObject(cube2);
    world.addObject(cube3);   world.addObject(cube4);
    world.addObject(sphere1); world.addObject(sphere2);
    world.addObject(keyLight);world.addObject(fillLight);

    // ── Camera and interactive loop (identical to original) ─────────────‖
    Camera* camera = create_camera();

    constexpr int  STEP  = 10;      // movement delta
    constexpr auto DELAY = std::chrono::milliseconds(30); // ≈33 fps
    bool running = true;

    while (running)
    {
        bool moved = false;

    #ifdef _WIN32
        if (_kbhit())
        {
            int ch = _getch();
            if (ch == 0 || ch == 224)           // arrow prefix on Windows
            {
                ch = _getch();
                switch (ch)
                {
                    case 72: camera->position.y -= STEP; moved = true; break; // ↑
                    case 80: camera->position.y += STEP; moved = true; break; // ↓
                    case 75: camera->position.x -= STEP; moved = true; break; // ←
                    case 77: camera->position.x += STEP; moved = true; break; // →
                }
            }
            else
            {
                switch (ch)
                {
                    case 'w': case 'W': camera->position.z += STEP; moved = true; break;
                    case 's': case 'S': camera->position.z -= STEP; moved = true; break;
                    case 'q': case 'Q': running = false;              break;
                }
            }
        }
    #else   // ---------------- POSIX -----------------
        using namespace kb;
        if (kbhit())
        {
            int ch = getch();
            if (ch == 27 && getch() == '[')     // ESC [
            {
                ch = getch();
                switch (ch)
                {
                    case 'A': camera->position.y -= STEP; moved = true; break; // ↑
                    case 'B': camera->position.y += STEP; moved = true; break; // ↓
                    case 'D': camera->position.x -= STEP; moved = true; break; // ←
                    case 'C': camera->position.x += STEP; moved = true; break; // →
                }
            }
            else
            {
                switch (ch)
                {
                    case 'w': case 'W': camera->position.z += STEP; moved = true; break;
                    case 's': case 'S': camera->position.z -= STEP; moved = true; break;
                    case 'q': case 'Q': running = false;              break;
                }
            }
        }
    #endif

        if (moved)
        {
            clear_bmp(image);
            // world.renderDiffuse(image, camera);
            world.renderLight(image, camera);
            // world.renderOrtho(image, camera);
	    world.renderPerspective(image, camera);
            write_bmp("output.bmp", image);
            std::cout << "\rCamera: ("
                      << camera->position.x << ", "
                      << camera->position.y << ", "
                      << camera->position.z << ")   " << std::flush;
        }

        std::this_thread::sleep_for(DELAY);
    }

    // ── Cleanup ──────────────────────────────────────────────────────────‖
    free_bmp(image);
    delete camera;   // World destructor frees objects
    std::cout << "\nBye!\n";
    return 0;
}
