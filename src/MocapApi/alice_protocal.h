#pragma once
#include <stdint.h>

#pragma pack(push, 1)
namespace alice {
    enum PackageDataType
    {
        PD_DEFAULT          = 0x00,             ///< 空帧
        PD_IMU              = 0x01,             ///< imu数据
        PD_RIGID_BODY       = 0x02,             ///< 刚体数据
        PD_MARKER_BODY      = 0x04,             ///< marker数据
        PD_TRACKER_BODY     = 0x08,             ///< marker数据
    };

    enum {
        MocapBeginTag = 0xDCDF,             ///< 定界Token1
        MocapEndTag = 0xECDF,               ///< 定界Token2
        MocapSubCheckout = 0x9E9E,          ///< 布局定界校验
    };

    struct Version
    {
        uint8_t build;
        uint8_t revision;
        uint8_t minor;
        uint8_t major;
    };

    struct Vector3f
    {
        float x;
        float y;
        float z;
    };

    struct Quaternionf
    {
        float x;
        float y;
        float z;
        float w;
    };

    struct AxisAngle
    {
        float aixs[3];
        float angle;
    };

    struct ADTransHeader                                //Alice Data传输数据头
    {
        uint16_t token1 = MocapBeginTag;                //定界开始
        Version  version = { 1, 0, 0, 0 };              //版本号
        uint64_t timestamp = 0;                         //毫秒级时间戳
        uint32_t data_size = 0;                         //纯数据长度，不带帧头
        uint32_t types = PackageDataType::PD_DEFAULT;   //数据类型,允许或操作拼接，做数据过滤
        uint32_t reserved1;                             //保留1
        uint32_t reserved2;                             //保留2
        uint16_t token2 = MocapEndTag;                  //定界结束
    };

    struct ADLayoutHeader                               //Alice Data布局数据头
    {
        uint8_t type = PackageDataType::PD_DEFAULT;     //数据类型，单一类型
        Version version = { 0, 0, 0, 0 };               //子项版本号
        uint16_t check = MocapSubCheckout;              //布局校验

        uint32_t count = 0;                             //子项个数
    };

    //IMU
    struct IMUDataItem_V1
    {
        uint32_t id = 0;                                // imu id
        Vector3f rotation = { 0, 0, 0 };                // x\y\z三个轴的旋转
        Vector3f pos = { 0, 0, 0 };                     // 位置
        float quat[4] = { 1.0f, 0, 0, 0 };              // 姿态四元数:w-x-y-z
    };

    //Marker点
    struct MarkerDataItem_V1
    {
        uint32_t id = 0;                                // id
        Vector3f pos = { 0, 0, 0 };                     // 位置
    };

    //光学刚体（保留 V1 以兼容旧数据）
    struct RigidBodyDataItem_V1
    {
        uint32_t id = 0;                                // id
        Vector3f pos = { 0, 0, 0 };                     // 位置
        AxisAngle axisAngle;                            // 轴角
        float quat[4] = { 1.0f, 0, 0, 0 };              // 姿态四元数:w-x-y-z
    };

    struct RigidBodyDataItem_V2
    {
        uint32_t id = 0;                                // id
        Vector3f pos = { 0, 0, 0 };                     // 位置
        AxisAngle axisAngle;                            // 轴角
        float quat[4] = { 1.0f, 0, 0, 0 };              // 姿态四元数:w-x-y-z
        uint32_t type = 0;                              // 刚体类型
        char name[16] = { 0 };                          // 刚体名称
    };

    /// 内部用：表示该条来自 V1，无 type/name，GetRigidBodyType/GetRigidBodyName 应返回 NoneMessage
    static constexpr uint32_t RigidBodyType_FromV1 = 0xFFFFFFFF;

    //光混Tracker
    struct TrackerDataItem_V1
    {
        uint32_t id = 0;                                // id
        Vector3f pos = { 0, 0, 0 };                     // 位置
        float quat[4] = { 1.0f, 0, 0, 0 };              // 姿态四元数:w-x-y-z
    };

    struct TrackerDataItem_V2
    {
        uint32_t id = 0;                                // id
        Vector3f pos = { 0, 0, 0 };                     // 位置
        float quat[4] = { 1.0f, 0, 0, 0 };              // 姿态四元数:w-x-y-z
        int status = 0;                                 // 状态
    };


    static bool isAliceFrame(void* src) {
        return reinterpret_cast<ADTransHeader*>(src)->token1 == MocapBeginTag
            && reinterpret_cast<ADTransHeader*>(src)->token2 == MocapEndTag;
    }
}
#pragma pack(pop)