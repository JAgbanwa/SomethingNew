#include "fly_navigation.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool valid, const char* message)
{
    if (!valid) throw std::runtime_error(message);
}
bool near(float a,float b,float epsilon=0.001f)
{
    return std::fabs(a-b)<epsilon;
}
}
int main()
{
    using namespace sum3::fly;
    Camera camera;
    camera.pitch=0.0f;
    camera.yaw=0.0f;
    camera.target={0,0,0};
    const Vec3 eye=cameraPosition(camera);
    look(camera,24,-14);
    const Vec3 after=cameraPosition(camera);
    require(near(eye.x,after.x)&&near(eye.y,after.y)&&near(eye.z,after.z),
            "free-look must retain exact eye position");
    for(int i=0;i<20;++i)look(camera,0,180);
    require(near(camera.pitch,1.5f),"positive pitch safely clamped");
    for(int i=0;i<20;++i)look(camera,0,-180);
    require(near(camera.pitch,-1.5f),"negative pitch safely clamped");
    const Vec3 stableEye=cameraPosition(camera);
    look(camera,100000,100000);
    require(near(cameraPosition(camera).x,stableEye.x)&&
            near(cameraPosition(camera).y,stableEye.y)&&
            near(cameraPosition(camera).z,stableEye.z),
            "outlier mouse packet must not shift eye");
    require(std::fabs(camera.yaw)<=3.141593f,"yaw must remain bounded");

    camera=Camera{};
    camera.pitch=0;
    camera.yaw=0;
    Controller motion;
    for(int i=0;i<200;++i)motion.update(camera,1,0,0,false,false,0.01f);
    require(camera.target.z < -100.0f && camera.target.z > -125.0f,
            "forward movement distance mismatch");
    const Vec3 beforeStrafe=camera.target;
    for(int i=0;i<100;++i)motion.update(camera,0,1,0,false,false,0.01f);
    require(camera.target.x>50.0f&&camera.target.z<beforeStrafe.z,
            "strafe or motion inertia wrong");
    const float beforeRise=camera.target.y;
    for(int i=0;i<100;++i)motion.update(camera,0,0,1,false,false,0.01f);
    require(camera.target.y>beforeRise+50.0f,"vertical translation wrong");

    Camera diagCamera;
    diagCamera.pitch=0;
    diagCamera.yaw=0;
    Controller diagonal;
    for(int i=0;i<1000;++i)diagonal.update(diagCamera,1,1,1,false,false,0.001f);
    const Vec3 moved=diagCamera.target;
    const float distance=std::sqrt(dot(moved,moved));
    require(distance>50.0f && distance<61.0f,
            "normalized diagonal movement differs from single axis");
    diagonal.wheel(500);
    require(near(diagonal.speed,3000.0f),"maximum flight speed cap");
    diagonal.wheel(-1000);
    require(near(diagonal.speed,0.5f),"minimum flight speed cap");
    motion.resetMotion();
    require(near(dot(motion.velocity,motion.velocity),0),"motion reset failed");
    std::cout<<"Raw mouse look / inertial RenAndreas flight tests: PASS\n";
}
