#define _USE_MATH_DEFINES
#include <unittest/test_with_memory_check.hpp>
#include "../bvh_euler_2_quat.h"
#include "../mcp_settings.h"
#include "../mcp_render_settings.h"
#include "../mcp_settings.h"
#include "../render_system.h"
#include <iomanip>
#include <iostream>
#include <Eigen/eigen>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>

using namespace MocapApi;

struct Quat {
  float _x;
  float _y;
  float _z;
  float _w;
  Quat()
    : _x(0.0f)
    , _y(0.0f)
    , _z(0.0f)
    , _w(0.0f) { }
  Quat(const Quat & o)
    : _x(o._x)
    , _y(o._y)
    , _z(o._z)
    , _w(o._w) { }

  bool operator == (const Quat & o) const {
    Eigen::Quaternionf ql(_w, _x, _y, _z), qr(o._w, o._x, o._y, o._z);
    auto q = ql * qr.inverse();
    return std::abs(q.norm() - 1.0) < 0.0000001f;
  }
};

TEST(test, def) 
{
    CMCPSettings settings;
    settings._bvhSettings->_bvhRotation = BvhRotation_YXZ;
    CMCPRenderSettings renderSettings;

    BvhEuler2Quat bvhEuler2Quat(settings, renderSettings);

    float x = 43.102249f, y = -174.242035f, z = 176.211411f;

    Quat exp;
    bvhEuler2Quat(x, y, z, &exp._x, &exp._y, &exp._z, &exp._w);
    auto u3dRenderSettings = CMCPRenderSettings::create_unity3d_Render_Settings();
    RenderSystem u3dRenderSystem(renderSettings);
    Quat tst = exp;
    u3dRenderSystem(&tst._x, &tst._y, &tst._z, &tst._w);
    ASSERT_EQ(exp, tst);
}
class render_system 
    : public Test
{
public:
    void test_render_settings(const CMCPRenderSettings & targetRenderSettings)
    {
        CMCPSettings settings;
        settings._bvhSettings->_bvhRotation = BvhRotation_YXZ;
        CMCPRenderSettings renderSettings;

        BvhEuler2Quat bvhEuler2Quat(settings, renderSettings);

        const float x = 43.102249f, y = -174.242035f, z = 176.211411f;
        Quat exp;
        ASSERT_TRUE(bvhEuler2Quat(x, y, z, &exp._x, &exp._y, &exp._z, &exp._w));
        Quat exp_ = exp;
        RenderSystem u3dRenderSystem(targetRenderSettings);
        ASSERT_TRUE(u3dRenderSystem(&exp_._x, &exp_._y, &exp_._z, &exp_._w));

        Quat tst;
        BvhEuler2Quat targetBvhEuler2Quat(settings, targetRenderSettings);
        ASSERT_TRUE(targetBvhEuler2Quat(x, y, z, &tst._x, &tst._y, &tst._z, &tst._w));

        std::cout << std::setprecision(15) << exp._x << ", " << exp._y << "," << exp._z << "," << exp._w << std::endl;
        std::cout << std::setprecision(15) << exp_._x << ", " << exp_._y << "," << exp_._z << "," << exp_._w << std::endl;
        std::cout << std::setprecision(15) << tst._x << ", " << tst._y << "," << tst._z << "," << tst._w << std::endl;
        ASSERT_EQ(tst, exp_);
    }
};

TEST_F(render_system, u3d)
{
    auto u3dRenderSettings = CMCPRenderSettings::create_unity3d_Render_Settings();
    test_render_settings(*u3dRenderSettings);
}

TEST_F(render_system, ue4)
{
    auto ue4RenderSettings = CMCPRenderSettings::create_unreal4_Render_Settings();
    test_render_settings(*ue4RenderSettings);
}

TEST_F(render_system, blender) 
{
    auto blenderRenderSettings = CMCPRenderSettings::create_unreal4_Render_Settings();
    blenderRenderSettings->_frontVectorSign = -1;
    blenderRenderSettings->_coordSystem = CoordSystem_RightHanded;
    test_render_settings(*blenderRenderSettings);
}

struct my_timespec {
  uint32_t tv_sec;
  uint32_t tv_nsec;
};
// 将 struct timespec 转换为 uint8_t[8] 数组（大端序）
void timespec_to_bytes(struct my_timespec ts, uint8_t bytes[8]) {
  // 处理秒部分，大端序存储
  for (int i = 3; i >= 0; i--) {
    bytes[3 - i] = (ts.tv_sec >> (i * 8)) & 0xFF;
  }
  // 处理纳秒部分，大端序存储
  for (int i = 3; i >= 0; i--) {
    bytes[7 - i] = (ts.tv_nsec >> (i * 8)) & 0xFF;
  }
}

// 将 uint8_t[8] 数组转换为 struct timespec（大端序）
struct my_timespec bytes_to_timespec(uint8_t bytes[8]) {
  struct my_timespec ts;
  // 恢复秒部分
  ts.tv_sec = 0;
  for (int i = 0; i < 4; i++) {
    ts.tv_sec |= (uint64_t)bytes[i] << ((3 - i) * 8);
  }
  // 恢复纳秒部分
  ts.tv_nsec = 0;
  for (int i = 0; i < 4; i++) {
    ts.tv_nsec |= (uint32_t)bytes[i + 4] << ((3 - i) * 8);
  }
  return ts;
}

TEST(test, tst) { 
  my_timespec ts = {0x01234567, 0x89abcdef};
  uint8_t bytes[8] = {0};
  timespec_to_bytes(ts, bytes);

}