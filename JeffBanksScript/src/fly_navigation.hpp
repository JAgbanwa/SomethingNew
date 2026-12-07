#pragma once

// Standalone adaptation of RenAndreas viewport_camera.cpp's free-flight
// camera movement and viewport_sdl3_gl.cpp's WASD/vertical/sprint control law.
// This file has no platform or renderer dependencies so it can be unit-tested.
#include <algorithm>
#include <cmath>

namespace sum3::fly
{
struct Vec3
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Vec3 operator*(Vec3 a, float b) { return {a.x*b,a.y*b,a.z*b}; }
inline float dot(Vec3 a, Vec3 b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline Vec3 cross(Vec3 a, Vec3 b)
{
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline Vec3 normalized(Vec3 v)
{
    const float length = std::sqrt(dot(v,v));
    return length > 0.0f ? v*(1.0f/length) : Vec3{};
}
struct Camera
{
    Vec3 target{};
    float distance = 500.0f;
    float yaw = 0.7853981634f;
    float pitch = 0.4363323129f;
    float fovY = 1.0471975512f;
    float nearPlane = 0.1f;
    float farPlane = 50000.0f;
};
inline Vec3 forward(const Camera& camera)
{
    const float cp = std::cos(camera.pitch);
    return normalized({-cp*std::sin(camera.yaw),-std::sin(camera.pitch),
                       -cp*std::cos(camera.yaw)});
}
inline Vec3 cameraPosition(const Camera& camera)
{
    return camera.target-forward(camera)*camera.distance;
}
inline Vec3 right(const Camera& camera)
{
    return normalized(cross(forward(camera),{0.0f,1.0f,0.0f}));
}
inline void look(Camera& camera, float dx, float dy, float sensitivity=0.0028f)
{
    // Raw mouse relative look. Lower sensitivity prevents jumpy high-DPI mice.
    // Preserve eye position: camera.target is a look-at construction detail,
    // not an orbit pivot in free-flight mode.
    const Vec3 eye = cameraPosition(camera);
    const float limitedX=std::clamp(dx,-180.0f,180.0f);
    const float limitedY=std::clamp(dy,-180.0f,180.0f);
    camera.yaw=std::remainder(camera.yaw-limitedX*sensitivity,6.28318530718f);
    camera.pitch=std::clamp(camera.pitch+limitedY*sensitivity,-1.5f,1.5f);
    camera.target = eye+forward(camera)*camera.distance;
}
inline void moveLocal(Camera& camera, Vec3 worldDelta)
{
    camera.target = camera.target+worldDelta;
}
struct Controller
{
    float speed = 60.0f;
    Vec3 velocity{};

    void resetMotion() { velocity = {}; }

    void wheel(float turns)
    {
        // Identical speed adjustment and limits to RenAndreas fly mode.
        speed = std::clamp(speed*std::exp(turns*0.16f),0.5f,3000.0f);
    }

    void update(Camera& camera, float ahead, float strafe, float rise,
                bool sprint, bool precision, float deltaSeconds)
    {
        const float dt = std::clamp(deltaSeconds,0.0f,0.05f);
        // Normalize diagonals, as RenAndreas does. Rise uses world up,
        // not camera up, so vertical movement is stable near steep pitch.
        Vec3 local{strafe,rise,ahead};
        const float length = std::sqrt(dot(local,local));
        if (length > 0.0f) local = local*(1.0f/length);
        const float multiplier = sprint ? 5.0f : (precision ? 0.2f : 1.0f);
        const Vec3 desired = (forward(camera)*local.z + right(camera)*local.x +
                              Vec3{0.0f,1.0f,0.0f}*local.y)*(speed*multiplier);
        // Exponential damping prevents abrupt stops without introducing
        // frame-rate dependence. Starting and releasing take ~0.1 seconds.
        const float alpha = 1.0f-std::exp(-15.0f*dt);
        velocity = velocity + (desired-velocity)*alpha;
        if (dot(velocity,velocity)<0.000001f && length==0.0f) velocity={};
        moveLocal(camera,velocity*dt);
    }
};
}
