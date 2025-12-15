#ifndef TARGET_H
#define TARGET_H
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <random>

class Target {
public:
    sf::Vector3f position3D;  // 3D position in world space
    float radius;             // Target radius
    bool active;              // Is target alive?
    sf::Color color;          // Target color

    Target(float x, float y, float z, float r)
        : position3D(x, y, z), radius(r), active(true), color(sf::Color(255, 50, 50)) {}
};

class TargetManager {
private:
    std::vector<Target> targets;
    int winWidth;
    int winHeight;
    float fov = 75.f;

public:
    TargetManager(int width, int height) : winWidth(width), winHeight(height) {}

    void spawnTargets(int count) {
        targets.clear();
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> distX(-150.f, 150.f);  // Narrower horizontal range
        std::uniform_real_distribution<float> distY(-100.f, 100.f);  // Narrower vertical range
        std::uniform_real_distribution<float> distZ(400.f, 800.f);

        for (int i = 0; i < count; i++) {
            float x = distX(gen);
            float y = distY(gen);
            float z = distZ(gen);
            targets.emplace_back(x, y, z, 40.f); // radius 40
        }
    }

    void draw(sf::RenderWindow& window, float cameraYaw, float cameraPitch) {
        for (auto& target : targets) {
            if (!target.active) continue;

            sf::Vector2f screenPos = project3DTo2D(
                target.position3D.x,
                target.position3D.y,
                target.position3D.z,
                cameraYaw,
                cameraPitch
            );

            // Calculate depth for size scaling
            float depth = target.position3D.z;
            float scale = 500.f / depth; // Adjust for perspective
            float screenRadius = target.radius * scale;

            // Draw outer circle (white border)
            sf::CircleShape outerCircle(screenRadius);
            outerCircle.setOrigin({screenRadius, screenRadius});
            outerCircle.setPosition(screenPos);
            outerCircle.setFillColor(sf::Color::Transparent);
            outerCircle.setOutlineColor(sf::Color::White);
            outerCircle.setOutlineThickness(2.f);
            window.draw(outerCircle);

            // Draw inner circle (red target)
            sf::CircleShape innerCircle(screenRadius * 0.8f);
            innerCircle.setOrigin({screenRadius * 0.8f, screenRadius * 0.8f});
            innerCircle.setPosition(screenPos);
            innerCircle.setFillColor(target.color);
            window.draw(innerCircle);

            // Draw center dot
            /*sf::CircleShape centerDot(screenRadius * 0.2f);
            centerDot.setOrigin({screenRadius * 0.2f, screenRadius * 0.2f});
            centerDot.setPosition(screenPos);
            centerDot.setFillColor(sf::Color::White);
            window.draw(centerDot);*/
        }
    }

    bool checkHit(float cameraYaw, float cameraPitch) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> distX(-150.f, 150.f);  // Narrower horizontal range
        std::uniform_real_distribution<float> distY(-100.f, 100.f);  // Narrower vertical range
        std::uniform_real_distribution<float> distZ(400.f, 800.f);

        // Crosshair is always at center of screen
        float crosshairX = winWidth / 2.f;
        float crosshairY = winHeight / 2.f;

        for (auto& target : targets) {
            if (!target.active) continue;

            sf::Vector2f screenPos = project3DTo2D(
                target.position3D.x,
                target.position3D.y,
                target.position3D.z,
                cameraYaw,
                cameraPitch
            );

            float depth = target.position3D.z;
            float scale = 500.f / depth;
            float screenRadius = target.radius * scale;

            // Check if crosshair is within target
            float dx = crosshairX - screenPos.x;
            float dy = crosshairY - screenPos.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            if (distance <= screenRadius) {
                // Move target to new random position
                target.position3D.x = distX(gen);
                target.position3D.y = distY(gen);
                target.position3D.z = distZ(gen);
                return true; // Hit!
            }
        }
        return false; // Miss
    }

    int getActiveCount() {
        int count = 0;
        for (const auto& target : targets) {
            if (target.active) count++;
        }
        return count;
    }

    void respawnIfNeeded() {
        // No longer needed since targets respawn instantly on hit
        // Keep this function in case you want to add other logic later
    }

private:
    sf::Vector2f project3DTo2D(float x, float y, float z, float cameraYaw, float cameraPitch) {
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
        if (rz < 0.1f) rz = 0.1f;

        float screenX = winWidth / 2.f + (rx / rz) * winHeight * fovScale;
        float screenY = winHeight / 2.f + (ry / rz) * winHeight * fovScale;

        return sf::Vector2f(screenX, screenY);
    }
};

#endif // TARGET_H