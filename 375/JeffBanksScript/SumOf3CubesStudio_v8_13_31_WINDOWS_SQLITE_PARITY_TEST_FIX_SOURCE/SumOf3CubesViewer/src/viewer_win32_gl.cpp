// Scientific Win32 + OpenGL 3.3 point-cloud viewer.
// RenAndreas source-informed GL shader/VBO/camera rendering is retained.
// The SDL3 window and dependency have been replaced by native Windows/WGL.
// No ColAndreas/RenAndreas runtime, game, or editor code is present.
#include "data.hpp"
#include "fly_navigation.hpp"
#include "viewer_layout.hpp"
#include "viewer_commands.hpp"
#include "viewer_settings.hpp"
#include "staged_output.hpp"
#include "viewer_presentation.hpp"
#include "visual_analytics.hpp"
#include "cancellation_view.hpp"
#include "delta_transport.hpp"
#include "delta_transport_export.hpp"
#include "low_k_emphasis.hpp"
#include "research_views.hpp"
#include "scene_bounds.hpp"
#include "research_export.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <iomanip>
#include <fstream>
#include <cstring>
#include <numeric>
#include <optional>
#include <cwchar>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace sum3
{
namespace
{
#if defined(_WIN32)
#define SUM3_GL_API __stdcall
#else
#define SUM3_GL_API
#endif
using GLenum = unsigned int;
using GLuint = unsigned int;
using GLint = int;
using GLsizei = int;
using GLboolean = unsigned char;
using GLchar = char;
using GLfloat = float;
using GLbitfield = unsigned int;
using GLsizeiptr = std::ptrdiff_t;
constexpr GLenum GL_VERTEX_SHADER = 0x8b31;
constexpr GLenum GL_FRAGMENT_SHADER = 0x8b30;
constexpr GLenum GL_COMPILE_STATUS = 0x8b81;
constexpr GLenum GL_LINK_STATUS = 0x8b82;
constexpr GLenum GL_ARRAY_BUFFER = 0x8892;
constexpr GLenum GL_STATIC_DRAW = 0x88e4;
constexpr GLenum GL_DYNAMIC_DRAW = 0x88e8;
constexpr GLenum GL_FLOAT = 0x1406;
constexpr GLenum GL_UNSIGNED_BYTE = 0x1401;
constexpr GLenum GL_TRIANGLES = 0x0004;
constexpr GLenum GL_LINES = 0x0001;
constexpr GLenum GL_POINTS = 0x0000;
constexpr GLenum GL_BLEND = 0x0be2;
constexpr GLenum GL_SRC_ALPHA = 0x0302;
constexpr GLenum GL_ONE_MINUS_SRC_ALPHA = 0x0303;
constexpr GLenum GL_ONE = 1;
constexpr GLenum GL_PROGRAM_POINT_SIZE = 0x8642;
constexpr GLenum GL_DEPTH_TEST = 0x0b71;
constexpr GLenum GL_MULTISAMPLE = 0x809d;
constexpr GLenum GL_COLOR_BUFFER_BIT = 0x4000;
constexpr GLenum GL_DEPTH_BUFFER_BIT = 0x0100;
constexpr GLenum GL_RENDERER = 0x1f01;
constexpr GLenum GL_VERSION = 0x1f02;
constexpr GLenum GL_NO_ERROR = 0;
constexpr GLenum GL_TEXTURE_2D = 0x0de1;
constexpr GLenum GL_TEXTURE0 = 0x84c0;
constexpr GLenum GL_RGBA = 0x1908;
constexpr GLenum GL_RGBA8 = 0x8058;
constexpr GLenum GL_LINEAR = 0x2601;
constexpr GLenum GL_CLAMP_TO_EDGE = 0x812f;
constexpr GLenum GL_TEXTURE_MIN_FILTER = 0x2801;
constexpr GLenum GL_TEXTURE_MAG_FILTER = 0x2800;
constexpr GLenum GL_TEXTURE_WRAP_S = 0x2802;
constexpr GLenum GL_TEXTURE_WRAP_T = 0x2803;
constexpr GLboolean GL_FALSE = 0;
constexpr GLboolean GL_TRUE = 1;

struct GL
{
#define GL_FUNCTION(result,name,...) using name##Proc = result (SUM3_GL_API *)(__VA_ARGS__); name##Proc name = nullptr
    GL_FUNCTION(void,Viewport,GLint,GLint,GLsizei,GLsizei);
    GL_FUNCTION(void,ClearColor,GLfloat,GLfloat,GLfloat,GLfloat);
    GL_FUNCTION(void,Clear,GLbitfield);
    GL_FUNCTION(void,Enable,GLenum);
    GL_FUNCTION(void,Disable,GLenum);
    GL_FUNCTION(void,BlendFunc,GLenum,GLenum);
    GL_FUNCTION(void,DepthMask,GLboolean);
    GL_FUNCTION(void,LineWidth,GLfloat);
    GL_FUNCTION(void,GenVertexArrays,GLsizei,GLuint*);
    GL_FUNCTION(void,BindVertexArray,GLuint);
    GL_FUNCTION(void,DeleteVertexArrays,GLsizei,const GLuint*);
    GL_FUNCTION(void,GenBuffers,GLsizei,GLuint*);
    GL_FUNCTION(void,BindBuffer,GLenum,GLuint);
    GL_FUNCTION(void,BufferData,GLenum,GLsizeiptr,const void*,GLenum);
    GL_FUNCTION(void,DeleteBuffers,GLsizei,const GLuint*);
    GL_FUNCTION(void,EnableVertexAttribArray,GLuint);
    GL_FUNCTION(void,VertexAttribPointer,GLuint,GLint,GLenum,GLboolean,GLsizei,const void*);
    GL_FUNCTION(GLuint,CreateShader,GLenum);
    GL_FUNCTION(void,ShaderSource,GLuint,GLsizei,const GLchar* const*,const GLint*);
    GL_FUNCTION(void,CompileShader,GLuint);
    GL_FUNCTION(void,GetShaderiv,GLuint,GLenum,GLint*);
    GL_FUNCTION(void,GetShaderInfoLog,GLuint,GLsizei,GLsizei*,GLchar*);
    GL_FUNCTION(void,DeleteShader,GLuint);
    GL_FUNCTION(GLuint,CreateProgram);
    GL_FUNCTION(void,AttachShader,GLuint,GLuint);
    GL_FUNCTION(void,LinkProgram,GLuint);
    GL_FUNCTION(void,GetProgramiv,GLuint,GLenum,GLint*);
    GL_FUNCTION(void,GetProgramInfoLog,GLuint,GLsizei,GLsizei*,GLchar*);
    GL_FUNCTION(void,DeleteProgram,GLuint);
    GL_FUNCTION(void,UseProgram,GLuint);
    GL_FUNCTION(GLint,GetUniformLocation,GLuint,const GLchar*);
    GL_FUNCTION(void,UniformMatrix4fv,GLint,GLsizei,GLboolean,const GLfloat*);
    GL_FUNCTION(void,Uniform1f,GLint,GLfloat);
    GL_FUNCTION(void,Uniform1i,GLint,GLint);
    GL_FUNCTION(void,Uniform3f,GLint,GLfloat,GLfloat,GLfloat);
    GL_FUNCTION(void,GenTextures,GLsizei,GLuint*);
    GL_FUNCTION(void,BindTexture,GLenum,GLuint);
    GL_FUNCTION(void,ActiveTexture,GLenum);
    GL_FUNCTION(void,TexImage2D,GLenum,GLint,GLint,GLsizei,GLsizei,GLint,GLenum,GLenum,const void*);
    GL_FUNCTION(void,TexParameteri,GLenum,GLenum,GLint);
    GL_FUNCTION(void,DeleteTextures,GLsizei,const GLuint*);
    GL_FUNCTION(void,DrawArrays,GLenum,GLint,GLsizei);
    GL_FUNCTION(void,ReadPixels,GLint,GLint,GLsizei,GLsizei,GLenum,GLenum,void*);
    GL_FUNCTION(const unsigned char*,GetString,GLenum);
    GL_FUNCTION(GLenum,GetError);
#undef GL_FUNCTION
    void load()
    {
        // System opengl32.dll exports GL 1.1; newer symbols come from the
        // current WGL context. Validate the non-null WGL sentinel values.
        const HMODULE systemGl = GetModuleHandleW(L"opengl32.dll");
        if (!systemGl) throw std::runtime_error("opengl32.dll was not loaded");
        const auto getProc = [systemGl](const char* symbol) -> void*
        {
            const PROC raw = wglGetProcAddress(symbol);
            const auto value = reinterpret_cast<std::intptr_t>(raw);
            if (raw && value != 1 && value != 2 && value != 3 && value != -1)
            {
                return reinterpret_cast<void*>(raw);
            }
            return reinterpret_cast<void*>(GetProcAddress(systemGl,symbol));
        };
#define LOAD(name) name = reinterpret_cast<name##Proc>(getProc("gl" #name)); \
        if (!name) throw std::runtime_error("OpenGL 3.3 symbol unavailable: gl" #name)
        LOAD(Viewport); LOAD(ClearColor); LOAD(Clear); LOAD(Enable); LOAD(Disable);
        LOAD(ReadPixels);
        LOAD(BlendFunc); LOAD(DepthMask); LOAD(LineWidth); LOAD(GenVertexArrays);
        LOAD(BindVertexArray); LOAD(DeleteVertexArrays); LOAD(GenBuffers);
        LOAD(BindBuffer); LOAD(BufferData); LOAD(DeleteBuffers);
        LOAD(EnableVertexAttribArray); LOAD(VertexAttribPointer);
        LOAD(CreateShader); LOAD(ShaderSource); LOAD(CompileShader);
        LOAD(GetShaderiv); LOAD(GetShaderInfoLog); LOAD(DeleteShader);
        LOAD(CreateProgram); LOAD(AttachShader); LOAD(LinkProgram);
        LOAD(GetProgramiv); LOAD(GetProgramInfoLog); LOAD(DeleteProgram);
        LOAD(UseProgram); LOAD(GetUniformLocation); LOAD(UniformMatrix4fv);
        LOAD(Uniform1f); LOAD(Uniform1i); LOAD(Uniform3f); LOAD(DrawArrays);
        LOAD(GenTextures); LOAD(BindTexture); LOAD(ActiveTexture); LOAD(TexImage2D);
        LOAD(TexParameteri); LOAD(DeleteTextures); LOAD(GetString); LOAD(GetError);
#undef LOAD
    }
};

// Source data/scientific coordinates come from data.cpp; GPU overlays are display-only.
// Alternate palettes, haze and slice emphasis are display-only transforms.
constexpr const char* vertexShader = R"GLSL(#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec4 aColor;
layout(location=2) in vec2 aUv;
uniform mat4 uViewProjection;
uniform float uPointSize;
uniform vec3 uEye;
uniform float uSceneRadius;
uniform float uVisualization;
out vec4 vColor;
out vec3 vPosition;
out vec2 vUv;
out float vCameraDepth;
void main()
{
    vColor=aColor;
    vPosition=aPosition;
    vUv=aUv;
    vCameraDepth=length(aPosition-uEye)/max(1.0,uSceneRadius);
    gl_Position=uViewProjection*vec4(aPosition,1.0);
    // Near-field particles remain sharp while distant points become smaller.
    float baseSize=uPointSize*(1.24-0.50*clamp(vCameraDepth,0.0,1.0));
    // Aggregate mode draws one star per occupied 3-D voxel, sized by count.
    if(uVisualization>1.5) baseSize*=1.0+2.8*aColor.a;
    gl_PointSize=clamp(baseSize,1.0,512.0);
}
)GLSL";
constexpr const char* fragmentShader = R"GLSL(#version 330 core
in vec4 vColor;
in vec3 vPosition;
in vec2 vUv;
in float vCameraDepth;
uniform float uPrimitive; // 0 geometry, 1 particles, 2 aura, 3 selection, 4 font
uniform float uPalette;
uniform float uCloudOpacity;
uniform float uSummary; // summary line geometry, not regular reference geometry
uniform float uSliceMode; // 0 all, 1 spotlight, 2 isolated
uniform float uSliceCenter;
uniform float uSliceInterval;
uniform float uSliceSpacing;
uniform float uYLow;
uniform float uYHigh;
uniform float uZLow;
uniform float uZHigh;
uniform sampler2D uFont;
layout(location=0) out vec4 outColor;
const float tau=6.28318530718;
void main()
{
    if (uPrimitive>3.5)
    {
        float coverage=texture(uFont,vUv).a;
        if (coverage<0.005) discard;
        outColor=vec4(vColor.rgb,vColor.a*coverage);
        return;
    }
    if (uPrimitive<0.5)
    {
        if(uSummary>0.5)
        {
            float gap=abs(vPosition.z-uSliceCenter);
            if(uSliceMode>1.5&&gap>min(0.12,uSliceSpacing*0.25))discard;
            if(uSliceInterval>1.5&&
                mod(round(-vPosition.z/uSliceSpacing),uSliceInterval)>0.5)discard;
            float emphasize=(uSliceMode>0.5&&uSliceMode<1.5&&gap>1.6)?0.23:1.0;
            outColor=vec4(vColor.rgb,vColor.a*emphasize);
        }
        else outColor=vColor;
        return;
    }
    float gap=abs(vPosition.z-uSliceCenter);
    if (uPrimitive<2.5 && uSliceMode>1.5 && gap>min(0.12,uSliceSpacing*0.25)) discard;
    float sliceIndex=round(-vPosition.z/uSliceSpacing);
    if (uPrimitive<2.5 && uSliceInterval>1.5 &&
        mod(sliceIndex,uSliceInterval)>0.5) discard;
    vec2 coord=gl_PointCoord*2.0-1.0;
    float r=length(coord);
    if (r>1.0) discard;
    if (uPrimitive>2.5)
    {
        float ring=smoothstep(0.61,0.68,r)*(1.0-smoothstep(0.88,0.98,r));
        float core=1.0-smoothstep(0.04,0.17,r);
        float cross=(1.0-smoothstep(0.035,0.075,abs(coord.x)))*
                    (1.0-smoothstep(0.23,0.40,abs(coord.y)))+
                    (1.0-smoothstep(0.035,0.075,abs(coord.y)))*
                    (1.0-smoothstep(0.23,0.40,abs(coord.x)));
        float a=clamp(ring+core+cross*0.75,0.0,1.0);
        if (a<0.01) discard;
        outColor=vec4(0.96,1.0,0.83,a);
        return;
    }
    vec3 color=vColor.rgb;
    float ky=clamp((vPosition.y-uYLow)/max(0.001,uYHigh-uYLow),0.0,1.0);
    float slice=clamp((vPosition.z-uZLow)/max(0.001,uZHigh-uZLow),0.0,1.0);
    if (uPalette>0.5 && uPalette<1.5) // AURORA: a lifted original RGB palette
        color=pow(max(color,vec3(0.0)),vec3(0.62));
    else if(uPalette>1.5 && uPalette<2.5) // SPECTRUM: DISPLAY height, not necessarily true K
        color=0.60+0.40*cos(tau*(ky*0.85+vec3(0.05,0.35,0.67)));
    else if(uPalette>2.5 && uPalette<3.5) // STRATA: sorted |X| slice depth
        color=0.58+0.42*cos(tau*(slice*1.15+vec3(0.12,0.44,0.73)));
    // Absolute-K overlays are opt-in and use their own colour and geometry.
    // Do not infer K's sign from branch or from a pixel colour.
    float spotlight=(uSliceMode>0.5&&uSliceMode<1.5&&gap>min(0.12,uSliceSpacing*0.25))?0.12:1.0;
    float haze=mix(1.0,0.62,clamp(vCameraDepth*0.50,0.0,1.0));
    if(uPrimitive>1.5)
    {
        float bloom=exp(-4.5*r*r)*(1.0-smoothstep(0.73,1.0,r));
        outColor=vec4(color,bloom*vColor.a*0.125*spotlight*haze*uCloudOpacity);
        return;
    }
    float edge=1.0-smoothstep(0.63,0.99,r);
    if(edge<0.005) discard;
    float sparkle=0.84+0.16*(1.0-smoothstep(0.0,0.52,r));
    outColor=vec4(color*sparkle,vColor.a*edge*spotlight*haze*uCloudOpacity);
}
)GLSL";

GLuint compileShader(GL& gl, GLenum type, const char* source)
{
    const GLuint shader = gl.CreateShader(type);
    gl.ShaderSource(shader, 1, &source, nullptr);
    gl.CompileShader(shader);
    GLint okay = 0;
    gl.GetShaderiv(shader, GL_COMPILE_STATUS, &okay);
    if (!okay)
    {
        std::array<char, 4096> log{};
        gl.GetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        gl.DeleteShader(shader);
        throw std::runtime_error(std::string("GLSL compilation: ") + log.data());
    }
    return shader;
}

GLuint linkProgram(GL& gl)
{
    const GLuint vertex = compileShader(gl, GL_VERTEX_SHADER, vertexShader);
    GLuint fragment = 0;
    GLuint program = 0;
    try
    {
        fragment = compileShader(gl, GL_FRAGMENT_SHADER, fragmentShader);
        program = gl.CreateProgram();
        gl.AttachShader(program, vertex);
        gl.AttachShader(program, fragment);
        gl.LinkProgram(program);
        GLint okay = 0;
        gl.GetProgramiv(program, GL_LINK_STATUS, &okay);
        if (!okay)
        {
            std::array<char, 4096> log{};
            gl.GetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
            throw std::runtime_error(std::string("GLSL link: ") + log.data());
        }
    }
    catch (...)
    {
        gl.DeleteShader(vertex);
        if (fragment) gl.DeleteShader(fragment);
        if (program) gl.DeleteProgram(program);
        throw;
    }
    gl.DeleteShader(vertex);
    gl.DeleteShader(fragment);
    return program;
}

using fly::Vec3;
using fly::Camera;
using fly::dot;
using fly::cross;
using fly::normalized;
using fly::forward;
using fly::cameraPosition;

using Matrix = std::array<float, 16>;
Matrix multiplied(const Matrix& a, const Matrix& b)
{
    Matrix result{};
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            for (int k = 0; k < 4; ++k)
            {
                result[column*4+row] += a[k*4+row] * b[column*4+k];
            }
        }
    }
    return result;
}

// Adapted from RenAndreas viewport_camera.cpp: conventional OpenGL depth,
// column-major projection shared between GPU rendering and CPU picking.
Matrix viewProjection(const Camera& camera, int width, int height)
{
    const Vec3 f = forward(camera);
    const Vec3 right = normalized(cross(f, {0,1,0}));
    const Vec3 up = cross(right,f);
    const Vec3 eye = cameraPosition(camera);
    const Matrix view{
        right.x,up.x,-f.x,0,
        right.y,up.y,-f.y,0,
        right.z,up.z,-f.z,0,
        -dot(right,eye),-dot(up,eye),dot(f,eye),1
    };
    const float aspect = static_cast<float>(width)/static_cast<float>(height);
    const float scale = 1.0f/std::tan(camera.fovY*0.5f);
    const float nf = 1.0f/(camera.nearPlane-camera.farPlane);
    const Matrix projection{
        scale/aspect,0,0,0,
        0,scale,0,0,
        0,0,(camera.farPlane+camera.nearPlane)*nf,-1,
        0,0,2*camera.farPlane*camera.nearPlane*nf,0
    };
    return multiplied(projection,view);
}

Matrix screenProjection(int width, int height)
{
    // (0,0) is framebuffer top-left. Text is rendered after the 3D pass.
    return Matrix{2.0f/width,0,0,0,
                  0,-2.0f/height,0,0,
                  0,0,1,0,
                  -1,1,0,1};
}

void updateClipPlanes(Camera& camera,const Bounds& bounds)
{
    // Near/far adapt to the viewer's distance from the scientific bounding
    // volume. This improves depth precision when examining crowded slices,
    // while permitting arbitrarily close flight through the point field.
    const Vec3 eye=cameraPosition(camera);
    const Vec3 minimum{bounds.minimum[0],bounds.minimum[1],bounds.minimum[2]};
    const Vec3 maximum{bounds.maximum[0],bounds.maximum[1],bounds.maximum[2]};
    const Vec3 center=(minimum+maximum)*0.5f;
    const Vec3 extent=maximum-minimum;
    float outsideSquared=0.0f;
    for (int axis=0;axis<3;++axis)
    {
        const float e=axis==0?eye.x:(axis==1?eye.y:eye.z);
        const float lo=axis==0?minimum.x:(axis==1?minimum.y:minimum.z);
        const float hi=axis==0?maximum.x:(axis==1?maximum.y:maximum.z);
        const float offset=e<lo?lo-e:(e>hi?e-hi:0.0f);
        outsideSquared+=offset*offset;
    }
    camera.nearPlane=std::clamp(std::sqrt(outsideSquared)*0.0008f,0.05f,2.0f);
    const float radius=std::sqrt(dot(extent,extent))*0.5f;
    const Vec3 toCenter=eye-center;
    camera.farPlane=std::max(5000.0f,std::sqrt(dot(toCenter,toCenter))+radius*1.5f);
}

// CPU picking keeps original pyqtgraph semantics: closest visible point center
// within 12 physical pixels, regardless of depth or transparent cube faces.
std::size_t pickPoint(const Dataset& dataset, const std::vector<PointVertex>& vertices,
                      const Matrix& mvp, int width, int height, float mouseX, float mouseY,
                      int sliceMode, int sliceIndex, int sliceInterval)
{
    constexpr float radiusSquared = 12.0f*12.0f;
    float bestSquared = radiusSquared;
    std::size_t result = vertices.size();
    for (std::size_t i=0; i<vertices.size(); ++i)
    {
        const auto& point = vertices[i];
        // A shader-isolated slice must not pick invisible samples.
        const auto pointSlice=dataset.metadata[i].sliceIndex;
        if (sliceMode==2 && pointSlice!=std::size_t(sliceIndex)) continue;
        if (sliceInterval>1 && pointSlice%std::size_t(sliceInterval)!=0) continue;
        const float x = point.x, y = point.y, z = point.z;
        const float clipX = mvp[0]*x + mvp[4]*y + mvp[8]*z + mvp[12];
        const float clipY = mvp[1]*x + mvp[5]*y + mvp[9]*z + mvp[13];
        const float clipZ = mvp[2]*x + mvp[6]*y + mvp[10]*z + mvp[14];
        const float clipW = mvp[3]*x + mvp[7]*y + mvp[11]*z + mvp[15];
        if (!(clipW>0.0f) || std::fabs(clipX)>clipW || std::fabs(clipY)>clipW ||
            std::fabs(clipZ)>clipW) continue;
        const float sx = (clipX/clipW + 1.0f)*0.5f*width;
        const float sy = (1.0f - clipY/clipW)*0.5f*height;
        const float xx = sx - mouseX;
        const float yy = sy - mouseY;
        const float distance = xx*xx + yy*yy;
        if (distance < bestSquared)
        {
            bestSquared = distance;
            result = i;
        }
    }
    return result;
}

struct GpuBuffer
{
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
    GLenum usage = GL_STATIC_DRAW;
    void init(GL& gl, GLenum newUsage)
    {
        usage = newUsage;
        gl.GenVertexArrays(1,&vao);
        gl.GenBuffers(1,&vbo);
        gl.BindVertexArray(vao);
        gl.BindBuffer(GL_ARRAY_BUFFER,vbo);
        gl.EnableVertexAttribArray(0);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(PointVertex),
                               reinterpret_cast<const void*>(offsetof(PointVertex,x)));
        gl.EnableVertexAttribArray(1);
        gl.VertexAttribPointer(1,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(PointVertex),
                               reinterpret_cast<const void*>(offsetof(PointVertex,r)));
        gl.BindVertexArray(0);
    }
    void upload(GL& gl, const std::vector<PointVertex>& points)
    {
        if (points.size()>static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()))
            throw std::runtime_error("vertex count exceeds OpenGL draw limit");
        count = static_cast<GLsizei>(points.size());
        gl.BindBuffer(GL_ARRAY_BUFFER,vbo);
        gl.BufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(points.size()*sizeof(PointVertex)),
                      points.data(),usage);
    }
    void draw(GL& gl, GLenum mode, GLsizei start, GLsizei number) const
    {
        gl.BindVertexArray(vao);
        gl.DrawArrays(mode,start,number);
    }
    void destroy(GL& gl)
    {
        if (vbo) gl.DeleteBuffers(1,&vbo);
        if (vao) gl.DeleteVertexArrays(1,&vao);
        vbo = vao = 0;
    }
};

void addVertex(std::vector<PointVertex>& points, Vec3 p, std::array<std::uint8_t,4> c)
{
    points.push_back({p.x,p.y,p.z,c[0],c[1],c[2],c[3]});
}

std::vector<PointVertex> makeCube(const Bounds& bounds)
{
    Vec3 minimum{bounds.minimum[0],bounds.minimum[1],bounds.minimum[2]};
    Vec3 maximum{bounds.maximum[0],bounds.maximum[1],bounds.maximum[2]};
    const Vec3 size = maximum-minimum;
    const Vec3 padding{std::max(1.0f,size.x*0.03f),
                       std::max(1.0f,size.y*0.03f),std::max(1.0f,size.z*0.03f)};
    minimum = minimum-padding;
    maximum = maximum+padding;
    const Vec3 corners[8]{
        {minimum.x,minimum.y,minimum.z},{maximum.x,minimum.y,minimum.z},
        {maximum.x,maximum.y,minimum.z},{minimum.x,maximum.y,minimum.z},
        {minimum.x,minimum.y,maximum.z},{maximum.x,minimum.y,maximum.z},
        {maximum.x,maximum.y,maximum.z},{minimum.x,maximum.y,maximum.z}
    };
    constexpr int faces[6][4] = {{0,1,2,3},{4,5,6,7},
                                  {0,1,5,4},{3,2,6,7},
                                  {0,3,7,4},{1,2,6,5}};
    constexpr std::array<std::uint8_t,4> colors[6]{
        {{26,26,255,15}},{{255,26,26,15}},{{26,255,26,15}},
        {{255,255,26,15}},{{255,26,255,15}},{{26,255,255,15}}
    };
    std::vector<PointVertex> output;
    output.reserve(6*6+12*2);
    for (int f=0;f<6;++f)
    {
        const auto& face = faces[f];
        for (int j : {0,1,2,0,2,3}) addVertex(output,corners[face[j]],colors[f]);
    }
    constexpr int edges[12][2] = {{0,1},{1,2},{2,3},{3,0},
                                  {4,5},{5,6},{6,7},{7,4},
                                  {0,4},{1,5},{2,6},{3,7}};
    for (auto& edge : edges)
    {
        addVertex(output,corners[edge[0]],{255,255,255,140});
        addVertex(output,corners[edge[1]],{255,255,255,140});
    }
    return output;
}

// Background, spatial grid and scale axes are presentation-only overlays.
// The positions/colors produced by data.cpp are never altered here.
void addLine(std::vector<PointVertex>& points,Vec3 a,Vec3 b,
             std::array<std::uint8_t,4> color)
{
    addVertex(points,a,color);
    addVertex(points,b,color);
}

void addQuad(std::vector<PointVertex>& output,float left,float top,
             float right,float bottom,std::array<std::uint8_t,4> color)
{
    addVertex(output,{left,top,0},color);
    addVertex(output,{right,top,0},color);
    addVertex(output,{right,bottom,0},color);
    addVertex(output,{left,top,0},color);
    addVertex(output,{right,bottom,0},color);
    addVertex(output,{left,bottom,0},color);
}

std::vector<PointVertex> makeBackground(int width,int height)
{
    const float w=static_cast<float>(width),h=static_cast<float>(height);
    const std::array<std::uint8_t,4> top{6,12,26,255};
    const std::array<std::uint8_t,4> bottom{13,27,43,255};
    std::vector<PointVertex> result;
    result.reserve(6);
    addVertex(result,{0,0,0},top);
    addVertex(result,{w,0,0},top);
    addVertex(result,{w,h,0},bottom);
    addVertex(result,{0,0,0},top);
    addVertex(result,{w,h,0},bottom);
    addVertex(result,{0,h,0},bottom);
    return result;
}

std::vector<PointVertex> makeGrid(const Bounds& bounds)
{
    const Vec3 lower{bounds.minimum[0],bounds.minimum[1],bounds.minimum[2]};
    const Vec3 upper{bounds.maximum[0],bounds.maximum[1],bounds.maximum[2]};
    const Vec3 span=upper-lower;
    // The floor is slightly below the lowest value in the selected vertical mode. Tick spacing
    // is always a display choice; |X| slice spacing remains exactly 3 units.
    const float floorY=lower.y-std::max(4.0f,span.y*0.025f);
    const float x0=lower.x-8.0f,x1=upper.x+8.0f;
    const float z0=lower.z-8.0f,z1=upper.z+8.0f;
    std::vector<PointVertex> result;
    result.reserve(512);
    const std::array<std::uint8_t,4> minor{58,95,134,43};
    const std::array<std::uint8_t,4> major{82,145,177,85};
    for (int i=0;i<=20;++i)
    {
        const float x=x0+(x1-x0)*static_cast<float>(i)/20.0f;
        addLine(result,{x,floorY,z0},{x,floorY,z1},i%5==0?major:minor);
    }
    // Limit geometry for enormous slice counts without changing slice data.
    for (int i=0;i<=40;++i)
    {
        const float z=z0+(z1-z0)*static_cast<float>(i)/40.0f;
        addLine(result,{x0,floorY,z},{x1,floorY,z},i%5==0?major:minor);
    }
    const std::array<std::uint8_t,4> red{255,111,116,160};
    const std::array<std::uint8_t,4> green{118,239,169,160};
    const std::array<std::uint8_t,4> blue{105,174,255,160};
    const Vec3 origin{x0,floorY,z1};
    addLine(result,origin,{x1,floorY,z1},red); // world X = scaled XYRatio
    addLine(result,origin,{x0,upper.y+10,z1},green); // world Y = selected, explicitly labelled vertical mapping
    addLine(result,origin,{x0,floorY,z0},blue); // world Z = -|X| slice
    return result;
}

// K=0 is a world-Y=0 reference plane, independent of the optional floor grid.
// Filled surface and grid are deliberately transparent and do not synthesize
// source observations. Branch-separated Y is a visualization, not signed K.
std::vector<PointVertex> makeCancellationPlane(const Bounds& bounds)
{
    const float x0=bounds.minimum[0]-8.0f, x1=bounds.maximum[0]+8.0f;
    const float z0=bounds.minimum[2]-8.0f, z1=bounds.maximum[2]+8.0f;
    std::vector<PointVertex> result;
    result.reserve(6+8+44);
    const std::array<std::uint8_t,4> face{38,184,170,23};
    const std::array<std::uint8_t,4> border{86,242,205,192};
    const std::array<std::uint8_t,4> mesh{68,204,190,57};
    for(const Vec3 v: {Vec3{x0,0,z0},Vec3{x1,0,z0},Vec3{x1,0,z1},
                       Vec3{x0,0,z0},Vec3{x1,0,z1},Vec3{x0,0,z1}})
        addVertex(result,v,face);
    addLine(result,{x0,0,z0},{x1,0,z0},border);
    addLine(result,{x1,0,z0},{x1,0,z1},border);
    addLine(result,{x1,0,z1},{x0,0,z1},border);
    addLine(result,{x0,0,z1},{x0,0,z0},border);
    for(int i=1;i<11;++i)
    {
        const float t=float(i)/11.0f;
        const float x=x0+(x1-x0)*t, z=z0+(z1-z0)*t;
        addLine(result,{x,0,z0},{x,0,z1},mesh);
        addLine(result,{x0,0,z},{x1,0,z},mesh);
    }
    return result;
}

// A genuine occupancy footprint on the floor. Each colored cell reports
// count of observed (plot-X, slice-depth) samples; no synthetic point is added.
std::vector<PointVertex> makeOccupancyFootprint(const Dataset& dataset,
                                              const std::vector<PointVertex>* overrideVertices=nullptr)
{
    constexpr int cols=132, rows=180;
    // When plotting the exact global XY-ratio view, the projected points can
    // extend well beyond per-slice bounds. Bin the actual projected range.
    const auto [x0,x1]=visual::horizontalBounds(dataset,overrideVertices);
    const float z0=dataset.bounds.minimum[2],z1=dataset.bounds.maximum[2];
    const float y=dataset.bounds.minimum[1]-20.0f;
    std::vector<unsigned int> counts(cols*rows,0);
    const auto& vertices=overrideVertices?*overrideVertices:dataset.vertices;
    for (const auto& p:vertices)
    {
        const int x=std::clamp(int((p.x-x0)/std::max(0.001f,x1-x0)*cols),0,cols-1);
        const int z=std::clamp(int((p.z-z0)/std::max(0.001f,z1-z0)*rows),0,rows-1);
        ++counts[z*cols+x];
    }
    std::vector<unsigned int> nonzero;
    for (auto count:counts) if(count) nonzero.push_back(count);
    if(nonzero.empty()) return {};
    std::sort(nonzero.begin(),nonzero.end());
    const float p95=float(nonzero[(nonzero.size()-1)*95/100]);
    std::vector<PointVertex> geometry;
    geometry.reserve(nonzero.size()*6);
    for(int rz=0;rz<rows;++rz)
    {
        for(int rx=0;rx<cols;++rx)
        {
            const auto n=counts[rz*cols+rx];
            if(!n) continue;
            const float t=std::clamp(std::log1p(float(n))/std::log1p(std::max(1.0f,p95)),0.0f,1.0f);
            const std::array<std::uint8_t,4> c{
                static_cast<std::uint8_t>(30+204*t),
                static_cast<std::uint8_t>(126+86*t),
                static_cast<std::uint8_t>(180-94*t),
                static_cast<std::uint8_t>(50+140*t)};
            const float xa=x0+(x1-x0)*(float(rx)/cols);
            const float xb=x0+(x1-x0)*(float(rx+1)/cols);
            const float za=z0+(z1-z0)*(float(rz)/rows);
            const float zb=z0+(z1-z0)*(float(rz+1)/rows);
            for(const Vec3 p: {Vec3{xa,y,za},Vec3{xb,y,za},Vec3{xb,y,zb},
                               Vec3{xa,y,za},Vec3{xb,y,zb},Vec3{xa,y,zb}})
                addVertex(geometry,p,c);
        }
    }
    return geometry;
}

std::vector<PointVertex> makeSliceCurtain(const Dataset& dataset,const Bounds& bounds,int index)
{
    const float xmin=bounds.minimum[0]-5.0f;
    const float xmax=bounds.maximum[0]+5.0f;
    const float ymin=bounds.minimum[1]-5.0f;
    const float ymax=bounds.maximum[1]+5.0f;
    const float z=-float(index)*float(dataset.sliceSpacing);
    std::vector<PointVertex> result;
    const std::array<std::uint8_t,4> face{65,184,208,15};
    for(const Vec3 v:{Vec3{xmin,ymin,z},Vec3{xmax,ymin,z},Vec3{xmax,ymax,z},
                      Vec3{xmin,ymin,z},Vec3{xmax,ymax,z},Vec3{xmin,ymax,z}})
        addVertex(result,v,face);
    const std::array<std::uint8_t,4> edge{94,223,255,125};
    addLine(result,{xmin,ymin,z},{xmax,ymin,z},edge);
    addLine(result,{xmax,ymin,z},{xmax,ymax,z},edge);
    addLine(result,{xmax,ymax,z},{xmin,ymax,z},edge);
    addLine(result,{xmin,ymax,z},{xmin,ymin,z},edge);
    return result;
}

std::vector<PointVertex> makeBranchPalette(const Dataset& dataset)
{
    std::vector<PointVertex> result=dataset.vertices; // identical positions
    for(std::size_t i=0;i<result.size();++i)
    {
        auto& v=result[i];
        // The per-slice XYRatio gradient is the authoritative base colour.
        // This alternate branch palette makes it more saturated, without
        // assigning a misleading color from K or the global |Z| range.
        const bool positive=dataset.metadata[i].branch=="(+,-,-)";
        const double t=std::clamp(dataset.metadata[i].localRatio01,0.0,1.0);
        if(positive)
        {
            v.r=static_cast<std::uint8_t>(std::lround(165+90*t));
            v.g=static_cast<std::uint8_t>(std::lround(28+100*t));
            v.b=static_cast<std::uint8_t>(std::lround(30+40*t));
        }
        else
        {
            v.r=static_cast<std::uint8_t>(std::lround(22+60*t));
            v.g=static_cast<std::uint8_t>(std::lround(68+100*t));
            v.b=static_cast<std::uint8_t>(std::lround(175+80*t));
        }
        v.a=245;
    }
    return result;
}

std::vector<std::size_t> makeSliceCounts(const Dataset& dataset)
{
    std::vector<std::size_t> counts(dataset.sliceCount,0);
    for(const auto& info:dataset.metadata)
    {
        const auto index=info.sliceIndex;
        if(index<counts.size()) ++counts[index];
    }
    return counts;
}

// System Segoe UI glyphs are rasterized once to a single OpenGL atlas.
// No font files are bundled or distributed. Metric-based placement and
// width-bounded fitting eliminate overlapping HUD text at all window sizes.
struct LabelVertex
{
    float x,y,z;
    std::uint8_t r,g,b,a;
    float u,v;
};
static_assert(sizeof(LabelVertex)==24);

struct FontAtlas
{
    struct Cell {float u0{},v0{},u1{},v1{};float advance{};};
    std::array<Cell,95> cells{};
    GLuint texture=0;
    static constexpr int atlasW=1024,atlasH=512,cellW=54,cellH=48;
    static constexpr int columns=16;

    void init(GL& gl)
    {
        HDC screen=GetDC(nullptr);
        if(!screen) throw std::runtime_error("Cannot create text atlas screen device");
        HDC memory=CreateCompatibleDC(screen);
        if(!memory)
        {
            ReleaseDC(nullptr,screen);
            throw std::runtime_error("Cannot create text atlas device");
        }
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(info.bmiHeader);
        info.bmiHeader.biWidth=atlasW;
        info.bmiHeader.biHeight=-atlasH; // top-down
        info.bmiHeader.biPlanes=1;
        info.bmiHeader.biBitCount=32;
        info.bmiHeader.biCompression=BI_RGB;
        void* bitmapPixels=nullptr;
        HBITMAP bitmap=CreateDIBSection(memory,&info,DIB_RGB_COLORS,&bitmapPixels,nullptr,0);
        HFONT font=CreateFontW(-30,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,
            DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,L"Segoe UI");
        if(!bitmap || !bitmapPixels || !font)
        {
            if(bitmap) DeleteObject(bitmap);
            if(font) DeleteObject(font);
            DeleteDC(memory);
            ReleaseDC(nullptr,screen);
            throw std::runtime_error("Unable to allocate Windows font atlas");
        }
        const HGDIOBJ oldBitmap=SelectObject(memory,bitmap);
        const HGDIOBJ oldFont=SelectObject(memory,font);
        std::memset(bitmapPixels,0,atlasW*atlasH*4);
        SetBkMode(memory,TRANSPARENT);
        SetTextColor(memory,RGB(255,255,255));
        for(int i=0;i<95;++i)
        {
            const wchar_t c=static_cast<wchar_t>(i+32);
            SIZE extent{};
            if(!GetTextExtentPoint32W(memory,&c,1,&extent)) extent.cx=20;
            const int left=(i%columns)*cellW;
            const int top=(i/columns)*cellH;
            TextOutW(memory,left+3,top+1,&c,1);
            const float width=float(std::clamp(int(extent.cx)+5,6,cellW));
            cells[i]={float(left)/atlasW,float(top)/atlasH,
                      float(left+width)/atlasW,float(top+cellH)/atlasH,
                      float(std::clamp(int(extent.cx)+1,6,cellW))};
        }
        const auto* src=static_cast<const std::uint8_t*>(bitmapPixels);
        std::vector<std::uint8_t> rgba(atlasW*atlasH*4);
        for(std::size_t p=0;p<atlasW*atlasH;++p)
        {
            const auto alpha=std::max({src[p*4],src[p*4+1],src[p*4+2]});
            rgba[p*4]=255;rgba[p*4+1]=255;rgba[p*4+2]=255;rgba[p*4+3]=alpha;
        }
        SelectObject(memory,oldFont);
        SelectObject(memory,oldBitmap);
        DeleteObject(font);
        DeleteObject(bitmap);
        DeleteDC(memory);
        ReleaseDC(nullptr,screen);
        gl.GenTextures(1,&texture);
        gl.ActiveTexture(GL_TEXTURE0);
        gl.BindTexture(GL_TEXTURE_2D,texture);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        gl.TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        gl.TexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,atlasW,atlasH,0,
                      GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    }
    void destroy(GL& gl)
    {
        if(texture) gl.DeleteTextures(1,&texture);
        texture=0;
    }
    const Cell& cell(char c) const
    {
        const int index=(c>=32 && c<=126)?int(c)-32:int('?')-32;
        return cells[static_cast<std::size_t>(index)];
    }
    float measure(std::string_view text) const
    {
        float units=0;
        for(const char c:text) units+=cell(c).advance;
        return units;
    }
    void text(std::vector<LabelVertex>& output,std::string_view content,
              float x,float y,float pixelSize,float maxWidth,
              std::array<std::uint8_t,4> color) const
    {
        if(maxWidth<=4 || content.empty()) return;
        constexpr float reference=39.0f;
        float scale=pixelSize/reference;
        const float measured=measure(content)*scale;
        // Use a readable minimum size; truncate if shrinking would exceed it.
        if(measured>maxWidth) scale=std::max(pixelSize*0.70f/reference,
                                            scale*maxWidth/measured);
        const float bound=x+maxWidth;
        for(std::size_t i=0;i<content.size();++i)
        {
            const Cell& c=cell(content[i]);
            const float next=c.advance*scale;
            if(x+std::max(next,(c.u1-c.u0)*atlasW*scale)>bound) break;
            const float x1=x+(c.u1-c.u0)*atlasW*scale;
            const float y1=y+cellH*scale;
            const auto emit=[&](float vx,float vy,float u,float v)
            {
                output.push_back({vx,vy,0,color[0],color[1],color[2],color[3],u,v});
            };
            emit(x,y,c.u0,c.v0);emit(x1,y,c.u1,c.v0);emit(x1,y1,c.u1,c.v1);
            emit(x,y,c.u0,c.v0);emit(x1,y1,c.u1,c.v1);emit(x,y1,c.u0,c.v1);
            x+=next;
        }
    }
};

struct TextBuffer
{
    GLuint vao=0,vbo=0;
    GLsizei count=0;
    void init(GL& gl)
    {
        gl.GenVertexArrays(1,&vao);
        gl.GenBuffers(1,&vbo);
        gl.BindVertexArray(vao);
        gl.BindBuffer(GL_ARRAY_BUFFER,vbo);
        gl.EnableVertexAttribArray(0);
        gl.VertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(LabelVertex),
                               reinterpret_cast<const void*>(offsetof(LabelVertex,x)));
        gl.EnableVertexAttribArray(1);
        gl.VertexAttribPointer(1,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(LabelVertex),
                               reinterpret_cast<const void*>(offsetof(LabelVertex,r)));
        gl.EnableVertexAttribArray(2);
        gl.VertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(LabelVertex),
                               reinterpret_cast<const void*>(offsetof(LabelVertex,u)));
        gl.BindVertexArray(0);
    }
    void upload(GL& gl,const std::vector<LabelVertex>& geometry)
    {
        count=static_cast<GLsizei>(geometry.size());
        gl.BindBuffer(GL_ARRAY_BUFFER,vbo);
        gl.BufferData(GL_ARRAY_BUFFER,sizeof(LabelVertex)*geometry.size(),
                      geometry.data(),GL_DYNAMIC_DRAW);
    }
    void draw(GL& gl) const
    {
        gl.BindVertexArray(vao);
        gl.DrawArrays(GL_TRIANGLES,0,count);
    }
    void destroy(GL& gl)
    {
        if(vbo) gl.DeleteBuffers(1,&vbo);
        if(vao) gl.DeleteVertexArrays(1,&vao);
        vao=vbo=0;
    }
};

// Native Save dialogs keep artifacts independent of the scientific database.
std::filesystem::path saveFileDialog(HWND owner,const wchar_t* filter,
                                     const wchar_t* extension,const wchar_t* suggested)
{
    wchar_t destination[32768]{};
    for(std::size_t i=0;i<32767 && suggested[i]!=L'\0';++i)
        destination[i]=suggested[i];
    OPENFILENAMEW options{};
    options.lStructSize=sizeof(options);
    options.hwndOwner=owner;
    options.lpstrFile=destination;
    options.nMaxFile=32768;
    options.lpstrFilter=filter;
    options.lpstrDefExt=extension;
    options.Flags=OFN_EXPLORER|OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
    if(!GetSaveFileNameW(&options)) return {};
    return std::filesystem::path(destination);
}

void saveFrameBmp(GL& gl,const std::filesystem::path& file,int width,int height)
{
    if(width<=0 || height<=0 || width>16384 || height>16384)
        throw std::runtime_error("Unsupported screenshot dimensions");
    const std::size_t rowRgba=std::size_t(width)*4;
    std::vector<std::uint8_t> rgba(rowRgba*std::size_t(height));
    gl.ReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
    if(gl.GetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL screenshot readback failed");
    const std::size_t rowBmp=(std::size_t(width)*3+3)&~std::size_t(3);
    const std::size_t pixels=rowBmp*std::size_t(height);
    if(pixels>std::numeric_limits<std::uint32_t>::max()-54)
        throw std::runtime_error("Screenshot exceeds BMP format limit");
    std::array<std::uint8_t,54> header{};
    const auto put16=[&](int index,std::uint16_t value)
    {header[std::size_t(index)]=std::uint8_t(value);header[std::size_t(index+1)]=std::uint8_t(value>>8);};
    const auto put32=[&](int index,std::uint32_t value)
    {for(int i=0;i<4;++i)header[std::size_t(index+i)]=std::uint8_t(value>>(i*8));};
    header[0]='B';header[1]='M';
    put32(2,std::uint32_t(54+pixels));put32(10,54);put32(14,40);
    put32(18,std::uint32_t(width));put32(22,std::uint32_t(height));
    put16(26,1);put16(28,24);put32(34,std::uint32_t(pixels));
    io::StagedOutput staged(file);
    std::ofstream out(staged.temporaryPath(),std::ios::binary|std::ios::trunc);
    if(!out)throw std::runtime_error("Cannot create BMP image");
    out.write(reinterpret_cast<const char*>(header.data()),header.size());
    std::vector<std::uint8_t> scanline(rowBmp,0);
    // BMP stores bottom scanlines first, matching OpenGL's readback order.
    for(int y=0;y<height;++y)
    {
        for(int x=0;x<width;++x)
        {
            const auto src=rgba.data()+(std::size_t(y)*width+x)*4;
            auto dst=scanline.data()+std::size_t(x)*3;
            dst[0]=src[2];dst[1]=src[1];dst[2]=src[0];
        }
        out.write(reinterpret_cast<const char*>(scanline.data()),scanline.size());
    }
    if(!out)throw std::runtime_error("Incomplete BMP output");
    out.close();
    if(!out)throw std::runtime_error("BMP output could not be closed");
    staged.publish();
}

std::string ratioText(double value)
{
    std::ostringstream stream;
    stream<<std::setprecision(17)<<value;
    return stream.str();
}

// Native window + WGL context. This uses only the Windows SDK/OS graphics
// APIs and does not rely on SDL, GLFW, vcpkg, or a bundled renderer DLL.
class Window
{
public:
    HWND handle = nullptr;
    HDC device = nullptr;
    HGLRC context = nullptr;
    bool registered = false;

    ~Window()
    {
        if (context)
        {
            wglMakeCurrent(nullptr,nullptr);
            wglDeleteContext(context);
        }
        if (device && handle) ReleaseDC(handle,device);
        if (handle && IsWindow(handle)) DestroyWindow(handle);
        if (registered) UnregisterClassW(className,GetModuleHandleW(nullptr));
    }

    void open()
    {
        // WGL uses an HDC that stays owned by the window for its lifetime.
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_OWNDC;
        windowClass.lpfnWndProc = &Window::procedure;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.hCursor = LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
        windowClass.lpszClassName = className;
        if (!RegisterClassExW(&windowClass))
            throw std::runtime_error("RegisterClassExW failed");
        registered = true;

        constexpr DWORD style = WS_OVERLAPPEDWINDOW;
        RECT available{};
        if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&available,0))
            available={0,0,1280,800};
        const int initialWidth=std::min(sum3::ui::startupSettings.windowWidth,
            std::max(400,static_cast<int>(available.right-available.left)-44));
        const int initialHeight=std::min(sum3::ui::startupSettings.windowHeight,
            std::max(320,static_cast<int>(available.bottom-available.top)-44));
        RECT rect{0,0,initialWidth,initialHeight};
        AdjustWindowRectEx(&rect,style,FALSE,0);
        handle = CreateWindowExW(0,className,L"SumOf3Cubes - Scientific 3D Lattice",
                                 style,CW_USEDEFAULT,CW_USEDEFAULT,
                                 rect.right-rect.left,rect.bottom-rect.top,
                                 nullptr,nullptr,windowClass.hInstance,nullptr);
        if (!handle) throw std::runtime_error("CreateWindowExW failed");
        device = GetDC(handle);
        if (!device) throw std::runtime_error("GetDC failed");

        PIXELFORMATDESCRIPTOR format{};
        format.nSize = sizeof(format);
        format.nVersion = 1;
        format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        format.iPixelType = PFD_TYPE_RGBA;
        format.cColorBits = 32;
        format.cDepthBits = 24;
        format.cStencilBits = 8;
        format.iLayerType = PFD_MAIN_PLANE;
        const int pixelFormat = ChoosePixelFormat(device,&format);
        if (!pixelFormat || !SetPixelFormat(device,pixelFormat,&format))
            throw std::runtime_error("Unable to configure WGL pixel format");

        context = wglCreateContext(device);
        if (!context || !wglMakeCurrent(device,context))
            throw std::runtime_error("Unable to activate WGL OpenGL context");

        // The first context provides access to the Windows extension used to
        // request a proper 3.3 core profile. On drivers where this extension
        // is absent, the original context can still support GLSL 3.30.
        using CreateContextAttribs = HGLRC (WINAPI *)(HDC,HGLRC,const int*);
        const PROC coreAddress = wglGetProcAddress("wglCreateContextAttribsARB");
        const auto coreValue = reinterpret_cast<std::intptr_t>(coreAddress);
        const auto createCore = (coreAddress && coreValue != 1 && coreValue != 2 &&
                                 coreValue != 3 && coreValue != -1)
            ? reinterpret_cast<CreateContextAttribs>(coreAddress) : nullptr;
        if (createCore)
        {
            constexpr int attributes[] = {
                0x2091,3, // WGL_CONTEXT_MAJOR_VERSION_ARB
                0x2092,3, // WGL_CONTEXT_MINOR_VERSION_ARB
                0x9126,0x00000001, // CORE_PROFILE_BIT_ARB
                0
            };
            const HGLRC coreContext = createCore(device,nullptr,attributes);
            if (coreContext)
            {
                wglMakeCurrent(nullptr,nullptr);
                if (wglMakeCurrent(device,coreContext))
                {
                    wglDeleteContext(context);
                    context = coreContext;
                }
                else
                {
                    wglDeleteContext(coreContext);
                    if (!wglMakeCurrent(device,context))
                        throw std::runtime_error("WGL core context activation failed");
                }
            }
        }
        ShowWindow(handle,SW_SHOW);
        UpdateWindow(handle);
    }

private:
    static constexpr wchar_t className[] = L"SumOf3CubesWin32GL";
    static LRESULT CALLBACK procedure(HWND window,UINT message,WPARAM wparam,LPARAM lparam)
    {
        if (message == WM_CLOSE)
        {
            DestroyWindow(window);
            return 0;
        }
        if (message == WM_DESTROY)
        {
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(window,message,wparam,lparam);
    }
};

// Small resource-free modal value editor: percentages are user supplied,
// not restricted to a hard-coded collection of menu presets.
struct CancellationPercentPrompt
{
    HWND dialog=nullptr, input=nullptr, owner=nullptr;
    std::optional<double> result;
    double initial=1.0;
    static constexpr wchar_t className[]=L"Sum3CancellationPercentPrompt";

    static LRESULT CALLBACK procedure(HWND hwnd,UINT message,WPARAM wp,LPARAM lp)
    {
        if(message==WM_NCCREATE)
        {
            const auto* creation=reinterpret_cast<const CREATESTRUCTW*>(lp);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
        }
        auto* self=reinterpret_cast<CancellationPercentPrompt*>(
            GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(!self)return DefWindowProcW(hwnd,message,wp,lp);
        if(message==WM_CREATE)
        {
            const auto instance=GetModuleHandleW(nullptr);
            CreateWindowExW(0,L"STATIC",
                L"Highlight displayed points within this % of the K=0 plane:",
                WS_CHILD|WS_VISIBLE,18,15,386,23,hwnd,nullptr,instance,nullptr);
            self->input=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",
                WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,
                18,47,200,27,hwnd,reinterpret_cast<HMENU>(102),instance,nullptr);
            wchar_t value[64]{};
            swprintf_s(value,L"%.6g",self->initial);
            SetWindowTextW(self->input,value);
            CreateWindowExW(0,L"STATIC",L"0 = only K=0; 100 = full plotted height (p99 |K|).",
                WS_CHILD|WS_VISIBLE,18,86,390,22,hwnd,nullptr,instance,nullptr);
            CreateWindowExW(0,L"BUTTON",L"OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,
                222,119,83,29,hwnd,reinterpret_cast<HMENU>(IDOK),instance,nullptr);
            CreateWindowExW(0,L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,
                316,119,83,29,hwnd,reinterpret_cast<HMENU>(IDCANCEL),instance,nullptr);
            SetFocus(self->input);
            return 0;
        }
        if(message==WM_COMMAND)
        {
            if(LOWORD(wp)==IDOK)
            {
                wchar_t value[96]{};
                GetWindowTextW(self->input,value,96);
                try
                {
                    std::size_t end=0;
                    const double percent=std::stod(std::wstring(value),&end);
                    if(end!=std::wstring(value).size() || !std::isfinite(percent) ||
                       percent<0.0 || percent>100.0)
                        throw std::invalid_argument("percentage out of bounds");
                    self->result=percent;
                    DestroyWindow(hwnd);
                }
                catch(const std::exception&)
                {
                    MessageBoxW(hwnd,L"Enter a percentage between 0 and 100 (e.g. 1 or 0.25).",
                                L"Invalid cancellation distance",MB_OK|MB_ICONWARNING);
                }
                return 0;
            }
            if(LOWORD(wp)==IDCANCEL) {DestroyWindow(hwnd);return 0;}
        }
        if(message==WM_CLOSE) {DestroyWindow(hwnd);return 0;}
        return DefWindowProcW(hwnd,message,wp,lp);
    }

    std::optional<double> show(HWND parent,double value)
    {
        owner=parent; initial=value;
        WNDCLASSW klass{};
        klass.lpfnWndProc=&CancellationPercentPrompt::procedure;
        klass.hInstance=GetModuleHandleW(nullptr);
        klass.lpszClassName=className;
        klass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        klass.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_WINDOW+1);
        if(!RegisterClassW(&klass) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)
            throw std::runtime_error("Cannot register cancellation percentage editor");
        RECT parentRect{};GetWindowRect(parent,&parentRect);
        const int left=(parentRect.left+parentRect.right-430)/2;
        const int top=(parentRect.top+parentRect.bottom-190)/2;
        dialog=CreateWindowExW(WS_EX_DLGMODALFRAME,className,
            L"Cancellation plane highlight distance",WS_CAPTION|WS_SYSMENU|WS_POPUP,
            left,top,430,190,parent,nullptr,klass.hInstance,this);
        if(!dialog)throw std::runtime_error("Cannot open cancellation percentage editor");
        EnableWindow(parent,FALSE);
        ShowWindow(dialog,SW_SHOW);
        SetFocus(input);
        MSG msg{};
        int status=1;
        while(IsWindow(dialog) && (status=GetMessageW(&msg,nullptr,0,0))>0)
        {
            if(!IsDialogMessageW(dialog,&msg))
            {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        if(IsWindow(dialog))DestroyWindow(dialog);
        EnableWindow(parent,TRUE);
        SetForegroundWindow(parent);
        if(status==0)PostQuitMessage(static_cast<int>(msg.wParam));
        if(status<0)throw std::runtime_error("Windows message loop failed");
        return result;
    }
};

// Native Windows menu bar is deliberately separate from the 3-D canvas.
// Keyboard actions and menu clicks share IDs and an identical dispatcher.
struct ViewerMenus
{
    HMENU root=nullptr,camera=nullptr,sensitivity=nullptr,performance=nullptr,visual=nullptr,
          method=nullptr,
          palette=nullptr,layers=nullptr,thinning=nullptr,interface=nullptr,coordinates=nullptr,
          cancellation=nullptr,transports=nullptr;
};
ViewerMenus createViewerMenu(HWND window)
{
    using namespace ui;
    const HMENU root=CreateMenu();
    if(!root)throw std::runtime_error("CreateMenu failed");
    const auto submenu=[&](const wchar_t* name)->HMENU
    {
        HMENU m=CreatePopupMenu();
        if(!m || !AppendMenuW(root,MF_POPUP,reinterpret_cast<UINT_PTR>(m),name))
            throw std::runtime_error("Unable to create Windows menu");
        return m;
    };
    const auto item=[](HMENU m,UINT_PTR id,const wchar_t* name)
    {
        AppendMenuW(m,MF_STRING,id,name);
    };
    const auto divider=[](HMENU m){AppendMenuW(m,MF_SEPARATOR,0,nullptr);};
    HMENU file=submenu(L"&File");
    item(file,openScanner,L"&Automatic X/Y scanner...\tCtrl+N");
    item(file,exportSlicesCsv,L"Export slice statistics CSV...");
    item(file,exportTransportsCsv,L"Export adjacent-slice delta transports CSV...");
    item(file,exportResearchHtml,L"Export illustrated research report HTML...");
    item(file,exportScreenshot,L"Save viewport image BMP...");
    divider(file);
    item(file,exitApp,L"E&xit");
    HMENU method=submenu(L"&Conversion");
    item(method,viewerScientific,L"Scientific / GMP-exact visualization\tF2");
    item(method,viewerLegacyOriginal,L"Legacy Original / Python conversion (unverified)\tF2");
    HMENU nav=submenu(L"&Camera");
    item(nav,resetCamera,L"&Frame entire field\tR");
    item(nav,focus,L"&Focus selected sample\tF");
    divider(nav);
    item(nav,viewPerspective,L"Perspective view\t1");
    item(nav,viewElevation,L"Elevation view\t2");
    item(nav,viewTop,L"Top-down view\t3");
    item(nav,viewCorridor,L"Slice corridor\t4");
    item(nav,orbit,L"Cinematic &orbit\tP");
    HMENU bookmarks=CreatePopupMenu();
    item(bookmarks,saveCamera1,L"Store position 1\tCtrl+Shift+1");
    item(bookmarks,saveCamera2,L"Store position 2\tCtrl+Shift+2");
    item(bookmarks,saveCamera3,L"Store position 3\tCtrl+Shift+3");
    divider(bookmarks);
    item(bookmarks,restoreCamera1,L"Recall position 1\tCtrl+1");
    item(bookmarks,restoreCamera2,L"Recall position 2\tCtrl+2");
    item(bookmarks,restoreCamera3,L"Recall position 3\tCtrl+3");
    AppendMenuW(nav,MF_POPUP,reinterpret_cast<UINT_PTR>(bookmarks),L"Viewpoint &bookmarks");
    divider(nav);
    item(nav,slower,L"Slower flight\tMouse wheel down");
    item(nav,faster,L"Faster flight\tMouse wheel up");
    HMENU sensitivity=CreatePopupMenu();
    item(sensitivity,sensitivityLow,L"Gentle look (low)");
    item(sensitivity,sensitivityNormal,L"Balanced look (default)");
    item(sensitivity,sensitivityHigh,L"Fast look (high)");
    AppendMenuW(nav,MF_POPUP,reinterpret_cast<UINT_PTR>(sensitivity),L"Look &sensitivity");
    HMENU viz=submenu(L"&Visualizations");
    item(viz,displayPoints,L"Original point cloud");
    item(viz,displayFlows,L"&K flow strands (median traces)");
    item(viz,displayDensity,L"&Density constellations (voxel counts)");
    divider(viz);
    item(viz,displaySliceAtlas,L"Slice atlas / click a slice\t8");
    item(viz,displayKMap,L"Absolute K discovery map\t9");
    item(viz,displayBranchCompare,L"Signed branch comparison\t0");
    divider(viz);
    HMENU pal=CreatePopupMenu();
    item(pal,paletteOriginal,L"Local XY ratio gradient (red +-- / blue -++)");
    item(pal,paletteAurora,L"Aurora / luminous");
    item(pal,paletteSpectrum,L"Display height / spectrum (K only in true-K mode)");
    item(pal,paletteStrata,L"|X| / strata");
    item(pal,paletteBranches,L"Sign / branches with local XY ratio gradient");
    item(pal,paletteAbsoluteK,L"Absolute K / log discovery colour");
    AppendMenuW(viz,MF_POPUP,reinterpret_cast<UINT_PTR>(pal),L"Colour &palettes (V cycles)");
    HMENU coordinates=CreatePopupMenu();
    item(coordinates,coordinatesDiscovery,L"Original per-slice ratio scaling");
    item(coordinates,coordinatesGlobal,L"Comparable global ratio scale");
    AppendMenuW(viz,MF_POPUP,reinterpret_cast<UINT_PTR>(coordinates),L"Plot &coordinates");
    HMENU cancellation=CreatePopupMenu();
    item(cancellation,toggleCancellationPlane,L"Show K = 0 reference plane\tC");
    divider(cancellation);
    item(cancellation,highlightPlaneOff,L"Near-plane highlights off");
    item(cancellation,highlightPlanePointOne,L"Within 0.1% of plane");
    item(cancellation,highlightPlanePointFive,L"Within 0.5% of plane");
    item(cancellation,highlightPlaneOne,L"Within 1% of plane");
    item(cancellation,highlightPlaneTwo,L"Within 2% of plane");
    item(cancellation,highlightPlaneFive,L"Within 5% of plane");
    item(cancellation,highlightPlaneCustom,L"Custom distance percentage...");
    AppendMenuW(viz,MF_POPUP,reinterpret_cast<UINT_PTR>(cancellation),
                L"&Cancellation plane / near K=0");
    divider(viz);
    item(viz,toggleLowKBig,L"Emphasize |K| < 1000 (gold, up to 100x diameter; GPU limited)");
    divider(viz);
    item(viz,toggleGlow,L"Particle glow\tO");
    item(viz,toggleGrid,L"World reference grid\tG");
    item(viz,toggleCube,L"Bounding cube\tB");
    item(viz,toggleFootprint,L"Occupancy floor heatmap\tM");
    item(viz,largerPoints,L"Larger particles\t+");
    item(viz,smallerPoints,L"Smaller particles\t-");
    HMENU layers=submenu(L"&Slices");
    item(layers,sliceAll,L"All slices\tT");
    item(layers,sliceSpotlight,L"Selected-slice spotlight\tT");
    item(layers,sliceIsolated,L"Selected slice only\tT");
    divider(layers);
    item(layers,slicePrevious,L"Previous slice\tPage Down");
    item(layers,sliceNext,L"Next slice\tPage Up");
    HMENU transport=CreatePopupMenu();
    item(transport,deltaTransportsOff,L"Adjacent |X| transports off");
    item(transport,deltaTransportsNearest,L"Observed nearest neighbors (bounded deltas)");
    item(transport,deltaTransportsExact,L"Exact magnitude delta: |Y|+3, |Z|+1");
    AppendMenuW(layers,MF_POPUP,reinterpret_cast<UINT_PTR>(transport),
                L"Adjacent-|X| delta transports");
    HMENU thin=CreatePopupMenu();
    item(thin,thin1,L"All layers");
    item(thin,thin2,L"Every second layer");
    item(thin,thin5,L"Every fifth layer");
    item(thin,thin10,L"Every tenth layer");
    item(thin,thin25,L"Every 25th layer");
    item(thin,thin50,L"Every 50th layer");
    item(thin,thin100,L"Every 100th layer");
    AppendMenuW(layers,MF_POPUP,reinterpret_cast<UINT_PTR>(thin),L"Layer &thinning ([ / ])");
    HMENU perf=submenu(L"&Performance");
    item(perf,perfLow,L"Economy (default, 30 FPS)");
    item(perf,perfBalanced,L"Balanced (60 FPS)");
    item(perf,perfHigh,L"Ultra (120 FPS)");
    HMENU interface=submenu(L"&Interface");
    item(interface,clearSelection,L"Clear selected point\tX / Delete");
    item(interface,copyInspection,L"Copy exact sample metadata\tCtrl+C");
    item(interface,toggleInspector,L"Point inspector\tI");
    divider(interface);
    item(interface,toggleCompass,L"Orientation compass and elevation");
    item(interface,toggleReticle,L"Center reticle while looking");
    item(interface,toggleHud,L"Show viewport controls\tH");
    item(interface,toggleHistogram,L"Show slice distribution\tL");
    item(interface,showGuide,L"Keyboard shortcuts\tF1");
    item(interface,openManual,L"Open user manual (PDF)...");
    if(!SetMenu(window,root))
    {
        DestroyMenu(root);
        throw std::runtime_error("SetMenu failed");
    }
    DrawMenuBar(window);
    // The window owns root and all attached popup menus until destroyed.
    return {root,nav,sensitivity,perf,viz,method,pal,layers,thin,interface,coordinates,cancellation,transport};
}
} // namespace

int showViewer(const Dataset& dataset, float initialPointSize)
{
    if (dataset.vertices.empty()) throw std::runtime_error("empty data set");
    SetProcessDPIAware();
    Window window;
    window.open();
    const char* title = dataset.viewBranch == ViewBranch::LegacyPython
        ? "SumOf3Cubes Studio - LEGACY ORIGINAL Python conversion (unverified)"
        : dataset.verticalMapping == VerticalMapping::ActualK
            ? "SumOf3Cubes Studio - SCIENTIFIC / TRUE K"
            : "SumOf3Cubes Studio - SCIENTIFIC / BRANCH sign(X)*|K| (NOT true K)";
    SetWindowTextA(window.handle,title);
    GL gl;
    gl.load();
    std::cerr<<"OpenGL renderer: "<<gl.GetString(GL_RENDERER)
             <<" ("<<gl.GetString(GL_VERSION)<<")\n";
    const GLuint program=linkProgram(gl);
    GpuBuffer points,branchPoints,densityCloud,flowStrands,flowProfiles,cube,grid,
              cancellationPlane,cancellationHighlights,lowKPoints,deltaLines,
              footprint,sliceCurtain,background,selectedPoint,hud;
    GpuBuffer absoluteKPoints,globalPoints,globalBranches,globalAbsK,studyShapes;
    GpuBuffer globalFlowStrands,globalFlowProfiles,globalDensity,globalFootprint;
    TextBuffer studyLabels;
    TextBuffer labels;
    FontAtlas font;
    bool cursorHidden=false;
    int returnMode=0; // 100/101 request reloading the other native conversion branch
    try
    {
        points.init(gl,GL_STATIC_DRAW);
        absoluteKPoints.init(gl,GL_STATIC_DRAW);
        globalPoints.init(gl,GL_STATIC_DRAW);
        globalBranches.init(gl,GL_STATIC_DRAW);
        globalAbsK.init(gl,GL_STATIC_DRAW);
        studyShapes.init(gl,GL_DYNAMIC_DRAW);
        globalFlowStrands.init(gl,GL_STATIC_DRAW);
        globalFlowProfiles.init(gl,GL_STATIC_DRAW);
        globalDensity.init(gl,GL_STATIC_DRAW);
        globalFootprint.init(gl,GL_STATIC_DRAW);
        studyLabels.init(gl);
        branchPoints.init(gl,GL_STATIC_DRAW);
        densityCloud.init(gl,GL_STATIC_DRAW);
        flowStrands.init(gl,GL_STATIC_DRAW);
        flowProfiles.init(gl,GL_STATIC_DRAW);
        cube.init(gl,GL_STATIC_DRAW);
        grid.init(gl,GL_STATIC_DRAW);
        cancellationPlane.init(gl,GL_STATIC_DRAW);
        cancellationHighlights.init(gl,GL_DYNAMIC_DRAW);
        lowKPoints.init(gl,GL_DYNAMIC_DRAW);
        deltaLines.init(gl,GL_DYNAMIC_DRAW);
        footprint.init(gl,GL_STATIC_DRAW);
        sliceCurtain.init(gl,GL_DYNAMIC_DRAW);
        background.init(gl,GL_DYNAMIC_DRAW);
        selectedPoint.init(gl,GL_DYNAMIC_DRAW);
        hud.init(gl,GL_DYNAMIC_DRAW);
        labels.init(gl);
        font.init(gl);
        points.upload(gl,dataset.vertices);
        // Avoid allocating three secondary representations on low-memory GPUs.
        // Scientific points load immediately; optional statistics and branch
        // recolouring are constructed once, only after the user requests them.
        bool branchReady=false, densityReady=false, flowReady=false;
        bool absoluteReady=false,globalReady=false,globalBranchReady=false,globalAbsReady=false;
        bool globalFlowReady=false,globalDensityReady=false,globalFootprintReady=false;
        research::Atlas atlas;
        bool atlasReady=false;
        std::vector<PointVertex> globalPositions;
        Bounds globalBounds=dataset.bounds;
        const auto ensureAtlas=[&]()
        {
            if(!atlasReady) { atlas=research::makeAtlas(dataset); atlasReady=true; }
        };
        const auto ensureAbsolute=[&]()
        {
            if(!absoluteReady)
            {
                absoluteKPoints.upload(gl,research::makeAbsoluteKPalette(dataset));
                absoluteReady=true;
            }
        };
        const auto ensureGlobal=[&]()
        {
            if(!globalReady)
            {
                ensureAtlas();
                globalPositions=research::makeGlobalRatioVertices(dataset,atlas);
                globalBounds=scene::boundsForHorizontalProjection(dataset,globalPositions);
                globalPoints.upload(gl,globalPositions);
                globalReady=true;
            }
        };
        const auto ensureRepresentation=[&](int mode)
        {
            if(mode==2 && !densityReady)
            {
                const auto summary=visual::makeDensityStars(dataset);
                densityCloud.upload(gl,summary.stars);
                densityReady=true;
                std::cerr<<"Density voxels: "<<summary.stars.size()<<"\n";
            }
            else if(mode==1 && !flowReady)
            {
                const auto flow=visual::makeFlowStrands(dataset);
                const auto profile=visual::makeFlowStrands(dataset,true);
                flowStrands.upload(gl,flow.segments);
                flowProfiles.upload(gl,profile.segments);
                flowReady=true;
                std::cerr<<"K flow edges: "<<flow.connectedPairs<<"\n";
            }
        };
        const auto ensureBranches=[&]()
        {
            if(!branchReady)
            {
                branchPoints.upload(gl,makeBranchPalette(dataset));
                branchReady=true;
            }
        };
        const auto ensureGlobalRepresentation=[&](int mode)
        {
            ensureGlobal();
            if(mode==1 && !globalFlowReady)
            {
                globalFlowStrands.upload(gl,visual::makeFlowStrands(dataset,false,&globalPositions).segments);
                globalFlowProfiles.upload(gl,visual::makeFlowStrands(dataset,true,&globalPositions).segments);
                globalFlowReady=true;
            }
            if(mode==2 && !globalDensityReady)
            {
                globalDensity.upload(gl,visual::makeDensityStars(dataset,0,0,1,&globalPositions).stars);
                globalDensityReady=true;
            }
        };
        cube.upload(gl,makeCube(dataset.bounds));
        grid.upload(gl,makeGrid(dataset.bounds));
        cancellationPlane.upload(gl,makeCancellationPlane(dataset.bounds));
        // Occupancy footprint involves a full traversal and a GPU allocation.
        // Economy startup leaves it unbuilt, not merely invisible.
        bool footprintReady=false;
        const std::vector<std::size_t> sliceCounts=makeSliceCounts(dataset);
        const std::size_t peakCount=sliceCounts.empty()?0:*std::max_element(
            sliceCounts.begin(),sliceCounts.end());

        gl.Enable(GL_BLEND);
        gl.Disable(GL_MULTISAMPLE); // lowest GPU cost; opt in to MSAA in higher preset
        gl.Enable(GL_PROGRAM_POINT_SIZE);
        gl.BlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        gl.UseProgram(program);
        const auto uniform=[&](const char* name)
        {
            const GLint location=gl.GetUniformLocation(program,name);
            if(location<0) throw std::runtime_error(std::string("GLSL uniform missing: ")+name);
            return location;
        };
        const GLint projectionUniform=uniform("uViewProjection");
        const GLint sizeUniform=uniform("uPointSize");
        const GLint primitiveUniform=uniform("uPrimitive");
        const GLint paletteUniform=uniform("uPalette");
        const GLint visualizationUniform=uniform("uVisualization");
        const GLint opacityUniform=uniform("uCloudOpacity");
        const GLint summaryUniform=uniform("uSummary");
        const GLint sliceModeUniform=uniform("uSliceMode");
        const GLint sliceCenterUniform=uniform("uSliceCenter");
        const GLint sliceIntervalUniform=uniform("uSliceInterval");
        const GLint sliceSpacingUniform=uniform("uSliceSpacing");
        const GLint eyeUniform=uniform("uEye");
        const GLint radiusUniform=uniform("uSceneRadius");
        const GLint yLowUniform=uniform("uYLow");
        const GLint yHighUniform=uniform("uYHigh");
        const GLint zLowUniform=uniform("uZLow");
        const GLint zHighUniform=uniform("uZHigh");
        const GLint fontUniform=uniform("uFont");
        gl.Uniform1i(fontUniform,0);
        gl.Uniform1f(sliceSpacingUniform,float(dataset.sliceSpacing));
        gl.Uniform1f(yLowUniform,dataset.bounds.minimum[1]);
        gl.Uniform1f(yHighUniform,dataset.bounds.maximum[1]);
        gl.Uniform1f(zLowUniform,dataset.bounds.minimum[2]);
        gl.Uniform1f(zHighUniform,dataset.bounds.maximum[2]);

        Camera camera;
        RECT initialRect{};
        GetClientRect(window.handle,&initialRect);
        scene::frameDataset(camera,dataset.bounds,
            std::max(1L,initialRect.right-initialRect.left),
            std::max(1L,initialRect.bottom-initialRect.top));
        std::array<Camera,3> bookmarks{};
        std::array<bool,3> bookmarkValid{};
        std::filesystem::path screenshotToSave;
        Camera homeCamera=camera;
        fly::Controller flight;
        bool running=true;
        bool looking=false;
        bool showCube=dataset.viewBranch==ViewBranch::LegacyPython ||
            sum3::ui::startupSettings.boundingCube;
        bool showGrid=sum3::ui::startupSettings.grid; // Economy startup: no grid GPU pass.
        bool showCancellationPlane=dataset.viewBranch!=ViewBranch::LegacyPython;
        // The immutable Python baseline never displayed a cancellation plane.
        double cancellationPercent=-1.0; // disabled; zero is a valid exact-K=0 filter
        std::size_t cancellationCount=0;
        bool showLowKBig=false;
        std::size_t lowKCount=0;
        int deltaTransportMode=0; // 0 off; 1 bounded nearest; 2 exact (+3,+1) in |Y|,|Z|
        visual::TransportResult transportStats;
        bool showGlow=sum3::ui::startupSettings.glow; // Never enable expensive pass implicitly.
        bool showFootprint=sum3::ui::startupSettings.footprint; // No heatmap pass.
        bool showHud=true;
        bool showHistogram=false; // Optional plot; never crowds the initial viewport.
        bool showInfo=true;
        bool showHelp=false;
        bool orbiting=false;
        bool showCompass=true;
        bool showReticle=false;
        int performancePreset=sum3::ui::startupSettings.performancePreset; // Always lowest at startup.
        int visualization=0; // 0 original cloud, 1 median flow strands, 2 density stars
        int lookSensitivity=1; // 0 gentle, 1 balanced, 2 fast
        constexpr float sensitivities[]{0.0014f,0.0028f,0.0050f};
        int palette=sum3::ui::startupSettings.palette; // Scientific palette.
        bool globalCoordinates=false;
        const auto& activeBounds=[&]() -> const Bounds&
        {
            return globalCoordinates ? globalBounds : dataset.bounds;
        };
        int atlasPage=0;
        int studyMode=-1,studyW=-1,studyH=-1,studyPage=-1;
        GLsizei studyTriangles=0,studyLineCount=0;
        int sliceMode=0; // full, spotlight, isolated
        int sliceInterval=1; // purely visual sampling of all slices
        constexpr int intervals[]{1,2,5,10,25,50,100};
        int intervalPosition=0;
        int currentSlice=static_cast<int>(dataset.sliceCount/2);
        int builtCurtainSlice=-1;
        int densitySliceMode=-1,densitySlice=-1,densityInterval=-1;
        bool densityWasGlobal=false;
        const ViewerMenus nativeMenus=createViewerMenu(window.handle);
        RAWINPUTDEVICE mouseDevice{};
        mouseDevice.usUsagePage=0x01; // generic desktop
        mouseDevice.usUsage=0x02; // mouse, relative raw deltas
        mouseDevice.dwFlags=0; // only when this window has focus
        mouseDevice.hwndTarget=window.handle;
        if(!RegisterRawInputDevices(&mouseDevice,1,sizeof(mouseDevice)))
            throw std::runtime_error("Raw mouse registration failed (GetLastError="+
                                     std::to_string(GetLastError())+")");
        float pointSize=std::min(initialPointSize,sum3::ui::startupSettings.maxPointSize);
        float fps=float(sum3::ui::startupSettings.maxFramesPerSecond);
        std::size_t selection=dataset.vertices.size();
        std::string status;
        int backgroundWidth=0,backgroundHeight=0;
        auto lastFrame=std::chrono::steady_clock::now();
        const auto pointSelected=[&] {return selection<dataset.metadata.size();};
        const auto currentVertices=[&]() -> const std::vector<PointVertex>&
        {
            return globalCoordinates ? globalPositions : dataset.vertices;
        };
        const auto refreshSelectionMarker=[&]()
        {
            if(!pointSelected())return;
            const auto& p=currentVertices()[selection];
            selectedPoint.upload(gl,{{p.x,p.y,p.z,255,255,255,255}});
        };
        const auto copySelected=[&]()
        {
            if(!pointSelected()) {status="SELECT A SAMPLE BEFORE COPYING";return;}
            const auto value=inspectionText(dataset.metadata[selection]);
            if(!OpenClipboard(window.handle)) {status="CLIPBOARD IS BUSY";return;}
            EmptyClipboard();
            // Scientific fields contain ASCII, so a direct widening is lossless.
            const std::wstring wide(value.begin(),value.end());
            HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,(wide.size()+1)*sizeof(wchar_t));
            if(memory)
            {
                if(void* target=GlobalLock(memory))
                {
                    std::memcpy(target,wide.c_str(),(wide.size()+1)*sizeof(wchar_t));
                    GlobalUnlock(memory);
                    if(SetClipboardData(CF_UNICODETEXT,memory))
                        {memory=nullptr;status="EXACT SAMPLE METADATA COPIED";}
                }
                if(memory)GlobalFree(memory);
            }
            CloseClipboard();
        };
        const auto stopLook=[&]()
        {
            if(!looking) return;
            looking=false;
            if(GetCapture()==window.handle) ReleaseCapture();
            if(cursorHidden)
            {
                ShowCursor(TRUE);
                cursorHidden=false;
            }
            // Raw mouse input never warps the pointer: no synthetic WM_MOUSEMOVE
            // feedback, cursor teleportation or unwanted heading changes.
            flight.resetMotion();
        };
        const auto startLook=[&]()
        {
            if(looking || visualization>=3) return;
            orbiting=false;
            looking=true;
            SetFocus(window.handle);
            SetCapture(window.handle);
            ShowCursor(FALSE);
            cursorHidden=true;
        };
        const auto clearSelection=[&]()
        {
            selection=dataset.vertices.size();
            showInfo=false;
            selectedPoint.upload(gl,{});
            status="SELECTION CLEARED";
        };
        const auto resetView=[&]()
        {
            orbiting=false;
            RECT rect{};
            GetClientRect(window.handle,&rect);
            scene::frameDataset(camera,activeBounds(),
                std::max(1L,rect.right-rect.left),
                std::max(1L,rect.bottom-rect.top));
            homeCamera=camera;
            flight.resetMotion();
            status="CAMERA RESET  /  FULL FIELD";
        };
        const auto preset=[&](int view)
        {
            resetView();
            if(view==2) {camera.yaw=0.0f;camera.pitch=0.0f;status="VIEW 2  /  ELEVATION";}
            if(view==3) {camera.yaw=0.0f;camera.pitch=1.48f;status="VIEW 3  /  TOP-DOWN";}
            if(view==4) {camera.yaw=1.5707963f;camera.pitch=0.07f;status="VIEW 4  /  SLICE CORRIDOR";}
            if(view==1) status="VIEW 1  /  PERSPECTIVE";
        };
        const auto pick=[&](int x,int y)
        {
            RECT rect{};
            GetClientRect(window.handle,&rect);
            const int w=rect.right-rect.left,h=rect.bottom-rect.top;
            if(w<=0||h<=0)return;
            if(visualization==2)
            {
                // Aggregate centroids are not individual scientific records.
                status="DENSITY STAR IS AN AGGREGATE / PRESS 5 TO PICK RAW POINTS";
                return;
            }
            updateClipPlanes(camera,activeBounds());
            const std::size_t found=pickPoint(dataset,currentVertices(),viewProjection(camera,w,h),
                w,h,float(x),float(y),sliceMode,currentSlice,sliceInterval);
            if(found==dataset.vertices.size())
            {
                status="NO SAMPLE NEAR CURSOR  /  CLICK ANOTHER POINT";
                return;
            }
            selection=found;
            showInfo=true;
            refreshSelectionMarker();
            std::cout<<"\nSelected sample #"<<selection<<"\n"
                     <<inspectionText(dataset.metadata[selection])<<"\n"<<std::flush;
            status="SAMPLE #"+std::to_string(selection)+" SELECTED  /  X TO DISMISS";
        };
        const auto uiClick=[&](int x,int y)->bool
        {
            if(visualization>=3)
            {
                RECT bounds{};
                GetClientRect(window.handle,&bounds);
                const int width=bounds.right-bounds.left;
                const int height=bounds.bottom-bounds.top;
                ensureAtlas();
                std::size_t index=dataset.vertices.size();
                bool targetHit=false;
                if(visualization==3)
                {
                    const float cx=48.0f,cy=166.0f;
                    const float cellW=float(std::max(300,width-96))/8.0f;
                    const float cellH=float(std::max(260,height-246))/6.0f;
                    const int col=int((float(x)-cx)/cellW);
                    const int row=int((float(y)-cy)/cellH);
                    if(x>=cx && y>=cy && col>=0 && col<8 && row>=0 && row<6)
                    {
                        targetHit=true;
                        const std::size_t slice=std::size_t(atlasPage)*48+std::size_t(row*8+col);
                        if(slice<atlas.slices.size())
                        {
                            currentSlice=int(slice);
                            index=atlas.slices[slice].minimumIndex;
                        }
                    }
                }
                if(visualization==4)
                {
                    const float cx=78.0f,cy=173.0f;
                    const float cw=float(std::max(300,width-156));
                    const float ch=float(std::max(230,height-290));
                    if(x>=cx && x<cx+cw && y>=cy && y<cy+ch)
                    {
                        targetHit=true;
                        const int bx=std::clamp(int((x-cx)/cw*research::Atlas::columns),0,
                            research::Atlas::columns-1);
                        const int by=std::clamp(int((y-cy)/ch*research::Atlas::rows),0,
                            research::Atlas::rows-1);
                        index=atlas.cell(bx,by).minimumIndex;
                    }
                }
                if(visualization==5)
                {
                    const float left=75.0f,chartWidth=float(std::max(320,width-150));
                    const float plotHeight=std::max(90.0f,(height-305)*0.48f);
                    for(int branch=0;branch<2;++branch)
                    {
                        const float top=167.0f+branch*(plotHeight+62.0f);
                        if(float(x)<left || float(x)>=left+chartWidth ||
                           float(y)<top || float(y)>=top+plotHeight+25.0f)continue;
                        targetHit=true;
                        const std::size_t slice=std::min<std::size_t>(atlas.sliceCount-1,
                            std::size_t((float(x)-left)/chartWidth*atlas.sliceCount));
                        // A chart click chooses the minimum-|K| observation in
                        // the corresponding displayed branch/slice bucket.
                        constexpr std::size_t buckets=112;
                        const std::size_t bucket=(slice*buckets)/atlas.sliceCount;
                        for(std::size_t si=0;si<atlas.sliceCount;++si)
                        {
                            if(si*buckets/atlas.sliceCount!=bucket)continue;
                            const auto& candidate=atlas.branchSlices[si][branch];
                            if(!candidate.present())continue;
                            if(index>=dataset.vertices.size() || research::integerMagnitudeLess(
                                candidate.minimumAbsK,dataset.metadata[index].absK))
                                index=candidate.minimumIndex;
                        }
                        break;
                    }
                }
                if(index<dataset.vertices.size())
                {
                    selection=index;
                    showInfo=true;
                    currentSlice=int(dataset.metadata[index].sliceIndex);
                    sliceMode=1;
                    visualization=0;
                    refreshSelectionMarker();
                    status="REGION OPENED / MINIMUM |K| OBSERVATION SELECTED";
                }
                else if(targetHit) status="NO OBSERVATIONS IN THE SELECTED TILE";
                return true;
            }
            if(!showHud)return false;
            RECT rect{};
            GetClientRect(window.handle,&rect);
            const auto l=hudLayout(rect.right-rect.left,rect.bottom-rect.top,
                                   pointSelected()&&showInfo);
            if(showHelp)
            {
                showHelp=false;
                status="HELP CLOSED";
                return true;
            }
            if(pointSelected()&&showInfo&&l.close.contains(x,y))
            {
                clearSelection();
                return true;
            }
            if(l.palette.contains(x,y))
            {
                // Use the same resource initialization as the native palette menu.
                palette=(palette+1)%6;
                if(palette==4)
                {
                    ensureBranches();
                    if(globalCoordinates && !globalBranchReady)
                    {
                        auto vertices=makeBranchPalette(dataset);
                        for(std::size_t i=0;i<vertices.size();++i)
                            vertices[i].x=globalPositions[i].x;
                        globalBranches.upload(gl,vertices);
                        globalBranchReady=true;
                    }
                }
                if(palette==5)
                {
                    ensureAbsolute();
                    if(globalCoordinates && !globalAbsReady)
                    {
                        auto vertices=research::makeAbsoluteKPalette(dataset);
                        for(std::size_t i=0;i<vertices.size();++i)
                            vertices[i].x=globalPositions[i].x;
                        globalAbsK.upload(gl,vertices);
                        globalAbsReady=true;
                    }
                }
                return true;
            }
            if(l.help.contains(x,y))
            {
                showHelp=true;
                return true;
            }
            if(l.info.contains(x,y) && pointSelected())
            {
                showInfo=!showInfo;
                return true;
            }
            if(showHistogram && l.histogram.contains(x,y) && !sliceCounts.empty())
            {
                const float fraction=std::clamp((float(x)-l.histogram.x-14.0f)/
                    std::max(1.0f,l.histogram.w-28.0f),0.0f,0.999999f);
                currentSlice=std::clamp(int(fraction*dataset.sliceCount),0,
                                        static_cast<int>(dataset.sliceCount)-1);
                sliceMode=1;
                status="SLICE SPOTLIGHT  /  INDEX "+std::to_string(currentSlice);
                return true;
            }
            // UI panels never pick points that happen to be behind them.
            if(pointSelected()&&showInfo&&l.inspector.contains(x,y))return true;
            if(l.header.contains(x,y))return true;
            if(showCompass && rect.right-rect.left>=740 && rect.bottom-rect.top>=300 &&
               HudRect{20,110,218,70}.contains(x,y))return true;
            return false;
        };

        const auto refreshCancellationHighlights=[&]()
        {
            if(cancellationPercent<0.0)
            {
                cancellationHighlights.upload(gl,{});
                cancellationCount=0;
                return;
            }
            if(globalCoordinates)ensureGlobal();
            auto highlighted=visual::makeCancellationHighlight(
                dataset,cancellationPercent,globalCoordinates?&globalPositions:nullptr);
            cancellationCount=highlighted.displayedMatches;
            cancellationHighlights.upload(gl,highlighted.vertices);
        };
        const auto refreshLowK=[&]()
        {
            if(!showLowKBig){lowKPoints.upload(gl,{});lowKCount=0;return;}
            if(globalCoordinates)ensureGlobal();
            auto matching=visual::makeLowKEmphasis(dataset,
                globalCoordinates?&globalPositions:nullptr);
            lowKCount=matching.size();
            lowKPoints.upload(gl,matching);
        };
        const auto refreshTransports=[&]()
        {
            if(deltaTransportMode==0){deltaLines.upload(gl,{});transportStats={};return;}
            if(globalCoordinates)ensureGlobal();
            visual::TransportOptions options;
            options.exactDelta=deltaTransportMode==2;
            transportStats=visual::makeDeltaTransports(dataset,options,
                globalCoordinates?&globalPositions:nullptr);
            deltaLines.upload(gl,transportStats.lines);
            std::cerr<<"Displayed adjacent-|X| delta transports: "<<transportStats.matched
                     <<" ("<<transportStats.changedKSign<<" K sign flips)";
            if(dataset.sampleStride>1)std::cerr<<" [preview subset; not population count]";
            std::cerr<<"\n";
            for(const auto& [delta,count]:transportStats.deltaHistogram)
                std::cerr<<"  d|Y|="<<delta.first<<" d|Z|="<<delta.second
                         <<" links="<<count<<"\n";
        };
        const auto cancellationStatus=[&]()
        {
            if(cancellationPercent<0.0)return std::string("NEAR K=0 HIGHLIGHTS OFF");
            std::ostringstream out;
            out<<std::setprecision(4)<<cancellationPercent<<"% OF P99 |K| <= "
               <<std::setprecision(7)<<dataset.kLimit*(cancellationPercent/100.0)
               <<"  /  "<<cancellationCount<<" DISPLAYED POINTS";
            if(dataset.sampleStride>1)out<<" (SAMPLED)";
            return out.str();
        };

        const auto syncMenu=[&]()
        {
            using namespace ui;
            const auto check=[&](HMENU menu,unsigned id,bool enabled)
            {
                CheckMenuItem(menu,id,MF_BYCOMMAND|(enabled?MF_CHECKED:MF_UNCHECKED));
            };
            CheckMenuRadioItem(nativeMenus.method,viewerScientific,viewerLegacyOriginal,
                dataset.viewBranch==ViewBranch::Scientific?viewerScientific:viewerLegacyOriginal,
                MF_BYCOMMAND);
            CheckMenuRadioItem(nativeMenus.palette,paletteOriginal,paletteBranches,
                palette<=4?paletteOriginal+static_cast<unsigned>(palette):paletteOriginal,MF_BYCOMMAND);
            check(nativeMenus.palette,paletteAbsoluteK,palette==5);
            const unsigned selectedMode=visualization<3?
                displayPoints+static_cast<unsigned>(visualization):
                visualization==3?displaySliceAtlas:
                visualization==4?displayKMap:displayBranchCompare;
            for(unsigned id: {unsigned(displayPoints),unsigned(displayFlows),unsigned(displayDensity),
                              unsigned(displaySliceAtlas),unsigned(displayKMap),unsigned(displayBranchCompare)})
                check(nativeMenus.visual,id,id==selectedMode);
            CheckMenuRadioItem(nativeMenus.coordinates,coordinatesDiscovery,coordinatesGlobal,
                 globalCoordinates?coordinatesGlobal:coordinatesDiscovery,MF_BYCOMMAND);
            CheckMenuRadioItem(nativeMenus.layers,sliceAll,sliceIsolated,
                               sliceAll+static_cast<unsigned>(sliceMode),MF_BYCOMMAND);
            CheckMenuRadioItem(nativeMenus.sensitivity,sensitivityLow,sensitivityHigh,
                               sensitivityLow+static_cast<unsigned>(lookSensitivity),MF_BYCOMMAND);
            CheckMenuRadioItem(nativeMenus.thinning,thin1,thin100,
                               thin1+static_cast<unsigned>(intervalPosition),MF_BYCOMMAND);
            check(nativeMenus.camera,orbit,orbiting);
            check(nativeMenus.visual,toggleGlow,showGlow);
            check(nativeMenus.visual,toggleLowKBig,showLowKBig);
            check(nativeMenus.transports,deltaTransportsOff,deltaTransportMode==0);
            check(nativeMenus.transports,deltaTransportsNearest,deltaTransportMode==1);
            check(nativeMenus.transports,deltaTransportsExact,deltaTransportMode==2);
            check(nativeMenus.visual,toggleGrid,showGrid);
            check(nativeMenus.cancellation,toggleCancellationPlane,showCancellationPlane);
            check(nativeMenus.cancellation,highlightPlaneOff,cancellationPercent<0.0);
            for(const auto& option : {std::pair{highlightPlanePointOne,0.1},
                  std::pair{highlightPlanePointFive,0.5},
                  std::pair{highlightPlaneOne,1.0},
                  std::pair{highlightPlaneTwo,2.0},
                  std::pair{highlightPlaneFive,5.0}})
                check(nativeMenus.cancellation,option.first,cancellationPercent==option.second);
            check(nativeMenus.cancellation,highlightPlaneCustom,cancellationPercent>=0.0 &&
                  cancellationPercent!=0.1 && cancellationPercent!=0.5 &&
                  cancellationPercent!=1.0 && cancellationPercent!=2.0 &&
                  cancellationPercent!=5.0);
            check(nativeMenus.visual,toggleCube,showCube);
            check(nativeMenus.visual,toggleFootprint,showFootprint);
            check(nativeMenus.interface,toggleCompass,showCompass);
            check(nativeMenus.interface,toggleReticle,showReticle);
            check(nativeMenus.interface,toggleHud,showHud);
            check(nativeMenus.interface,toggleHistogram,showHistogram);
            check(nativeMenus.interface,toggleInspector,showInfo);
            check(nativeMenus.interface,showGuide,showHelp);
            CheckMenuRadioItem(nativeMenus.performance,perfLow,perfHigh,
                perfLow+static_cast<unsigned>(performancePreset),MF_BYCOMMAND);
        };
        const auto action=[&](unsigned id)
        {
            using namespace ui;
            if(id==exitApp){running=false;return;}
            if(id==viewerScientific || id==viewerLegacyOriginal)
            {
                if ((id==viewerScientific) != (dataset.viewBranch==ViewBranch::Scientific))
                {
                    stopLook();
                    returnMode=id==viewerScientific?100:101;
                    running=false;
                }
                return;
            }
            if (dataset.viewBranch==ViewBranch::LegacyPython)
            {
                // Keep the historical conversion isolated from modern derived
                // projections and palettes. Switching methods is explicit.
                if ((id>=displayFlows && id<=displayDensity) ||
                    (id==displaySliceAtlas || id==displayKMap || id==displayBranchCompare) ||
                    (id>=paletteOriginal && id<=paletteBranches) ||
                    id==paletteAbsoluteK || id==coordinatesGlobal ||
                    id==toggleLowKBig || id==toggleCancellationPlane ||
                    id==exportSlicesCsv || id==exportTransportsCsv ||
                    id==exportResearchHtml || id==deltaTransportsNearest ||
                    id==deltaTransportsExact || id==toggleFootprint ||
                    (id>=highlightPlaneOff && id<=highlightPlaneCustom))
                {
                    status="LEGACY ORIGINAL IS FROZEN / SWITCH TO SCIENTIFIC FOR ANALYSIS";
                    return;
                }
            }
            if(id==openManual)
            {
                std::vector<wchar_t> module(32768);
                const DWORD n=GetModuleFileNameW(nullptr,module.data(),
                    static_cast<DWORD>(module.size()));
                if(!n || n>=module.size()){status="CANNOT LOCATE MANUAL";return;}
                const auto folder=std::filesystem::path(
                    std::wstring(module.data(),n)).parent_path();
                const auto rootManual=folder.parent_path().parent_path()/L"USER_MANUAL.pdf";
                const auto portableManual=folder/L"USER_MANUAL.pdf";
                const auto& manual=std::filesystem::exists(rootManual)?rootManual:portableManual;
                if(!std::filesystem::exists(manual))
                {status="USER_MANUAL.PDF NOT FOUND IN PROJECT ROOT";return;}
                if(reinterpret_cast<INT_PTR>(ShellExecuteW(window.handle,L"open",
                    manual.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
                    status="WINDOWS COULD NOT OPEN USER_MANUAL.PDF";
                return;
            }
            if(id==openScanner)
            {
                std::vector<wchar_t> module(32768);
                const DWORD count=GetModuleFileNameW(nullptr,module.data(),
                    static_cast<DWORD>(module.size()));
                if(count==0 || count>=module.size())
                {status="CANNOT LOCATE SCANNER EXECUTABLE";return;}
                const auto directory=std::filesystem::path(
                    std::wstring(module.data(),count)).parent_path();
                const auto scanner=directory/L"sum3_scanner_ui.exe";
                if(!std::filesystem::exists(scanner))
                {status="SCANNER EXE MISSING / REBUILD PROJECT";return;}
                std::wstring command=L"\""+scanner.wstring()+L"\"";
                std::vector<wchar_t> arguments(command.begin(),command.end());
                arguments.push_back(0);
                STARTUPINFOW startup{};startup.cb=sizeof(startup);
                PROCESS_INFORMATION process{};
                const auto dirText=directory.wstring();
                if(CreateProcessW(scanner.c_str(),arguments.data(),nullptr,nullptr,
                    FALSE,0,nullptr,dirText.c_str(),&startup,&process))
                {
                    CloseHandle(process.hThread);
                    CloseHandle(process.hProcess);
                    status="SCAN LABORATORY OPENED";
                }
                else status="COULD NOT LAUNCH SCANNER (WIN32 ERROR)";
                return;
            }
            if(id>=perfLow && id<=perfHigh)
            {
                performancePreset=int(id-perfLow);
                if(performancePreset==0)
                {
                    showGlow=false;
                    showFootprint=false;
                    showGrid=false;
                    gl.Disable(GL_MULTISAMPLE);
                    pointSize=std::min(pointSize,2.0f);
                    status="ECONOMY / GLOW + GRID + FLOOR OFF / 30 FPS";
                }
                else if(performancePreset==1)
                {
                    showGlow=false;
                    showGrid=true;
                    gl.Enable(GL_MULTISAMPLE);
                    status="BALANCED / GLOW OFF / GRID ON / 60 FPS";
                }
                else
                {
                    showGrid=true;
                    gl.Enable(GL_MULTISAMPLE);
                    if(!footprintReady)
                    {
                        footprint.upload(gl,makeOccupancyFootprint(dataset));
                        footprintReady=true;
                    }
                    showFootprint=true;
                    if(globalCoordinates && !globalFootprintReady)
                    {
                        globalFootprint.upload(gl,makeOccupancyFootprint(dataset,&globalPositions));
                        globalFootprintReady=true;
                    }
                    status="ULTRA / GRID + FLOOR ON / GLOW OPTIONAL / 120 FPS";
                }
                return;
            }
            if(id==exportSlicesCsv)
            {
                const auto file=saveFileDialog(window.handle,
                    L"CSV files (*.csv)\0*.csv\0All files (*.*)\0*.*\0",
                    L"csv",L"sum3_slice_statistics.csv");
                if(!file.empty())
                {
                    try
                    {
                        ensureAtlas();
                        research::exportSliceSummary(dataset,atlas,file);
                        status="SLICE STATISTICS EXPORTED";
                    }
                    catch(const std::exception& error)
                    {
                        MessageBoxA(window.handle,error.what(),"CSV export failed",MB_OK|MB_ICONERROR);
                    }
                }
                return;
            }
            if(id==exportTransportsCsv)
            {
                const auto file=saveFileDialog(window.handle,
                    L"CSV files (*.csv)\0*.csv\0All files (*.*)\0*.*\0",
                    L"csv",L"sum3_delta_transports.csv");
                if(!file.empty())
                {
                    try
                    {
                        visual::TransportOptions options;
                        options.exactDelta=deltaTransportMode==2;
                        // Export a measured displayed-subset graph even if the
                        // corresponding overlay is currently switched off.
                        const auto measured=deltaTransportMode ? transportStats :
                            visual::makeDeltaTransports(dataset,options);
                        visual::exportDeltaTransportsCsv(dataset,measured,file);
                        status="DELTA TRANSPORT LINKS EXPORTED: "+
                            std::to_string(measured.matched)+" / DISPLAYED SUBSET";
                    }
                    catch(const std::exception& error)
                    {
                        MessageBoxA(window.handle,error.what(),"Transport CSV export failed",
                                    MB_OK|MB_ICONERROR);
                    }
                }
                return;
            }
            if(id==exportResearchHtml)
            {
                const auto file=saveFileDialog(window.handle,
                    L"Web report (*.html)\0*.html\0All files (*.*)\0*.*\0",
                    L"html",L"sum3_research_report.html");
                if(!file.empty())
                {
                    try
                    {
                        ensureAtlas();
                        research::exportResearchReport(dataset,atlas,file);
                        status="OFFLINE SCIENTIFIC REPORT EXPORTED / OPEN WITH BROWSER";
                    }
                    catch(const std::exception& error)
                    {
                        MessageBoxA(window.handle,error.what(),"HTML export failed",MB_OK|MB_ICONERROR);
                    }
                }
                return;
            }
            if(id==exportScreenshot)
            {
                screenshotToSave=saveFileDialog(window.handle,
                    L"Bitmap image (*.bmp)\0*.bmp\0All files (*.*)\0*.*\0",
                    L"bmp",L"sum3_viewport.bmp");
                return;
            }
            if(id>=saveCamera1 && id<=saveCamera3)
            {
                const int slot=int(id-saveCamera1);
                bookmarks[slot]=camera;bookmarkValid[slot]=true;
                status="CAMERA POSITION "+std::to_string(slot+1)+" STORED FOR SESSION";
                return;
            }
            if(id>=restoreCamera1 && id<=restoreCamera3)
            {
                const int slot=int(id-restoreCamera1);
                if(bookmarkValid[slot])
                {
                    orbiting=false;camera=bookmarks[slot];flight.resetMotion();
                    status="CAMERA POSITION "+std::to_string(slot+1)+" RESTORED";
                }
                else status="CAMERA BOOKMARK "+std::to_string(slot+1)+" EMPTY";
                return;
            }
            if(id==resetCamera){resetView();return;}
            if(id>=viewPerspective && id<=viewCorridor)
            {
                preset(int(id-viewPerspective)+1);return;
            }
            if(id==focus)
            {
                if(pointSelected())
                {
                    const auto& p=currentVertices()[selection];
                    camera.target={p.x,p.y,p.z};camera.distance=45.0f;
                    orbiting=false;flight.resetMotion();
                    status="FOCUSED SAMPLE #"+std::to_string(selection);
                }
                else resetView();
                return;
            }
            if(id==orbit)
            {
                orbiting=!orbiting;
                if(orbiting)
                {
                    camera=homeCamera;
                    if(pointSelected())
                    {
                        const auto& p=currentVertices()[selection];
                        camera.target={p.x,p.y,p.z};camera.distance=145.0f;
                    }
                    flight.resetMotion();
                }
                status=orbiting?"ORBIT ON  /  P TO STOP":"ORBIT OFF";return;
            }
            if(id==slower){flight.wheel(-2.0f);return;}
            if(id==faster){flight.wheel(2.0f);return;}
            if(id>=sensitivityLow&&id<=sensitivityHigh)
            {
                lookSensitivity=int(id-sensitivityLow);return;
            }
            if(id>=paletteOriginal && id<=paletteBranches)
            {
                palette=int(id-paletteOriginal);
                if(palette==4)ensureBranches();
                if(globalCoordinates && palette==4 && !globalBranchReady)
                {
                    auto branched=makeBranchPalette(dataset);
                    for(std::size_t i=0;i<branched.size();++i)branched[i].x=globalPositions[i].x;
                    globalBranches.upload(gl,branched);globalBranchReady=true;
                }
                return;
            }
            if(id==paletteAbsoluteK)
            {
                palette=5;
                ensureAbsolute();
                if(globalCoordinates && !globalAbsReady)
                {
                    auto absPoints=research::makeAbsoluteKPalette(dataset);
                    for(std::size_t i=0;i<absPoints.size();++i)absPoints[i].x=globalPositions[i].x;
                    globalAbsK.upload(gl,absPoints);globalAbsReady=true;
                }
                status="LOG |K| PALETTE / GOLD = SMALLER ABSOLUTE K";
                return;
            }
            if(id==coordinatesDiscovery || id==coordinatesGlobal)
            {
                globalCoordinates=id==coordinatesGlobal;
                if(globalCoordinates)
                {
                    ensureGlobal();
                    if(showFootprint && !globalFootprintReady)
                    {
                        globalFootprint.upload(gl,makeOccupancyFootprint(dataset,&globalPositions));
                        globalFootprintReady=true;
                    }
                    if(visualization<3)ensureGlobalRepresentation(visualization);
                    if(palette==4 && !globalBranchReady)
                    {
                        auto branched=makeBranchPalette(dataset);
                        for(std::size_t i=0;i<branched.size();++i)branched[i].x=globalPositions[i].x;
                        globalBranches.upload(gl,branched);globalBranchReady=true;
                    }
                    if(palette==5 && !globalAbsReady)
                    {
                        auto absPoints=research::makeAbsoluteKPalette(dataset);
                        for(std::size_t i=0;i<absPoints.size();++i)absPoints[i].x=globalPositions[i].x;
                        globalAbsK.upload(gl,absPoints);globalAbsReady=true;
                    }
                }
                // The global projection can be wider than all local slices.
                // The reference cube, grid, plane and camera must use the
                // displayed coordinate bounds, not the original point cloud.
                cube.upload(gl,makeCube(activeBounds()));
                grid.upload(gl,makeGrid(activeBounds()));
                cancellationPlane.upload(gl,makeCancellationPlane(activeBounds()));
                builtCurtainSlice=-1;
                resetView();
                refreshSelectionMarker();
                if(cancellationPercent>=0.0)refreshCancellationHighlights();
                if(showLowKBig)refreshLowK();
                if(deltaTransportMode)refreshTransports();
                status=globalCoordinates?
                    "COMPARABLE RATIO / SHARED HORIZONTAL SCALE ACROSS ALL SLICES":
                    "DISCOVERY RATIO / ORIGINAL PER-SLICE SCALING";
                return;
            }
            if(id==copyInspection) {copySelected();return;}
            if(id>=displayPoints && id<=displayDensity)
            {
                visualization=int(id-displayPoints);
                if(globalCoordinates)ensureGlobalRepresentation(visualization);
                else ensureRepresentation(visualization);
                status=visualization==0?"ORIGINAL OBSERVATIONS / CLICK TO INSPECT":
                    visualization==1?"MEDIAN K FLOW STRANDS / CONNECTED ADJACENT SLICES":
                    "DENSITY CONSTELLATIONS / AGGREGATES NOT NEW SOLUTIONS";
                return;
            }
            if(id==displaySliceAtlas || id==displayKMap || id==displayBranchCompare)
            {
                ensureAtlas();
                visualization=id==displaySliceAtlas?3:id==displayKMap?4:5;
                orbiting=false;
                flight.resetMotion();
                stopLook();
                status=visualization==3?"SLICE ATLAS / CLICK TO EXPLORE":
                    visualization==4?"K DISCOVERY / LOG MINIMUM |K| PER TILE":
                    "SIGNED BRANCH COUNTS / COMPARATIVE DISTRIBUTIONS";
                return;
            }
            if(id==toggleCancellationPlane)
            {
                showCancellationPlane=!showCancellationPlane;
                status=showCancellationPlane?"K=0 REFERENCE PLANE VISIBLE":"K=0 PLANE HIDDEN";
                return;
            }
            if(id>=highlightPlaneOff && id<=highlightPlaneCustom)
            {
                if(id==highlightPlaneCustom)
                {
                    CancellationPercentPrompt editor;
                    const auto entered=editor.show(window.handle,
                        cancellationPercent>=0.0?cancellationPercent:1.0);
                    if(!entered)return;
                    cancellationPercent=*entered;
                }
                else if(id==highlightPlaneOff)cancellationPercent=-1.0;
                else if(id==highlightPlanePointOne)cancellationPercent=0.1;
                else if(id==highlightPlanePointFive)cancellationPercent=0.5;
                else if(id==highlightPlaneOne)cancellationPercent=1.0;
                else if(id==highlightPlaneTwo)cancellationPercent=2.0;
                else if(id==highlightPlaneFive)cancellationPercent=5.0;
                refreshCancellationHighlights();
                status=cancellationStatus();
                return;
            }
            if(id==toggleLowKBig)
            {
                showLowKBig=!showLowKBig;
                refreshLowK();
                status=showLowKBig?"GOLD LARGE POINTS: " +std::to_string(lowKCount)+
                    " DISPLAYED WITH STRICT |K| < 1000 / HARDWARE CAPPED":
                    "LARGE LOW-|K| POINTS OFF";
                return;
            }
            if(id>=deltaTransportsOff && id<=deltaTransportsExact)
            {
                deltaTransportMode=int(id-deltaTransportsOff);
                refreshTransports();
                status=deltaTransportMode==0?"ADJACENT SLICE TRANSPORTS OFF":
                    "OBSERVED ADJACENT |X| LINKS: " +std::to_string(transportStats.matched)+
                    ", CROSS K=0: "+std::to_string(transportStats.changedKSign)+
                    (dataset.sampleStride>1 ? " (DISPLAY PREVIEW ONLY)" : "")+
                    (transportStats.limited ? " (EDGE LIMIT)" : "");
                return;
            }
            if(id==toggleGlow){showGlow=!showGlow;return;}
            if(id==toggleGrid){showGrid=!showGrid;return;}
            if(id==toggleCube){showCube=!showCube;return;}
            if(id==toggleFootprint)
            {
                if(!showFootprint && !footprintReady)
                {
                    footprint.upload(gl,makeOccupancyFootprint(dataset));
                    footprintReady=true;
                }
                showFootprint=!showFootprint;
                if(showFootprint && globalCoordinates && !globalFootprintReady)
                {
                    globalFootprint.upload(gl,makeOccupancyFootprint(dataset,&globalPositions));
                    globalFootprintReady=true;
                }
                return;
            }
            if(id==largerPoints){pointSize=std::min(22.0f,pointSize+0.5f);return;}
            if(id==smallerPoints){pointSize=std::max(1.0f,pointSize-0.5f);return;}
            if(id>=sliceAll&&id<=sliceIsolated)
            {
                sliceMode=int(id-sliceAll);
                if(sliceMode>0&&pointSelected())currentSlice=static_cast<int>(dataset.metadata[selection].sliceIndex);
                status=sliceMode==0?"ALL SLICES":sliceMode==1?"SLICE SPOTLIGHT":"SLICE ISOLATED";
                return;
            }
            if(id==slicePrevious||id==sliceNext)
            {
                const int jump=(GetAsyncKeyState(VK_SHIFT)&0x8000)?10:1;
                currentSlice=std::clamp(currentSlice+(id==sliceNext?jump:-jump),0,
                    static_cast<int>(dataset.sliceCount)-1);
                if(sliceMode==0)sliceMode=1;
                status="CURRENT SLICE "+std::to_string(currentSlice);return;
            }
            if(id>=thin1&&id<=thin100)
            {
                intervalPosition=int(id-thin1);
                sliceInterval=intervals[intervalPosition];
                status="SHOWING EVERY "+std::to_string(sliceInterval)+"-TH SLICE";return;
            }
            if(id==ui::clearSelection){clearSelection();return;}
            if(id==toggleInspector){showInfo=!showInfo;return;}
            if(id==toggleCompass){showCompass=!showCompass;return;}
            if(id==toggleReticle){showReticle=!showReticle;return;}
            if(id==toggleHud){showHud=!showHud;return;}
            if(id==toggleHistogram){showHistogram=!showHistogram;return;}
            if(id==showGuide)
            {
                if(visualization>=3)
                {
                    MessageBoxW(window.handle,
                        L"Click a chart cell to inspect its source observation.\n"
                        L"5: return to the 3D point cloud.\n"
                        L"8 / 9 / 0: switch analysis views.\n"
                        L"Page Up / Page Down: change Slice Atlas page.\n"
                        L"See Interface > Open user manual for the complete reference.",
                        L"Keyboard shortcuts",MB_OK|MB_ICONINFORMATION);
                }
                else {showHelp=!showHelp;showHud=true;}
                return;
            }
        };
        syncMenu();
        std::string displayedStatus;
        auto statusSince=std::chrono::steady_clock::now();
        while(running)
        {
            MSG event{};
            bool receivedMessage=false;
            while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE))
            {
                receivedMessage=true;
                if(event.message==WM_QUIT)
                {
                    running=false;
                    break;
                }
                if(event.hwnd==window.handle)
                {
                    switch(event.message)
                    {
                        case WM_RBUTTONDOWN: startLook();break;
                        case WM_RBUTTONUP:
                        case WM_CAPTURECHANGED:
                        case WM_KILLFOCUS:
                        case WM_ENTERMENULOOP: stopLook();break;
                        case WM_INPUT:
                            if(looking)
                            {
                                UINT bytes=0;
                                if(GetRawInputData(reinterpret_cast<HRAWINPUT>(event.lParam),
                                    RID_INPUT,nullptr,&bytes,sizeof(RAWINPUTHEADER))==0&&bytes)
                                {
                                    std::vector<BYTE> packet(bytes);
                                    const UINT read=GetRawInputData(
                                        reinterpret_cast<HRAWINPUT>(event.lParam),RID_INPUT,
                                        packet.data(),&bytes,sizeof(RAWINPUTHEADER));
                                    if(read!=static_cast<UINT>(-1)&&read>=sizeof(RAWINPUT))
                                    {
                                        const auto* raw=reinterpret_cast<const RAWINPUT*>(packet.data());
                                        if(raw->header.dwType==RIM_TYPEMOUSE &&
                                           !(raw->data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE))
                                        {
                                            fly::look(camera,float(raw->data.mouse.lLastX),
                                                float(raw->data.mouse.lLastY),
                                                sensitivities[lookSensitivity]);
                                        }
                                    }
                                }
                            }
                            break;
                        case WM_COMMAND:
                            if(HIWORD(event.wParam)==0)
                            {
                                action(LOWORD(event.wParam));syncMenu();
                            }
                            break;
                        case WM_LBUTTONDOWN:
                            if(!looking)
                            {
                                SetFocus(window.handle);
                                const int x=GET_X_LPARAM(event.lParam);
                                const int y=GET_Y_LPARAM(event.lParam);
                                if(!uiClick(x,y)) pick(x,y);
                                syncMenu();
                            }
                            break;
                        case WM_MOUSEWHEEL:
                            flight.wheel(float(GET_WHEEL_DELTA_WPARAM(event.wParam))/WHEEL_DELTA);
                            break;
                        case WM_KEYDOWN:
                        case WM_SYSKEYDOWN:
                        {
                            if(event.lParam&(1LL<<30))break; // no toggle-repeat
                            using namespace ui;
                            unsigned command=0;
                            switch(event.wParam)
                            {
                                case VK_ESCAPE:
                                    if(looking)stopLook();
                                    else if(showHelp)action(showGuide);
                                    else if(pointSelected())action(ui::clearSelection);
                                    else running=false;
                                    break;
                                case VK_DELETE:case VK_BACK:case 'X':command=ui::clearSelection;break;
                                case VK_F1:command=showGuide;break;
                                case VK_F2:command=dataset.viewBranch==ViewBranch::Scientific?
                                    viewerLegacyOriginal:viewerScientific;break;
                                case 'N':
                                    if(GetKeyState(VK_CONTROL)<0)command=openScanner;
                                    break;
                                case 'C':
                                    command=GetKeyState(VK_CONTROL)<0?copyInspection:
                                        toggleCancellationPlane;
                                    break;
                                case 'I':command=toggleInspector;break;
                                case 'R':command=resetCamera;break;
                                case '1':
                                    if(GetKeyState(VK_CONTROL)<0)
                                        command=(GetKeyState(VK_SHIFT)<0?saveCamera1:restoreCamera1)+(0);
                                    else command=viewPerspective;break;
                                case '2':
                                    if(GetKeyState(VK_CONTROL)<0)
                                        command=(GetKeyState(VK_SHIFT)<0?saveCamera1:restoreCamera1)+(1);
                                    else command=viewElevation;break;
                                case '3':
                                    if(GetKeyState(VK_CONTROL)<0)
                                        command=(GetKeyState(VK_SHIFT)<0?saveCamera1:restoreCamera1)+(2);
                                    else command=viewTop;break;
                                case '4':command=viewCorridor;break;
                                case 'P':command=orbit;break;
                                case 'F':command=focus;break;
                                case 'B':command=toggleCube;break;
                                case 'G':command=toggleGrid;break;
                                case 'M':command=toggleFootprint;break;
                                case 'H':command=toggleHud;break;
                                case 'L':command=toggleHistogram;break;
                                case 'O':command=toggleGlow;break;
                                case 'V':command=palette==4?paletteAbsoluteK:
                                    palette==5?paletteOriginal:
                                    paletteOriginal+unsigned(palette+1);break;
                                case 'T':command=sliceAll+unsigned((sliceMode+1)%3);break;
                                case VK_PRIOR:
                                    if(visualization==3)
                                    {atlasPage=std::min(atlasPage+1,int((atlas.slices.size()-1)/48));break;}
                                    command=sliceNext;break;
                                case VK_NEXT:
                                    if(visualization==3) {atlasPage=std::max(0,atlasPage-1);break;}
                                    command=slicePrevious;break;
                                case VK_OEM_4:command=thin1+unsigned(std::min(6,intervalPosition+1));break;
                                case VK_OEM_6:command=thin1+unsigned(std::max(0,intervalPosition-1));break;
                                case VK_OEM_PLUS:case VK_ADD:command=largerPoints;break;
                                case VK_OEM_MINUS:case VK_SUBTRACT:command=smallerPoints;break;
                                case '5':command=displayPoints;break;
                                case '6':command=displayFlows;break;
                                case '7':command=displayDensity;break;
                                case '8':command=displaySliceAtlas;break;
                                case '9':command=displayKMap;break;
                                case '0':command=displayBranchCompare;break;
                                case 'K':command=paletteAbsoluteK;break;
                                case 'J':command=globalCoordinates?coordinatesDiscovery:coordinatesGlobal;break;
                                default:break;
                            }
                            if(command)action(command);
                            syncMenu();
                            break;
                        }
                        default:break;
                    }
                }
                TranslateMessage(&event);
                DispatchMessageW(&event);
            }
            if(!running)break;
            const auto now=std::chrono::steady_clock::now();
            if(status!=displayedStatus)
            {
                displayedStatus=status;
                statusSince=now;
            }
            const float dt=std::chrono::duration<float>(now-lastFrame).count();
            lastFrame=now;
            if(dt>0.001f&&dt<0.5f)
                fps+=(1.0f/std::max(0.001f,dt)-fps)*0.07f;
            if(orbiting)
                camera.yaw+=std::clamp(dt,0.0f,0.05f)*0.18f;
            if(GetForegroundWindow()==window.handle&&GetFocus()==window.handle)
            {
                const auto pressed=[](int key){return (GetAsyncKeyState(key)&0x8000)!=0;};
                const float ahead=float(int(pressed('W')||pressed(VK_UP))-
                                        int(pressed('S')||pressed(VK_DOWN)));
                const float strafe=float(int(pressed('D')||pressed(VK_RIGHT))-
                                         int(pressed('A')||pressed(VK_LEFT)));
                const float rise=float(int(pressed('E')||pressed(VK_SPACE))-
                                       int(pressed('Q')||(pressed('C')&&!pressed(VK_CONTROL))));
                if((ahead||strafe||rise) && visualization<3)orbiting=false;
                if(!orbiting && visualization<3)
                    flight.update(camera,ahead,strafe,rise,pressed(VK_SHIFT),
                                  pressed(VK_CONTROL),dt);
            }
            else flight.resetMotion();

            if(!receivedMessage && !orbiting &&
               fly::dot(flight.velocity,flight.velocity)<0.000001f &&
               screenshotToSave.empty())
            {
                // A static research scene should consume almost no GPU time.
                // Window, input, menu and resize messages still wake rendering.
                lastFrame=std::chrono::steady_clock::now();
                Sleep(24);
                continue;
            }
            RECT rect{};
            GetClientRect(window.handle,&rect);
            const int width=rect.right-rect.left;
            const int height=rect.bottom-rect.top;
            if(width<=0||height<=0)
            {
                Sleep(20);
                continue;
            }
            if(width!=backgroundWidth||height!=backgroundHeight)
            {
                background.upload(gl,makeBackground(width,height));
                backgroundWidth=width;
                backgroundHeight=height;
            }
            if(visualization==2 && (densitySliceMode!=sliceMode ||
                                    densitySlice!=currentSlice ||
                                    densityInterval!=sliceInterval ||
                                    densityWasGlobal!=globalCoordinates))
            {
                if(globalCoordinates)
                {
                    ensureGlobal();
                    const auto filtered=visual::makeDensityStars(dataset,sliceMode,
                        currentSlice,sliceInterval,&globalPositions);
                    globalDensity.upload(gl,filtered.stars);
                    globalDensityReady=true;
                }
                else
                {
                    const auto filtered=visual::makeDensityStars(dataset,sliceMode,
                        currentSlice,sliceInterval);
                    densityCloud.upload(gl,filtered.stars);
                }
                densitySliceMode=sliceMode;
                densitySlice=currentSlice;
                densityInterval=sliceInterval;
                densityWasGlobal=globalCoordinates;
            }
            if(sliceMode && builtCurtainSlice!=currentSlice)
            {
                sliceCurtain.upload(gl,makeSliceCurtain(dataset,activeBounds(),currentSlice));
                builtCurtainSlice=currentSlice;
            }
            updateClipPlanes(camera,activeBounds());
            const Matrix world=viewProjection(camera,width,height);
            const Matrix screen=screenProjection(width,height);
            const Vec3 eye=cameraPosition(camera);
            gl.Viewport(0,0,width,height);
            gl.ClearColor(0.009f,0.017f,0.031f,1.0f);
            gl.Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            gl.UseProgram(program);
            const Bounds& renderedBounds=activeBounds();
            const double spanX=double(renderedBounds.maximum[0])-renderedBounds.minimum[0];
            const double spanY=double(renderedBounds.maximum[1])-renderedBounds.minimum[1];
            const double spanZ=double(renderedBounds.maximum[2])-renderedBounds.minimum[2];
            gl.Uniform1f(radiusUniform,float(std::max(1.0,
                std::sqrt(spanX*spanX+spanY*spanY+spanZ*spanZ))));
            gl.Uniform3f(eyeUniform,eye.x,eye.y,eye.z);
            gl.Uniform1f(paletteUniform,float(visualization==2||palette==5?-1:palette));
            gl.Uniform1f(visualizationUniform,float(visualization));
            gl.Uniform1f(opacityUniform,visualization==1?0.24f:1.0f);
            gl.Uniform1f(summaryUniform,0.0f);
            gl.Uniform1f(sliceModeUniform,float(visualization==2?0:sliceMode));
            gl.Uniform1f(sliceCenterUniform,-float(dataset.sliceSpacing)*float(currentSlice));
            gl.Uniform1f(sliceIntervalUniform,float(visualization==2?1:sliceInterval));
            gl.Uniform1f(primitiveUniform,0.0f);
            gl.Uniform1f(sizeUniform,1.0f);
            gl.UniformMatrix4fv(projectionUniform,1,GL_FALSE,screen.data());
            gl.Disable(GL_DEPTH_TEST);
            gl.DepthMask(GL_FALSE);
            background.draw(gl,GL_TRIANGLES,0,background.count);

            if(visualization<3)
            {
            gl.UniformMatrix4fv(projectionUniform,1,GL_FALSE,world.data());
            if(showFootprint)
            {
                const auto& floor=globalCoordinates?globalFootprint:footprint;
                floor.draw(gl,GL_TRIANGLES,0,floor.count);
            }
            if(showGrid)
            {
                gl.LineWidth(1.0f);
                grid.draw(gl,GL_LINES,0,grid.count);
            }
            if(showCancellationPlane)
            {
                cancellationPlane.draw(gl,GL_TRIANGLES,0,6);
                gl.LineWidth(1.1f);
                cancellationPlane.draw(gl,GL_LINES,6,cancellationPlane.count-6);
            }
            if(showCube)
                cube.draw(gl,GL_TRIANGLES,0,36);
            if(sliceMode)
            {
                sliceCurtain.draw(gl,GL_TRIANGLES,0,6);
                gl.LineWidth(1.25f);
                sliceCurtain.draw(gl,GL_LINES,6,8);
            }
            if(visualization==1)
            {
                // Median traces are display statistics, not source observations.
                gl.Enable(GL_DEPTH_TEST);
                gl.DepthMask(GL_FALSE);
                gl.LineWidth(1.8f);
                gl.Uniform1f(summaryUniform,1.0f);
                const auto& summary=globalCoordinates?
                    (sliceMode==2?globalFlowProfiles:globalFlowStrands):
                    (sliceMode==2?flowProfiles:flowStrands);
                summary.draw(gl,GL_LINES,0,summary.count);
                gl.Uniform1f(summaryUniform,0.0f);
                gl.Disable(GL_DEPTH_TEST);
            }
            if(deltaTransportMode && deltaLines.count>0)
            {
                gl.Uniform1f(summaryUniform,1.0f);
                gl.Uniform1f(paletteUniform,-1.0f);
                gl.Uniform1f(visualizationUniform,0.0f);
                gl.LineWidth(1.3f);
                deltaLines.draw(gl,GL_LINES,0,deltaLines.count);
                gl.Uniform1f(summaryUniform,0.0f);
                gl.Uniform1f(paletteUniform,float(visualization==2||palette==5?-1:palette));
                gl.Uniform1f(visualizationUniform,float(visualization));
            }
            const auto& cloud=visualization==2?
                (globalCoordinates?globalDensity:densityCloud):
                globalCoordinates ? (palette==5 ? globalAbsK :
                      palette==4 ? globalBranches : globalPoints):
                (palette==5 ? absoluteKPoints :palette==4?branchPoints:points);
            if(showGlow && visualization<3)
            {
                gl.Uniform1f(primitiveUniform,2.0f);
                gl.Uniform1f(sizeUniform,std::min(100.0f,pointSize*4.0f+8.0f));
                gl.BlendFunc(GL_SRC_ALPHA,GL_ONE);
                cloud.draw(gl,GL_POINTS,0,cloud.count);
                gl.BlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
            }
            gl.Uniform1f(primitiveUniform,1.0f);
            gl.Uniform1f(sizeUniform,visualization==2?pointSize+3.0f:pointSize+1.4f);
            gl.Enable(GL_DEPTH_TEST);
            gl.DepthMask(GL_TRUE);
            cloud.draw(gl,GL_POINTS,0,cloud.count);
            gl.Disable(GL_DEPTH_TEST);
            gl.DepthMask(GL_FALSE);
            gl.Uniform1f(primitiveUniform,0.0f);
            if(cancellationPercent>=0.0 && cancellationHighlights.count>0)
            {
                // Draw real source records again as a clear near-plane overlay.
                // Always show their selected coordinates, even in flow/density mode.
                gl.Uniform1f(paletteUniform,0.0f);
                gl.Uniform1f(visualizationUniform,0.0f);
                gl.Uniform1f(primitiveUniform,1.0f);
                gl.Uniform1f(sizeUniform,pointSize+7.0f);
                cancellationHighlights.draw(gl,GL_POINTS,0,cancellationHighlights.count);
                gl.Uniform1f(primitiveUniform,0.0f);
                gl.Uniform1f(paletteUniform,float(palette));
                gl.Uniform1f(visualizationUniform,float(visualization));
            }
            if(showLowKBig && lowKPoints.count>0)
            {
                // An opt-in 100x requested particle diameter. Desktop GL
                // implementations can impose their own maximum point size.
                gl.Uniform1f(paletteUniform,-1.0f);
                gl.Uniform1f(visualizationUniform,0.0f);
                gl.Uniform1f(primitiveUniform,1.0f);
                gl.Uniform1f(sizeUniform,100.0f*(pointSize+1.4f));
                lowKPoints.draw(gl,GL_POINTS,0,lowKPoints.count);
                gl.Uniform1f(primitiveUniform,0.0f);
                gl.Uniform1f(paletteUniform,float(visualization==2||palette==5?-1:palette));
                gl.Uniform1f(visualizationUniform,float(visualization));
            }
            if(showCube)
            {
                gl.LineWidth(1.4f);
                cube.draw(gl,GL_LINES,36,24);
            }
            if(pointSelected())
            {
                gl.Uniform1f(visualizationUniform,0.0f);
                gl.Uniform1f(primitiveUniform,3.0f);
                gl.Uniform1f(sizeUniform,30.0f);
                selectedPoint.draw(gl,GL_POINTS,0,selectedPoint.count);
                gl.Uniform1f(primitiveUniform,0.0f);
            }

            }
            if(showHud && visualization<3)
            {
                // Quiet viewport chrome: two compact controls, an optional
                // distribution chart, and an inspector only when requested.
                // Camera and scientific structure remain the visual focus.
                std::vector<PointVertex> overlay;
                std::vector<PointVertex> overlayLines;
                std::vector<LabelVertex> textGeometry;
                overlay.reserve(2600);
                textGeometry.reserve(3800);
                const float w=float(width),h=float(height);
                const auto layout=hudLayout(width,height,pointSelected()&&showInfo);
                const std::array<std::uint8_t,4> white{231,237,244,248};
                const std::array<std::uint8_t,4> secondary{158,175,194,245};
                const std::array<std::uint8_t,4> accent{97,190,207,244};
                const std::array<std::uint8_t,4> surface{13,20,32,219};
                const std::array<std::uint8_t,4> elevated{20,30,44,233};
                const auto label=[&](std::string_view value,float x,float y,
                                     float size,float maxWidth,std::array<std::uint8_t,4> color)
                {
                    if(maxWidth>0)font.text(textGeometry,value,x,y,size,maxWidth,color);
                };
                const auto line=[&](float x,float y,float xx,float yy,
                                    std::array<std::uint8_t,4> color)
                {
                    addLine(overlayLines,{x,y,0},{xx,yy,0},color);
                };
                const auto card=[&](HudRect r,std::array<std::uint8_t,4> color)
                {
                    if(r.w>0&&r.h>0)addQuad(overlay,r.x,r.y,r.x+r.w,r.y+r.h,color);
                };
                card(layout.header,surface);
                card({layout.header.x,layout.header.y,3,layout.header.h},accent);
                label("SumOf3Cubes",layout.header.x+16,layout.header.y+9,
                      26,layout.header.w-30,white);
                std::string summary=std::string(dataset.viewBranch==ViewBranch::LegacyPython ?
                    "LEGACY ORIGINAL (unverified)" : "SCIENTIFIC")+"  |  "+
                    std::string(presentation::viewName(visualization))+
                    (dataset.sampleStride>1 ? (dataset.previewLowKAnchorsAdded>0 ?
                        " (sample + low-K)" : " (sample)") : "")+
                    "  |  "+std::to_string(dataset.vertices.size())+" points"+
                    (dataset.verticalMapping == VerticalMapping::ActualK
                        ? "  |  TRUE K"
                        : dataset.verticalMapping == VerticalMapping::LegacyPythonMirroredK
                            ? "  |  PYTHON MIRRORED K (NOT TRUE K)"
                            : "  |  BRANCH sign(X)*|K| (NOT K)");
                if(cancellationPercent>=0.0)
                {
                    std::ostringstream percentText;
                    percentText<<std::setprecision(4)<<cancellationPercent;
                    summary+="  |  Near K=0: "+percentText.str()+"% ("+
                        std::to_string(cancellationCount)+")";
                }
                label(summary,layout.header.x+16,layout.header.y+42,
                      17,layout.header.w-27,secondary);

                card(layout.palette,surface);
                label("COLOUR",layout.palette.x+14,layout.palette.y+4,
                      13,layout.palette.w-24,secondary);
                label(presentation::paletteName(palette),layout.palette.x+14,
                      layout.palette.y+29,21,layout.palette.w-25,white);

                // The compass is a navigation instrument, not a crosshair.
                if(showCompass && w>=740.0f && h>=300.0f)
                {
                    const HudRect dial{20,110,218,70};
                    card(dial,surface);
                    const float azimuth=std::fmod(camera.yaw*180.0f/3.14159265359f+
                                                 360.0f,360.0f);
                    const float elevation=-camera.pitch*180.0f/3.14159265359f;
                    std::ostringstream direction;
                    direction<<std::fixed<<std::setprecision(0)<<azimuth;
                    std::ostringstream pitchText;
                    pitchText<<std::showpos<<std::fixed<<std::setprecision(0)<<elevation;
                    label("Heading  "+direction.str(),32,116,17,136,white);
                    label("Elevation  "+pitchText.str(),32,144,15,140,secondary);
                    const float cx=207,cy=146;
                    const Vec3 look=forward(camera);
                    line(cx-12,cy,cx+12,cy,{115,134,157,135});
                    line(cx,cy-12,cx,cy+12,{115,134,157,135});
                    line(cx,cy,cx+look.x*18,cy+look.z*18,accent);
                }

                if(pointSelected()&&showInfo&&layout.inspector.h>=185)
                {
                    const HudRect r=layout.inspector;
                    const auto& info=dataset.metadata[selection];
                    card(r,elevated);
                    card({r.x,r.y,3,r.h},accent);
                    label("Point "+std::to_string(selection),r.x+16,r.y+12,
                          24,r.w-78,white);
                    card(layout.close,{47,60,77,246});
                    label("X",layout.close.x+7,layout.close.y+3,21,18,white);
                    line(r.x+16,r.y+51,r.x+r.w-16,r.y+51,{80,100,125,110});
                    const std::array<std::pair<const char*,std::string>,7> fields{{
                        {"X",info.x},{"Y",info.y},{"Z",info.z},
                        {"K",info.k},{"|K|",info.absK},
                        {"XY ratio (exact)",info.xyRatioExact},
                        {"Branch",info.branch}
                    }};
                    const int rows=std::clamp(int((r.h-105.0f)/41.0f),0,7);
                    const float step=std::min(48.0f,(r.h-105.0f)/std::max(1,rows));
                    for(int i=0;i<rows;++i)
                    {
                        const float ry=r.y+60+i*step;
                        label(fields[i].first,r.x+16,ry,16,88,secondary);
                        label(fields[i].second,r.x+105,ry,19,r.w-121,white);
                    }
                    line(r.x+16,r.y+r.h-39,r.x+r.w-16,r.y+r.h-39,{80,100,125,110});
                    label("Ctrl+C  Copy full record",r.x+16,r.y+r.h-34,
                          16,r.w-32,secondary);
                }

                if(showHistogram && layout.histogram.w>=220 && !sliceCounts.empty())
                {
                    const HudRect r=layout.histogram;
                    card(r,surface);
                    label("Slice distribution",r.x+13,r.y+7,20,r.w-25,white);
                    const int bins=std::max(8,int((r.w-28)/4.0f));
                    const float baseline=r.y+r.h-32;
                    const float left=r.x+14;
                    const float maxHeight=66.0f;
                    for(int bin=0;bin<bins;++bin)
                    {
                        const std::size_t i0=std::size_t(bin)*sliceCounts.size()/bins;
                        const std::size_t i1=std::size_t(bin+1)*sliceCounts.size()/bins;
                        std::size_t count=0;
                        for(std::size_t i=i0;i<i1;++i)count+=sliceCounts[i];
                        const float occupancy=peakCount==0?0.0f:
                            std::clamp(std::log1p(float(count))/
                                std::log1p(float(peakCount)*std::max<std::size_t>(1,i1-i0)),0.0f,1.0f);
                        const float bw=(r.w-28)/bins;
                        card({left+bw*bin,baseline-occupancy*maxHeight,
                              std::max(1.0f,bw-1.0f),occupancy*maxHeight},
                            currentSlice>=int(i0)&&currentSlice<int(i1)&&sliceMode>0?
                                std::array<std::uint8_t,4>{205,168,103,228}:
                                std::array<std::uint8_t,4>{90,164,190,183});
                    }
                    label("Slice "+std::to_string(currentSlice)+" / "+
                          std::to_string(dataset.sliceCount-1),r.x+14,r.y+r.h-27,
                          16,r.w-27,secondary);
                }

                // Action feedback is ephemeral and only shown when pertinent.
                const auto age=std::chrono::duration<float>(now-statusSince).count();
                const std::string notice=presentation::notice(displayedStatus);
                if(age<3.4f && !notice.empty())
                {
                    const float available=std::max(0.0f,w-275.0f);
                    if(available>110.0f)
                    {
                        card({20,h-45,available,30},surface);
                        label(notice,30,h-41,17,available-20,white);
                    }
                }
                if(pointSelected())
                {
                    card(layout.info,surface);
                    label(showInfo?"Hide":"Inspect",layout.info.x+10,
                          layout.info.y+3,17,layout.info.w-14,secondary);
                }
                card(layout.help,surface);
                label("Help  F1",layout.help.x+8,layout.help.y+3,
                      17,layout.help.w-12,white);

                if(looking&&showReticle)
                {
                    const float mx=w/2,my=h/2;
                    line(mx-9,my,mx-4,my,accent);
                    line(mx+4,my,mx+9,my,accent);
                    line(mx,my-9,mx,my-4,accent);
                    line(mx,my+4,mx,my+9,accent);
                }
                if(showHelp)
                {
                    const float hw=std::min(730.0f,w-34.0f);
                    const float hh=std::min(540.0f,h-65.0f);
                    const float hx=(w-hw)/2,hy=(h-hh)/2;
                    card({hx,hy,hw,hh},{11,20,34,250});
                    card({hx,hy,hw,3},accent);
                    label("Keyboard shortcuts",hx+24,hy+20,28,hw-45,white);
                    label("F1 or click to close",hx+24,hy+60,16,hw-48,secondary);
                    const std::array<std::pair<const char*,const char*>,10> left{{
                        {"W A S D","Fly"},{"E / Q","Up / down"},
                        {"Right drag","Look"},{"Wheel","Flight speed"},
                        {"Shift / Ctrl","Fast / precise"},{"1 - 4","Camera views"},
                        {"P","Orbit"},{"R","Frame field"},
                        {"F","Focus selection"},{"Ctrl+1..3","Recall view"}}};
                    const std::array<std::pair<const char*,const char*>,10> right{{
                        {"Click","Select point"},{"X / Delete","Clear point"},
                        {"5 - 0","Visualization"},{"V / K","Colour"},
                        {"J","Coordinate scale"},{"C","K=0 plane"},
                        {"PgUp / PgDn","Change slice"},{"L","Slice distribution"},
                        {"H / I","Panels / inspector"},{"Ctrl+C","Copy metadata"}}};
                    const float col=(hw-48)/2.0f;
                    const float step=std::max(22.0f,std::min(38.0f,(hh-124.0f)/10.0f));
                    for(int i=0;i<10;++i)
                    {
                        const float y=hy+98+i*step;
                        label(left[i].first,hx+24,y,17,col*0.48f,white);
                        label(left[i].second,hx+24+col*0.48f,y,16,col*0.50f,secondary);
                        label(right[i].first,hx+24+col,y,17,col*0.48f,white);
                        label(right[i].second,hx+24+col+col*0.48f,y,16,col*0.50f,secondary);
                    }
                }
                const GLsizei triangleCount=static_cast<GLsizei>(overlay.size());
                overlay.insert(overlay.end(),overlayLines.begin(),overlayLines.end());
                hud.upload(gl,overlay);
                labels.upload(gl,textGeometry);
                gl.UniformMatrix4fv(projectionUniform,1,GL_FALSE,screen.data());
                gl.Uniform1f(primitiveUniform,0.0f);
                hud.draw(gl,GL_TRIANGLES,0,triangleCount);
                hud.draw(gl,GL_LINES,triangleCount,static_cast<GLsizei>(overlayLines.size()));
                gl.Uniform1f(primitiveUniform,4.0f);
                gl.ActiveTexture(GL_TEXTURE0);
                gl.BindTexture(GL_TEXTURE_2D,font.texture);
                labels.draw(gl);
            }
            // Research workstation: three flat, legible statistical views are
            // deliberately separate from the perspective point cloud. No
            // synthetic solution surfaces or misleading interpolated cubes.
            if(visualization>=3)
            {
                ensureAtlas();
                if(studyMode!=visualization || studyW!=width || studyH!=height ||
                   (visualization==3 && studyPage!=atlasPage))
                {
                    studyMode=visualization;
                    studyW=width;studyH=height;studyPage=atlasPage;
                    std::vector<PointVertex> shapes;
                    std::vector<PointVertex> lines;
                    std::vector<LabelVertex> letters;
                    const float w=float(width),h=float(height);
                    const std::array<std::uint8_t,4> panel{10,23,40,246};
                    const std::array<std::uint8_t,4> panel2{19,36,59,235};
                    const std::array<std::uint8_t,4> bright{239,246,253,255};
                    const std::array<std::uint8_t,4> muted{159,184,205,255};
                    const std::array<std::uint8_t,4> cyan{91,218,229,255};
                    const std::array<std::uint8_t,4> gold{255,207,107,255};
                    const std::array<std::uint8_t,4> coral{255,144,131,255};
                    const auto tile=[&](float x,float y,float ww,float hh,
                                        std::array<std::uint8_t,4> c)
                    {
                        if(ww>0&&hh>0)addQuad(shapes,x,y,x+ww,y+hh,c);
                    };
                    const auto line=[&](float x,float y,float xx,float yy,
                                        std::array<std::uint8_t,4> c)
                    {
                        addLine(lines,{x,y,0},{xx,yy,0},c);
                    };
                    const auto label=[&](std::string_view text,float x,float y,float size,
                                         float maxWidth,std::array<std::uint8_t,4> color)
                    {
                        font.text(letters,text,x,y,size,maxWidth,color);
                    };
                    const auto compact=[](std::size_t count)->std::string
                    {
                        if(count>=1'000'000)return std::to_string(count/1'000'000)+"M";
                        if(count>=10'000)return std::to_string(count/1'000)+"K";
                        return std::to_string(count);
                    };
                    const auto kText=[](const research::Summary& summary)->std::string
                    {
                        if(!summary.present())return "EMPTY";
                        if(summary.minimumAbsK.size()<=12)return summary.minimumAbsK;
                        return summary.minimumAbsK.substr(0,7)+"e"+
                            std::to_string(summary.minimumAbsK.size()-1);
                    };
                    tile(22,17,w-44,109,panel);
                    tile(22,17,3,109,cyan);
                    label(presentation::viewName(visualization),42,31,32,w-80,bright);
                    label(visualization==3?"Observations by |X| slice":
                          visualization==4?"Minimum observed |K| by ratio and slice":
                                           "Observed counts by sign branch",
                          44,82,20,w-92,muted);
                    if(dataset.sampleStride!=1)
                    {
                        tile(22,h-59,w-44,33,panel);
                        label("Preview: displayed density/minima are sampled; use complete census for claims",
                              41,h-54,17,w-90,gold);
                    }
                    if(visualization==3)
                    {
                        constexpr int columns=8,rows=6;
                        const float left=48,top=165;
                        const float cw=std::max(36.0f,(w-96)/columns);
                        const float ch=std::max(32.0f,(h-246)/rows);
                        const auto maxIt=std::max_element(atlas.slices.begin(),atlas.slices.end(),
                            [](const auto& a,const auto& b){return a.count<b.count;});
                        const double peak=maxIt==atlas.slices.end()?1.0:
                            double(std::max<std::size_t>(1,maxIt->count));
                        for(int row=0;row<rows;++row)
                            for(int col=0;col<columns;++col)
                            {
                                const std::size_t index=std::size_t(atlasPage)*48+
                                    std::size_t(row*columns+col);
                                const float x=left+cw*col,y=top+ch*row;
                                const float ww=std::max(4.0f,cw-7),hh=std::max(4.0f,ch-7);
                                if(index>=atlas.slices.size())continue;
                                const auto& item=atlas.slices[index];
                                const float ink=float(std::log1p(double(item.count))/std::log1p(peak));
                                tile(x,y,ww,hh,panel2);
                                tile(x,y,3,hh,item.present()?cyan:muted);
                                if(ch>73)
                                {
                                    label("SLICE " + std::to_string(index),x+10,y+6,19,ww-16,bright);
                                    label("N " + compact(item.count),x+10,y+30,17,ww-18,muted);
                                    label("MIN K " + kText(item),x+10,y+51,17,ww-18,gold);
                                }
                                else
                                {
                                    label(std::to_string(index)+" / "+compact(item.count),
                                          x+10,y+8,18,ww-18,bright);
                                }
                                tile(x+8,y+hh-10,std::max(0.0f,(ww-16)*ink),4,cyan);
                                const float fraction=item.count?
                                    float(item.branches[0])/float(item.count):0.0f;
                                tile(x+8,y+hh-4,std::max(0.0f,(ww-16)*fraction),3,coral);
                            }
                        label("PAGE " + std::to_string(atlasPage+1) + " / " +
                              std::to_string((atlas.slices.size()+47)/48) +
                              "     |     Count and branch share",
                              45,h-92,17,w-100,muted);
                    }
                    else if(visualization==4)
                    {
                        const float left=78,top=173;
                        const float mw=std::max(300.0f,w-156);
                        const float mh=std::max(230.0f,h-290);
                        tile(left-7,top-7,mw+14,mh+14,panel2);
                        for(int row=0;row<research::Atlas::rows;++row)
                            for(int col=0;col<research::Atlas::columns;++col)
                            {
                                const auto& cell=atlas.cell(col,row);
                                if(!cell.present()) continue;
                                const float t=float(std::clamp(cell.logMinK/15.0,0.0,1.0));
                                const auto byte=[](float v)->std::uint8_t
                                {return std::uint8_t(std::clamp(std::lround(v),0L,255L));};
                                const std::array<std::uint8_t,4> heat{
                                    byte(255-153*t),byte(203-155*t),byte(96+149*t),245};
                                tile(left+mw*float(col)/research::Atlas::columns,
                                     top+mh*float(row)/research::Atlas::rows,
                                     mw/research::Atlas::columns+0.3f,
                                     mh/research::Atlas::rows+0.3f,heat);
                            }
                        label("XY RATIO  " + ratioText(atlas.ratioMinimum),left,top+mh+12,
                              19,mw*0.5f,muted);
                        label("XY RATIO  " + ratioText(atlas.ratioMaximum),left+mw*0.52f,
                              top+mh+12,19,mw*0.48f,muted);
                        label("Gold: lower |K|   -   Violet: higher |K|   -   Dark: no observations",
                              left,top+mh+38,19,mw,bright);
                        label("|X| slice index",
                              left,top-37,18,mw,muted);
                    }
                    else
                    {
                        constexpr int buckets=112;
                        std::array<std::array<std::size_t,2>,buckets> counts{};
                        std::size_t peak=1;
                        for(std::size_t i=0;i<atlas.branchSlices.size();++i)
                        {
                            const std::size_t bucket=std::min<std::size_t>(buckets-1,
                                (i*buckets)/std::max<std::size_t>(1,atlas.branchSlices.size()));
                            for(int branch=0;branch<2;++branch)
                            {
                                counts[bucket][branch]+=atlas.branchSlices[i][branch].count;
                                peak=std::max(peak,counts[bucket][branch]);
                            }
                        }
                        const float left=75,chartWidth=std::max(320.0f,w-150);
                        const float plotHeight=std::max(90.0f,(h-305)*0.48f);
                        for(int branch=0;branch<2;++branch)
                        {
                            const float cy=167+branch*(plotHeight+62);
                            tile(left-9,cy-8,chartWidth+18,plotHeight+34,panel2);
                            label(branch==0?"BRANCH (+,-,-)  /  X > 0; Y < 0":
                                            "BRANCH (-,+,+)  /  X < 0; Y > 0",
                                  left+3,cy,22,chartWidth-15,branch==0?cyan:coral);
                            const float base=cy+plotHeight+11;
                            line(left,base,left+chartWidth,base,muted);
                            for(int x=0;x<buckets;++x)
                            {
                                const float bx=left+float(x)*chartWidth/buckets;
                                const float barHeight=float(counts[x][branch])/float(peak)*
                                    std::max(0.0f,plotHeight-35);
                                tile(bx,base-barHeight,chartWidth/buckets*0.87f,barHeight,
                                    branch==0?cyan:coral);
                            }
                        }
                        label("Shared count scale - increasing |X| slice index",
                              left,h-102,19,chartWidth,bright);
                        label("TOTAL +-- : "+compact(atlas.branchTotals[0].count)+
                              "     TOTAL -++ : "+compact(atlas.branchTotals[1].count)+
                              "",
                              left,h-81,17,chartWidth,muted);
                    }
                    const GLsizei triangleCount=GLsizei(shapes.size());
                    shapes.insert(shapes.end(),lines.begin(),lines.end());
                    studyShapes.upload(gl,shapes);
                    studyLabels.upload(gl,letters);
                    studyTriangles=triangleCount;
                    studyLineCount=GLsizei(lines.size());
                }
                gl.UniformMatrix4fv(projectionUniform,1,GL_FALSE,screen.data());
                gl.Uniform1f(primitiveUniform,0.0f);
                gl.Uniform1f(summaryUniform,0.0f);
                studyShapes.draw(gl,GL_TRIANGLES,0,studyTriangles);
                studyShapes.draw(gl,GL_LINES,studyTriangles,studyLineCount);
                gl.Uniform1f(primitiveUniform,4.0f);
                gl.ActiveTexture(GL_TEXTURE0);
                gl.BindTexture(GL_TEXTURE_2D,font.texture);
                studyLabels.draw(gl);
            }
            gl.BindVertexArray(0);
            gl.DepthMask(GL_TRUE);
            // glGetError can serialize the CPU and GPU. Poll only periodically
            // in production; the same error still terminates with diagnostics.
            static unsigned long long diagnosticFrame=0;
            if((++diagnosticFrame % 120)==0)
            {
                if(const GLenum error=gl.GetError();error!=GL_NO_ERROR)
                    throw std::runtime_error("OpenGL error: "+std::to_string(error));
            }
            if(!screenshotToSave.empty())
            {
                try
                {
                    saveFrameBmp(gl,screenshotToSave,width,height);
                    status="BITMAP VIEWPORT EXPORTED";
                }
                catch(const std::exception& error)
                {
                    MessageBoxA(window.handle,error.what(),"Image export failed",MB_OK|MB_ICONERROR);
                }
                screenshotToSave.clear();
            }
            SwapBuffers(window.device);
            // An uncapped redraw loop wastes power and can overwhelm iGPUs.
            // Frame pacing is measured from the start of the same render tick;
            // SwapBuffers may already have blocked for vertical sync.
            const int cap=performancePreset==0?30:performancePreset==1?60:120;
            const auto frameElapsed=std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-now).count();
            const int delay=std::max(0,1000/cap-static_cast<int>(frameElapsed));
            if(delay) Sleep(static_cast<DWORD>(delay));
        }
        stopLook();
    }
    catch(...)
    {
        if(cursorHidden)
        {
            if(GetCapture()==window.handle)ReleaseCapture();
            ShowCursor(TRUE);
        }
        font.destroy(gl);labels.destroy(gl);
        hud.destroy(gl);selectedPoint.destroy(gl);background.destroy(gl);
        sliceCurtain.destroy(gl);footprint.destroy(gl);grid.destroy(gl);
        deltaLines.destroy(gl);lowKPoints.destroy(gl);
        cancellationHighlights.destroy(gl);cancellationPlane.destroy(gl);
        cube.destroy(gl);flowProfiles.destroy(gl);flowStrands.destroy(gl);
        densityCloud.destroy(gl);
        globalFlowStrands.destroy(gl);globalFlowProfiles.destroy(gl);
        globalDensity.destroy(gl);globalFootprint.destroy(gl);
        studyLabels.destroy(gl);studyShapes.destroy(gl);
        globalAbsK.destroy(gl);globalBranches.destroy(gl);globalPoints.destroy(gl);
        absoluteKPoints.destroy(gl);
        branchPoints.destroy(gl);points.destroy(gl);
        gl.DeleteProgram(program);
        throw;
    }
    font.destroy(gl);labels.destroy(gl);
    hud.destroy(gl);selectedPoint.destroy(gl);background.destroy(gl);
    sliceCurtain.destroy(gl);footprint.destroy(gl);grid.destroy(gl);
        deltaLines.destroy(gl);lowKPoints.destroy(gl);
        cancellationHighlights.destroy(gl);cancellationPlane.destroy(gl);
    cube.destroy(gl);flowProfiles.destroy(gl);flowStrands.destroy(gl);
        densityCloud.destroy(gl);
        globalFlowStrands.destroy(gl);globalFlowProfiles.destroy(gl);
        globalDensity.destroy(gl);globalFootprint.destroy(gl);
        studyLabels.destroy(gl);studyShapes.destroy(gl);
        globalAbsK.destroy(gl);globalBranches.destroy(gl);globalPoints.destroy(gl);
        absoluteKPoints.destroy(gl);
        branchPoints.destroy(gl);points.destroy(gl);
    gl.DeleteProgram(program);
    return returnMode;
}
}
