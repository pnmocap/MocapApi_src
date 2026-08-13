#pragma once

#include "libdu.h"
#include "data_version"
#define CMD_PORT 9010

namespace MocapApi {

    struct TrackerData
    {
        int _id;
        float _position[3];//xyz
        float _rotation[4];//xyzw
        float _eulerAng[3];//xyz
    };

    // DataVersion : 1.0.0.0
    struct TRACKER_PIPE_DATA_FRAME
    {
        uint16_t TrackerHeaderToken1;  // Package start token: 0xAAFF
        DataVersion DataVersion;    // Version of community data format. e.g.: 1.0.0.0
        uint16_t DataCount;        // Props num
        uint32_t FrameIndex;
        uint32_t Rotation;
        double Timecode;        // SMPTE timecode
        double TimecodeSubframe; // timecode sub-frame data
        uint16_t TrackerHeaderToken2;  // Package end token: 0xBBFF
        TrackerData _data[0];
    };

    enum MessageType
    {
        MT_Unknow = 0,
        MT_ReqConfigSyn,     //请求同步指令
        MT_Config,                 //配置信息
        MT_MAX
    };
    enum MessageReceiver
    {
        MR_Unknow = 0,
        MR_Alice,
        MR_Axis,
        MR_MAX
    };



    // DataVersion : 1.0.0.0
    struct MESSAGE
    {
        uint16_t beginTag;    //0xD4DF
        uint16_t subTag;
        uint32_t bytesLength;
        uint8_t* bytes;   // 不定长
        uint16_t endTag;       //0xE4DF

        MESSAGE()
        {
            beginTag = 0xD4DF;
            subTag = 0X004A;
            endTag = 0xE4DF;
        }
    };

    struct HEARTBEAT
    {
        int port;
        int dataLength;
    };
}

namespace libdu {
    template<>
    struct is_reinterpretable_class<MocapApi::TRACKER_PIPE_DATA_FRAME>
        : public std::true_type
    {
    };

    template<>
    struct is_reinterpretable_class<MocapApi::MESSAGE>
        : public std::true_type
    {
    };
}