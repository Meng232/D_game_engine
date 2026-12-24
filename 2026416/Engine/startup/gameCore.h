#pragma once
#include "../gg/ggECS.h"
#include <cmath>

//using namespace std;
//using namespace gg;
//using namespace ff;
//using namespace glm;

#define WIN_INIT_HEIGHT 1080
#define WIN_INIT_WIDTH 1920

/** 0 = TwoLevel 调试自由相机（WASD）；1 = 跟随相机 */
#ifndef FF_USE_GAME_CAMERA
#define FF_USE_GAME_CAMERA 1
#endif
/** 1 = 绘制 PhysicsAabb 调试用立方体（与 FF_USE_GAME_CAMERA 无关，方便跟拍模式下也对齐包围盒） */
#ifndef FF_DEBUG_PHYSICS_AABB
#define FF_DEBUG_PHYSICS_AABB 0
#endif
/** 与 TwoLevel / GameCameraLevel 中 create 的主相机名一致 */
#ifndef FF_MAIN_VIEWPORT_CAMERA_NAME
#define FF_MAIN_VIEWPORT_CAMERA_NAME "Main"
#endif
/** 1 = 区块测试模式：只加载 TestMap 的单个区块，且不随角色位移循环接龙。 */
#ifndef FF_USE_BLOCK_TEST_MODE
#define FF_USE_BLOCK_TEST_MODE 0
#endif
/** 兼容旧宏：TestMap 选择直接跟随区块测试模式。 */
#ifndef FF_USE_TEST_MAP_LEVEL
#define FF_USE_TEST_MAP_LEVEL FF_USE_BLOCK_TEST_MODE
#endif

struct IsRenderSuccess;

#define M_PI 3.1415926
//machematic lib
namespace gm {
    using vec2 = std::array<float, 2>;
    using vec3 = std::array<float, 3>;
    using vec4 = std::array<float, 4>;
    using ivec2 = std::array<int, 2>;
    using ivec3 = std::array<int, 3>;
    using bvec2 = std::array<bool, 2>;
    using bvec3 = std::array<bool, 3>;
    using mat4 = std::array<float, 16>;

    inline vec3 subtract(const vec3& a, const vec3& b) {
        return { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
    }

    inline vec3 normalize(const vec3& v) {
        const f32 len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        if (len < 1e-6f) { // 零向量保护
            return v;
        }
        const f32 invLen = 1.0f / len;
        return { v[0] * invLen, v[1] * invLen, v[2] * invLen };
    }

    // 弧度转度数
    inline f32 radians_to_degrees(f32 rad) {
        return rad * 180.0f / static_cast<f32>(M_PI);
    }
}









