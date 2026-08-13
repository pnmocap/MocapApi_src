#include "mcp_rigid_body.h"
#include "coordinate_system.h"
#include <unordered_map>
#include "mcp_alice_data.h"

using AliceStoreRoot = MocapApi::alice::Manager;
#define ParasiticRigidbodyCall(ret, fn, ...) if (ret == Error_InvalidHandle || ret == Error_NotSupported){ \
    ret = AliceStoreRoot::get()->getRigidbodyStore()->fn(__VA_ARGS__);\
}

namespace MocapApi {

    namespace {
        enum EAxisStudioBoneID
        {
            kInvalidBone = -1,
            kHips,                   //0
            kRightUpLeg,             //1
            kRightLeg,               //2
            kRightFoot,              //3
            kLeftUpLeg,              //4
            kLeftLeg,                //5
            kLeftFoot,               //6
            kRightShoulder,          //7
            kRightArm,               //8
            kRightForeArm,           //9
            kRightHand,              //10
            kLeftShoulder,           //11
            kLeftArm,                //12
            kLeftForeArm,            //13
            kLeftHand,               //14
            kHead,                   //15
            kNeck,                   //16
            kSpine3,                 //17
            kSpine2,                 //18
            kSpine1,                 //19
            kSpine,                  //20
            kRightToeBase,           //21
            kLeftToeBase,            //22
            kRightFingerBase,        //23
            kRightInHandThumb,       //24
            kRightHandThumb1,        //25
            kRightHandThumb2,        //26
            kRightHandThumb3,        //27
            kRightHandThumb4,        //28
            kRightInHandIndex,       //29
            kRightHandIndex1,        //30
            kRightHandIndex2,        //31
            kRightHandIndex3,        //32
            kRightHandIndex4,        //33
            kRightInHandMiddle,      //34
            kRightHandMiddle1,       //35
            kRightHandMiddle2,       //36
            kRightHandMiddle3,       //37
            kRightHandMiddle4,       //38
            kRightInHandRing,        //39
            kRightHandRing1,         //40
            kRightHandRing2,         //41
            kRightHandRing3,         //42
            kRightHandRing4,         //43
            kRightInHandPinky,       //44
            kRightHandPinky1,        //45
            kRightHandPinky2,        //46
            kRightHandPinky3,        //47
            kRightHandPinky4,        //48
            kRightInHandExtraFinger, //49
            kRightHandExtraFinger1,  //50
            kRightHandExtraFinger2,  //51
            kRightHandExtraFinger3,  //52
            kRightHandExtraFinger4,  //53
            kLeftFingerBase,         //54
            kLeftInHandThumb,        //55
            kLeftHandThumb1,         //56
            kLeftHandThumb2,         //57
            kLeftHandThumb3,         //58
            kLeftHandThumb4,         //59
            kLeftInHandIndex,        //60
            kLeftHandIndex1,         //61
            kLeftHandIndex2,         //62
            kLeftHandIndex3,         //63
            kLeftHandIndex4,         //64
            kLeftInHandMiddle,       //65
            kLeftHandMiddle1,        //66
            kLeftHandMiddle2,        //67
            kLeftHandMiddle3,        //68
            kLeftHandMiddle4,        //69
            kLeftInHandRing,         //70
            kLeftHandRing1,          //71
            kLeftHandRing2,          //72
            kLeftHandRing3,          //73
            kLeftHandRing4,          //74
            kLeftInHandPinky,        //75
            kLeftHandPinky1,         //76
            kLeftHandPinky2,         //77
            kLeftHandPinky3,         //78
            kLeftHandPinky4,         //79
            kLeftInHandExtraFinger,  //80
            kLeftHandExtraFinger1,   //81
            kLeftHandExtraFinger2,   //82
            kLeftHandExtraFinger3,   //83
            kLeftHandExtraFinger4,   //84
            kRightInFootThumb,       //85
            kRightFootThumb1,        //86
            kRightFootThumb2,        //87
            kRightFootThumb3,        //88
            kRightFootThumb4,        //89
            kRightInFootIndex,       //90
            kRightFootIndex1,        //91
            kRightFootIndex2,        //92
            kRightFootIndex3,        //93
            kRightFootIndex4,        //94
            kRightInFootMiddle,      //95
            kRightFootMiddle1,       //96
            kRightFootMiddle2,       //97
            kRightFootMiddle3,       //98
            kRightFootMiddle4,       //99
            kRightInFootRing,        //100
            kRightFootRing1,         //101
            kRightFootRing2,         //102
            kRightFootRing3,         //103
            kRightFootRing4,         //104
            kRightInFootPinky,       //105
            kRightFootPinky1,        //106
            kRightFootPinky2,        //107
            kRightFootPinky3,        //108
            kRightFootPinky4,        //109
            kRightInFootExtraFinger, //110
            kRightFootExtraFinger1,  //111
            kRightFootExtraFinger2,  //112
            kRightFootExtraFinger3,  //113
            kRightFootExtraFinger4,  //114
            kLeftInFootThumb,        //115
            kLeftFootThumb1,         //116
            kLeftFootThumb2,         //117
            kLeftFootThumb3,         //118
            kLeftFootThumb4,         //119
            kLeftInFootIndex,        //120
            kLeftFootIndex1,         //121
            kLeftFootIndex2,         //122
            kLeftFootIndex3,         //123
            kLeftFootIndex4,         //124
            kLeftInFootMiddle,       //125
            kLeftFootMiddle1,        //126
            kLeftFootMiddle2,        //127
            kLeftFootMiddle3,        //128
            kLeftFootMiddle4,        //129
            kLeftInFootRing,         //130
            kLeftFootRing1,          //131
            kLeftFootRing2,          //132
            kLeftFootRing3,          //133
            kLeftFootRing4,          //134
            kLeftInFootPinky,        //135
            kLeftFootPinky1,         //136
            kLeftFootPinky2,         //137
            kLeftFootPinky3,         //138
            kLeftFootPinky4,         //139
            kLeftInFootExtraFinger,  //140
            kLeftFootExtraFinger1,   //141
            kLeftFootExtraFinger2,   //142
            kLeftFootExtraFinger3,   //143
            kLeftFootExtraFinger4,   //144
            kNeck1,                  //145
            kNeck2,                  //146
            kNeck3,                  //147
            kNeck4,                  //148
            kNeck5,                  //149
            kNeck6,                  //150
            kNeck7,                  //151
            kNeck8,                  //152
            kNeck9,                  //153
            kSpine4,                 //154
            kSpine5,                 //155
            kSpine6,                 //156
            kSpine7,                 //157
            kSpine8,                 //158
            kSpine9,                 //159
            kProps0,                 //160
            kProps1,                 //161
            kProps2,                 //162
            kProps3,                 //163
            kProps4,                 //164
            kRightShoulderExtra,     //165
            kLeftShoulderExtra,      //166
            kBonesCount
        };
#define ITEM(tag)\
{static_cast<uint32_t>(k##tag), JointTag_##tag}

        const std::unordered_map<uint32_t, EMCPJointTag> kAxisStudioMap = {
            {static_cast<uint32_t>(kInvalidBone), JointTag_Invalid},
            ITEM(Hips),
            ITEM(RightUpLeg),
            ITEM(RightLeg),
            ITEM(RightFoot),
            ITEM(LeftUpLeg),
            ITEM(LeftLeg),
            ITEM(LeftFoot),
            ITEM(Spine),
            ITEM(Spine1),
            ITEM(Spine2),
            ITEM(Neck),
            ITEM(Neck1),
            ITEM(Head),
            ITEM(RightShoulder),
            ITEM(RightArm),
            ITEM(RightForeArm),
            ITEM(RightHand),
            ITEM(RightHandThumb1),
            ITEM(RightHandThumb2),
            ITEM(RightHandThumb3),
            ITEM(RightInHandIndex),
            ITEM(RightHandIndex1),
            ITEM(RightHandIndex2),
            ITEM(RightHandIndex3),
            ITEM(RightInHandMiddle),
            ITEM(RightHandMiddle1),
            ITEM(RightHandMiddle2),
            ITEM(RightHandMiddle3),
            ITEM(RightInHandRing),
            ITEM(RightHandRing1),
            ITEM(RightHandRing2),
            ITEM(RightHandRing3),
            ITEM(RightInHandPinky),
            ITEM(RightHandPinky1),
            ITEM(RightHandPinky2),
            ITEM(RightHandPinky3),
            ITEM(LeftShoulder),
            ITEM(LeftArm),
            ITEM(LeftForeArm),
            ITEM(LeftHand),
            ITEM(LeftHandThumb1),
            ITEM(LeftHandThumb2),
            ITEM(LeftHandThumb3),
            ITEM(LeftInHandIndex),
            ITEM(LeftHandIndex1),
            ITEM(LeftHandIndex2),
            ITEM(LeftHandIndex3),
            ITEM(LeftInHandMiddle),
            ITEM(LeftHandMiddle1),
            ITEM(LeftHandMiddle2),
            ITEM(LeftHandMiddle3),
            ITEM(LeftInHandRing),
            ITEM(LeftHandRing1),
            ITEM(LeftHandRing2),
            ITEM(LeftHandRing3),
            ITEM(LeftInHandPinky),
            ITEM(LeftHandPinky1),
            ITEM(LeftHandPinky2),
            ITEM(LeftHandPinky3),
            ITEM(Spine3),
        };

#undef ITEM
    }

    CMCPRigidBody::Manager::Manager() 
    {}

    CMCPRigidBody::Manager::~Manager() 
    {}

    CMCPRigidBody::Manager * CMCPRigidBody::Manager::get() 
    {
        static Manager sInstance;
        AliceStoreRoot::get();
        return &sInstance;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyRotation(float * x, float * y, float * z, float * w,
        MCPRigidBodyHandle_t ulRigidBodyHandle) 
    {
        auto ret = run(ulRigidBodyHandle, 
            [&](auto obj) {
            return obj->getRigidBodyRotation(x, y, z, w);
        });

        ParasiticRigidbodyCall(ret, GetRigidBodyRotation, x, y, z, w, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyPosition(float * x, float * y, float * z,
        MCPRigidBodyHandle_t ulRigidBodyHandle) 
    {
        auto ret = run(ulRigidBodyHandle, 
            [&](auto obj) {
            return obj->getRigidBodyTransformation(x, y, z);
        });

        ParasiticRigidbodyCall(ret, GetRigidBodyPosition, x, y, z, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyStatus(int * status,
        MCPRigidBodyHandle_t ulRigidBodyHandle) 
    {
        auto ret = run(ulRigidBodyHandle, 
            [&](auto obj) {
            return obj->getRigidBodieStatus(status);
        });

        ParasiticRigidbodyCall(ret, GetRigidBodyStatus, status, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyId(int * id,
        MCPRigidBodyHandle_t ulRigidBodyHandle) 
    {
        auto ret = run(ulRigidBodyHandle, 
            [&](auto obj) {
            return obj->getRigidBodyId(id);
        });

        ParasiticRigidbodyCall(ret, GetRigidBodyId, id, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyJointTag(EMCPJointTag * jointTag_,
        MCPRigidBodyHandle_t ulRigidBodyHandle) 
    {
        auto ret = run(ulRigidBodyHandle,
            [&](auto obj) {
            return obj->getRigidBodyJointTag(jointTag_);
        });

        ParasiticRigidbodyCall(ret, GetRigidBodyJointTag, jointTag_, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyAxisAngle(float* x, float* y, float* z, float* angle, MCPRigidBodyHandle_t ulRigidBodyHandle)
    {
        auto ret = EMCPError::Error_NotSupported;

        ParasiticRigidbodyCall(ret, GetRigidBodyAxisAngle, x, y, z, angle, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyType(uint32_t* type, MCPRigidBodyHandle_t ulRigidBodyHandle)
    {
        auto ret = run(ulRigidBodyHandle,
            [&](auto obj) {
                return obj->getRigidBodyType(type);
            });
        ParasiticRigidbodyCall(ret, GetRigidBodyType, type, ulRigidBodyHandle);
        return ret;
    }

    EMCPError CMCPRigidBody::Manager::GetRigidBodyName(const char** name, MCPRigidBodyHandle_t ulRigidBodyHandle)
    {
        auto ret = run(ulRigidBodyHandle,
            [&](auto obj) {
                return obj->getRigidBodyName(name);
            });
        ParasiticRigidbodyCall(ret, GetRigidBodyName, name, ulRigidBodyHandle);
        return ret;
    }

    CMCPRigidBody::CMCPRigidBody(int id_)
        : _id(id_)
        , _index(-1)
        , _package()
        , _handle(0)
    {}

    CMCPRigidBody::~CMCPRigidBody() 
    {}

    void CMCPRigidBody::update(std::size_t index, std::shared_ptr<const bvh::Package_V2> package_) 
    {
        assert(package_->getRigidBodyDatas()._size > index);
        assert(package_->getRigidBodyDatas()._data[index]._id == _id);
        _index = index;
        _package = package_;
    }

    MCPRigidBodyHandle_t CMCPRigidBody::handle() 
    {
        if (_handle == 0) {
            _handle = Manager::get()->insert(weak_from_this());
        }
        return _handle;
        
    }

    EMCPError CMCPRigidBody::getRigidBodyRotation(float * x, float * y, float * z, float * w) const 
    {
        if (nullptr != _package) {
            const auto & data_ = _package->getRigidBodyDatas()._data[_index];
            float x_ = 0.0f, y_ = 0.0f, z_ = 0.0f, w_ = 0.0f;
            x_ = data_._rotation[0];
            y_ = data_._rotation[1];
            z_ = data_._rotation[2];
            w_ = data_._rotation[3];
            if ((*_coordinateSystem)(x_, y_, z_, w_)) {
                *x = x_;
                *y = y_;
                *z = z_;
                *w = w_;
                return Error_None;
            }
            else {
                return Error_NotSupported;
            }
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPRigidBody::getRigidBodyTransformation(float * x, float * y, float * z) const 
    {
        if (nullptr != _package) {
            auto & data = _package->getRigidBodyDatas()._data[_index];
            float x_ = 0.0f, y_ = 0.0f, z_ = 0.0f;
            x_ = data._position[0];
            y_ = data._position[1];
            z_ = data._position[2];
            if ((*_coordinateSystem)(x_, y_, z_)) {
                *x = x_;
                *y = y_;
                *z = z_;
                return Error_None;
            }
            else {
                return Error_NotSupported;
            }
            return Error_None;
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPRigidBody::getRigidBodieStatus(int * status) 
    {
        if (nullptr != _package) {
            auto & data = _package->getRigidBodyDatas()._data[_index];
            *status = data._status;
            return Error_None;
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPRigidBody::getRigidBodyId(int * id_) 
    {
        *id_ = _id;
        return Error_None;
    }

    EMCPError CMCPRigidBody::getRigidBodyJointTag(EMCPJointTag * jointTag_) 
    {
        if (nullptr != _package) {
            auto & data = _package->getRigidBodyDatas()._data[_index];
            auto iter = kAxisStudioMap.find(data._boneId);
            if (iter != kAxisStudioMap.end()) {
                *jointTag_ = iter->second;
                return Error_None;
            }
            else {
                return Error_NotSupported;
            }
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPRigidBody::getRigidBodyType(uint32_t* type) const
    {
        (void)type;
        return Error_NotSupported;
    }

    EMCPError CMCPRigidBody::getRigidBodyName(const char** name) const
    {
        if (name != nullptr) *name = "";
        return Error_NotSupported;
    }

}