#ifndef CALC_TYPES_H
#define CALC_TYPES_H

#include <stdint.h>
#include "data_version"

namespace calc {

#pragma pack(push, 1)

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

enum Category
{
    kCategory_Unknow = 0,
    kCategory_PnsNue = 1,
    kCategory_PnlNed = 2
};

union PnsNueDataMask {
  uint32_t mask;
  struct {
    uint32_t bone_index : 1; // int32_t
    uint32_t sensor_quat : 1; // quaternionf
    uint32_t sensor_gyro : 1; // vector3f
    uint32_t sensor_acc : 1; // vector3f
    uint32_t joint_velo : 1; // vector3f
    uint32_t joint_posi : 1; // vector3f
    uint32_t bone_q : 1; // quaternionf
    uint32_t lost : 1; // int32_t
    uint32_t reserved : 24;
  };
};

union PnsNueDataMaskV2_0_1_0
{
    uint32_t mask;
    struct
    {
        uint32_t bone_index: 1; // int32_t
        uint32_t sensor_quat: 1; // quaternionf
        uint32_t sensor_gyro: 1; // vector3f
        uint32_t sensor_acc: 1; // vector3f
        uint32_t joint_velo: 1; // vector3f
        uint32_t joint_posi: 1; // vector3f
        uint32_t bone_q: 1; // quaternionf
        uint32_t lost: 1; // int32_t
        uint32_t uni_tc : 1; // uint32_t
        uint32_t sys_tc : 1; // uint32_t
        uint32_t reserved: 22;
    };
};

union PnlNedDataMask
{
    uint32_t mask;
    struct
    {
        uint32_t group: 1; // int32_t
        uint32_t sensor_id: 1; // int32_t
        uint32_t lost: 1; // int32_t
        uint32_t sensor_quat: 1; // quaternionf
        uint32_t sensor_gyro: 1; // vector3f
        uint32_t sensor_acc: 1; // vector3f
        uint32_t sensor_mag: 1; // vector3f
        uint32_t sensor_temp: 1; // float
        uint32_t reserved: 24;
    };
};

union PnlNedDataMaskV2_0_1_0 {
  uint32_t mask;
  struct {
    uint32_t group : 1; // int32_t
    uint32_t sensor_id : 1; // int32_t
    uint32_t lost : 1; // int32_t
    uint32_t sensor_quat : 1; // quaternionf
    uint32_t sensor_gyro : 1; // vector3f
    uint32_t sensor_acc : 1; // vector3f
    uint32_t sensor_mag : 1; // vector3f
    uint32_t sensor_temp : 1; // float
    uint32_t uni_tc : 1; // uint32_t
    uint32_t sys_tc : 1; // uint32_t
    uint32_t reserved : 22;
  };
};

struct FrameHeader
{
    uint16_t token1; // 0xDDFF
    DataVersion version; // 2.0.0.0
    uint32_t data_size; // data byte size, not include frame header
    uint32_t chr_index;
    uint8_t  chr_name[32];
    uint32_t frame_index;
    uint32_t category;
    uint32_t data_mask;
    uint32_t reserved;
    uint16_t token2; // 0xEEFF
};

struct FrameHeaderV2_0_0_1 {
  uint16_t token1; // 0xDDFF
  DataVersion  version; // 2.0.0.1
  uint32_t data_size; // data byte size, not include frame header
  uint32_t chr_index;
  uint8_t  chr_name[32];
  uint32_t frame_index;
  uint32_t category;
  uint32_t data_mask;
  uint32_t timecode;
  uint16_t token2; // 0xEEFF
};

struct FrameHeaderV2_0_1_0 {
  uint16_t token1; // 0xDDFF
  DataVersion  version; // 2.0.1.0
  uint32_t data_size; // data byte size, not include frame header
  uint32_t chr_index;
  uint8_t  chr_name[32];
  uint32_t frame_index;
  uint32_t category;
  uint32_t data_mask;
  uint8_t number_of_sensors;
  uint8_t size_of_block;
  uint16_t reserved;
  uint16_t token2; // 0xEEFF
};

#pragma pack(pop)
}

#endif // CALC_TYPES_H
