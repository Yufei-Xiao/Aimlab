#ifndef BACKGROUND_H
#define BACKGROUND_H
#include <SFML/Graphics.hpp>
#include <cmath>
#include <vector>

class Background {
public:
    int winWidth;
    int winHeight;

    // Camera properties
    float cameraYaw = 0.f;      // Left-right rotation in radians
    float cameraPitch = 0.f;    // Up-down rotation in radians

    // Sensitivity settings (similar to real FPS games)
    float mouseDPI = 800.f;     // Assumed mouse DPI (user should set this to their actual DPI)
    float gameSensitivity = 0.35f; // In-game sensitivity multiplier (like Valorant/CS:GO)
    float cm360 = 30.f;         // Alternative: centimeters for 360° turn (lower = higher sens)
    bool useCm360 = false;      // Toggle between sensitivity or cm/360 mode

    float smoothing = 0.0f;    // Camera smoothing factor (0.0 = no smoothing, 0.3 = heavy smoothing)
                                 // Keep between 0.0-0.3 for good feel

    // Track previous mouse position for delta calculation
    int lastMouseX = -1;
    int lastMouseY = -1;

    // Room properties
    float fov = 75.f;          // Field of view in degrees
    float roomSize = 1000.f;   // Virtual room size

public:
    Background(int width, int height)
        : winWidth(width), winHeight(height) {}

    void updateCamera(int mouseX, int mouseY) {
        // Only update if mouse is in bounds
        if (mouseX < 0 || mouseX > winWidth || mouseY < 0 || mouseY > winHeight) {
            return;
        }

        // Initialize last position on first call
        if (lastMouseX == -1) {
            lastMouseX = mouseX;
            lastMouseY = mouseY;
            return;
        }

        // Calculate mouse movement in pixels
        int deltaX = mouseX - lastMouseX;
        int deltaY = mouseY - lastMouseY;

        // Skip update if mouse hasn't moved (optimization)
        if (deltaX == 0 && deltaY == 0) {
            return;
        }

        lastMouseX = mouseX;
        lastMouseY = mouseY;

        // Convert pixel movement to rotation
        float targetYawDelta, targetPitchDelta;

        if (useCm360) {
            // cm/360 mode (like many pro players use)
            // Calculate based on physical mouse movement
            float inchesPerDot = 1.0f / mouseDPI;
            float cmPerDot = inchesPerDot * 2.54f;
            float dotsFor360 = cm360 / cmPerDot;
            float degreesPerDot = 360.f / dotsFor360;

            targetYawDelta = deltaX * degreesPerDot * (3.14159f / 180.f);
            targetPitchDelta = deltaY * degreesPerDot * (3.14159f / 180.f);
        } else {
            // Game sensitivity mode (like Valorant/CS:GO)
            // Higher sensitivity = more rotation per pixel
            float pixelToRadians = gameSensitivity * 0.002f;
            targetYawDelta = deltaX * pixelToRadians;
            targetPitchDelta = deltaY * pixelToRadians;
        }

        // Apply rotation (full delta for responsive feel)
        // Smoothing is applied to the interpolation, not the delta itself
        if (smoothing > 0.0f) {
            // Smooth camera movement
            float targetYaw = cameraYaw + targetYawDelta;
            float targetPitch = cameraPitch + targetPitchDelta;

            cameraYaw += (targetYaw - cameraYaw) * (1.0f - smoothing);
            cameraPitch += (targetPitch - cameraPitch) * (1.0f - smoothing);
        } else {
            // No smoothing - instant response
            cameraYaw += targetYawDelta;
            cameraPitch += targetPitchDelta;
        }

        // Symmetric Aim Lab–style yaw limit
        float maxYaw = 1.2f; // ~69 degrees
        if (cameraYaw >  maxYaw) cameraYaw =  maxYaw;
        if (cameraYaw < -maxYaw) cameraYaw = -maxYaw;


        // Clamp pitch to prevent looking too far up/down
        float maxPitch = 1.8f; // degrees
        if (cameraPitch > maxPitch) cameraPitch = maxPitch;
        if (cameraPitch < -maxPitch) cameraPitch = -maxPitch;
    }

    void draw(sf::RenderWindow& window) {
        drawSky(window);
        drawRoom(window);
        drawFloorGrid(window);
        drawAtmosphere(window);
        drawCrosshair(window);
    }

private:
    sf::Vector2f project3DTo2D(float x, float y, float z) {
        // Apply camera rotation
        float cosYaw = std::cos(cameraYaw);
        float sinYaw = std::sin(cameraYaw);
        float cosPitch = std::cos(cameraPitch);
        float sinPitch = std::sin(cameraPitch);

        // Rotate around Y axis (yaw)
        float rx = x * cosYaw - z * sinYaw;
        float rz = x * sinYaw + z * cosYaw;

        // Rotate around X axis (pitch)
        float ry = y * cosPitch - rz * sinPitch;
        rz = y * sinPitch + rz * cosPitch;

        // Perspective projection
        float fovScale = 1.0f / std::tan(fov * 0.5f * 3.14159f / 180.f);
        if (rz < 0.1f) rz = 0.1f; // Avoid division by zero

        float screenX = winWidth / 2.f + (rx / rz) * winHeight * fovScale;
        float screenY = winHeight / 2.f + (ry / rz) * winHeight * fovScale;

        return sf::Vector2f(screenX, screenY);
    }

    void drawSky(sf::RenderWindow& window) {
        // Gradient sky
        sf::VertexArray gradient(sf::PrimitiveType::Triangles, 6);
        // First triangle
        gradient[0].position = sf::Vector2f(0.f, 0.f);
        gradient[0].color = sf::Color(15, 20, 45);
        gradient[1].position = sf::Vector2f(static_cast<float>(winWidth), 0.f);
        gradient[1].color = sf::Color(15, 20, 45);
        gradient[2].position = sf::Vector2f(0.f, static_cast<float>(winHeight));
        gradient[2].color = sf::Color(25, 35, 65);
        // Second triangle
        gradient[3].position = sf::Vector2f(static_cast<float>(winWidth), 0.f);
        gradient[3].color = sf::Color(15, 20, 45);
        gradient[4].position = sf::Vector2f(static_cast<float>(winWidth), static_cast<float>(winHeight));
        gradient[4].color = sf::Color(25, 35, 65);
        gradient[5].position = sf::Vector2f(0.f, static_cast<float>(winHeight));
        gradient[5].color = sf::Color(25, 35, 65);
        window.draw(gradient);
    }

    void drawRoom(sf::RenderWindow& window) {
        float depth = roomSize;
        float width = roomSize;
        float height = roomSize * 0.6f;
        float nearPlane=50.0f;
        // Define room corners in 3D
        std::vector<sf::Vector3f> corners = {
            // Back wall corners
            {-width/2, -height/2, depth},  // 0: top-left
            {width/2, -height/2, depth},   // 1: top-right
            {width/2, height/2, depth},    // 2: bottom-right
            {-width/2, height/2, depth},   // 3: bottom-left
            // Front (camera position, for side walls)
            {-width/2, -height/2, nearPlane},      // 4
            {width/2, -height/2, nearPlane},       // 5
            {width/2, height/2, nearPlane},        // 6
            {-width/2, height/2, nearPlane}        // 7
        };

        // Project to 2D
        std::vector<sf::Vector2f> points;
        for (const auto& corner : corners) {
            points.push_back(project3DTo2D(corner.x, corner.y, corner.z));
        }

        // Draw back wall
        sf::ConvexShape backWall(4);
        backWall.setPoint(0, points[0]);
        backWall.setPoint(1, points[1]);
        backWall.setPoint(2, points[2]);
        backWall.setPoint(3, points[3]);
        backWall.setFillColor(sf::Color(40, 50, 80));
        window.draw(backWall);

        // Draw left wall
        sf::ConvexShape leftWall(4);
        leftWall.setPoint(0, points[4]);
        leftWall.setPoint(1, points[0]);
        leftWall.setPoint(2, points[3]);
        leftWall.setPoint(3, points[7]);
        leftWall.setFillColor(sf::Color(30, 40, 70));
        window.draw(leftWall);

        // Draw right wall
        sf::ConvexShape rightWall(4);
        rightWall.setPoint(0, points[1]);
        rightWall.setPoint(1, points[5]);
        rightWall.setPoint(2, points[6]);
        rightWall.setPoint(3, points[2]);
        rightWall.setFillColor(sf::Color(50, 60, 90));
        window.draw(rightWall);

        // Draw floor
        sf::ConvexShape floor(4);
        floor.setPoint(0, points[7]);
        floor.setPoint(1, points[3]);
        floor.setPoint(2, points[2]);
        floor.setPoint(3, points[6]);
        floor.setFillColor(sf::Color(25, 35, 60));
        window.draw(floor);

        // Draw ceiling
        sf::ConvexShape ceiling(4);
        ceiling.setPoint(0, points[4]);
        ceiling.setPoint(1, points[5]);
        ceiling.setPoint(2, points[1]);
        ceiling.setPoint(3, points[0]);
        ceiling.setFillColor(sf::Color(20, 30, 55));
        window.draw(ceiling);
    }

    void drawFloorGrid(sf::RenderWindow& window) {
        float depth = roomSize;
        float width = roomSize;
        float floorY = roomSize * 0.3f;

        int gridLines = 10;

        // Horizontal grid lines (going into depth)
        for (int i = 0; i <= gridLines; i++) {
            float z = (i / float(gridLines)) * depth;

            sf::Vector2f left = project3DTo2D(-width/2, floorY, z);
            sf::Vector2f right = project3DTo2D(width/2, floorY, z);

            sf::Vertex line[2];
            line[0].position = left;
            line[0].color = sf::Color(80, 120, 180, 120 - i * 8);
            line[1].position = right;
            line[1].color = sf::Color(80, 120, 180, 120 - i * 8);
            window.draw(line, 2, sf::PrimitiveType::Lines);
        }

        // Vertical grid lines (left to right)
        for (int i = 0; i <= gridLines; i++) {
            float x = -width/2 + (i / float(gridLines)) * width;

            sf::Vector2f front = project3DTo2D(x, floorY, 0);
            sf::Vector2f back = project3DTo2D(x, floorY, depth);

            sf::Vertex line[2];
            line[0].position = front;
            line[0].color = sf::Color(80, 120, 180, 150);
            line[1].position = back;
            line[1].color = sf::Color(80, 120, 180, 40);
            window.draw(line, 2, sf::PrimitiveType::Lines);
        }
    }

    void drawAtmosphere(sf::RenderWindow& window) {
        // Optional: Add atmospheric effects here if needed
        // Currently empty for clean look
    }

    void drawCrosshair(sf::RenderWindow& window) {
        float centerX = winWidth / 2.f;
        float centerY = winHeight / 2.f;
        float size = 10.f;      // Length of crosshair lines
        float thickness = 2.f;  // Thickness of lines
        float gap = 5.f;        // Gap from center

        sf::Color crosshairColor = sf::Color(0, 255, 100, 200); // Bright green with slight transparency

        // Horizontal line - left
        sf::RectangleShape hLeft(sf::Vector2f(size, thickness));
        hLeft.setPosition({centerX - gap - size, centerY - thickness/2});
        hLeft.setFillColor(crosshairColor);
        window.draw(hLeft);

        // Horizontal line - right
        sf::RectangleShape hRight(sf::Vector2f(size, thickness));
        hRight.setPosition({centerX + gap, centerY - thickness/2});
        hRight.setFillColor(crosshairColor);
        window.draw(hRight);

        // Vertical line - top
        sf::RectangleShape vTop(sf::Vector2f(thickness, size));
        vTop.setPosition({centerX - thickness/2, centerY - gap - size});
        vTop.setFillColor(crosshairColor);
        window.draw(vTop);

        // Vertical line - bottom
        sf::RectangleShape vBottom(sf::Vector2f(thickness, size));
        vBottom.setPosition({centerX - thickness/2, centerY + gap});
        vBottom.setFillColor(crosshairColor);
        window.draw(vBottom);

        // Optional: Center dot
        sf::CircleShape dot(1.5f);
        dot.setOrigin({1.5f, 1.5f});
        dot.setPosition({centerX, centerY});
        dot.setFillColor(crosshairColor);
        window.draw(dot);
    }
};

#endif // BACKGROUND_H