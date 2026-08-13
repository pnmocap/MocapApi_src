#include "MocapApi.h"
#include <gtest/gtest.h>
#include <thread>
#include <Eigen/eigen>

template<typename _Type>
_Type d2r(_Type i_) {
    return static_cast<_Type>(i_ / 180.0f * EIGEN_PI);
}

template<typename Stream>
Stream & operator<<(Stream & strm, const MocapApi::MCPEvent_t & e) 
{
    switch (e.eventType)
    {
    case MocapApi::MCPEvent_AvatarUpdated:
        strm << "MCPEvent_AvatarUpdated (" << e.eventData.motionData.avatarHandle << ") - " << e.fTimestamp << std::endl;
        break;
    case MocapApi::MCPEvent_None:
        strm << "MCPEvent_None - " << e.fTimestamp << std::endl;
        break;
    case MocapApi::MCPEvent_RigidBodyUpdated:
        strm << "MCPEvent_RigidBodyUpdated - " << e.fTimestamp << std::endl;
        break;
    case MocapApi::MCPEvent_Error:
        strm << "MCPEvent_Error - " << e.fTimestamp << std::endl;
        break;
    default:
        strm << "Unknown event (" << e.eventType << ") - " << e.fTimestamp << std::endl;
        break;
    }
    return strm;
}

TEST(Eigen, test)
{
    double v[3] = { 131.203873, -1.741737, -7.314333 };
    Eigen::Quaterniond quat0 =
        Eigen::AngleAxisd(d2r(v[0]), Eigen::Vector3d::UnitY())*
        Eigen::AngleAxisd(d2r(v[1]), Eigen::Vector3d::UnitX())*
        Eigen::AngleAxisd(d2r(v[2]), Eigen::Vector3d::UnitZ());

    Eigen::Quaterniond quat1 =
        Eigen::AngleAxisd(d2r(v[2]), Eigen::Vector3d::UnitZ())*
        Eigen::AngleAxisd(d2r(v[0]), Eigen::Vector3d::UnitX())*
        Eigen::AngleAxisd(d2r(v[1]), Eigen::Vector3d::UnitY());
    ASSERT_TRUE(true);
}

class mocap 
    : public testing::Test
{
public:

    void SetUp() override 
    {
        testing::Test::SetUp();
    }

    // Tears down the test fixture.
    void TearDown() override 
    {
        testing::Test::TearDown();
    }

    template<typename Visitor>
    void travalChildJoints(MocapApi::MCPJointHandle_t joint, 
        const Visitor & visitor) 
    {
        visitor(joint);
        uint32_t numberOfJointChildren = 0;
        mcpJoint->GetJointChild(nullptr, &numberOfJointChildren, joint);
        if (numberOfJointChildren > 0) {
            std::vector<MocapApi::MCPJointHandle_t> children;
            children.resize(numberOfJointChildren);
            mcpJoint->GetJointChild(&children[0], &numberOfJointChildren, joint);
            for (auto child_ : children) {
                travalChildJoints(child_, visitor);
            }
        }
        
    }

    MocapApi::IMCPApplication * appMgr = nullptr;
    MocapApi::IMCPSettings * settingsMgr = nullptr;
    MocapApi::IMCPAvatar * mcpAvatar = nullptr;
    MocapApi::IMCPJoint * mcpJoint = nullptr;
};

#include "E:\work\MocapApi\src\MocapApi\bvh_application.h"
#include "E:\work\MocapApi\src\MocapApi\bvh_application.cpp"

class FooBuffer 
{
public:
    FooBuffer(char * buf, std::size_t size_) 
        : _buf(buf)
        , _size(size_)
    {}

    ~FooBuffer() 
    {}

    std::size_t size() const 
    {
        return _size;
    }

    void copyTo(char * buf, std::size_t size) const 
    {
        memcpy(buf, _buf, size);
    }

private:
    char * _buf;
    std::size_t _size;
};

TEST(mocap_file, test) 
{
    FILE * pf = ::fopen("C:\\Users\\brian.wang\\Desktop\\abc.log", "rb");
    ::fseek(pf, 0, SEEK_END);
    std::string bytes(::ftell(pf), 0);
    ::fseek(pf, 0, SEEK_SET);
    ::fread(&bytes[0], 1, bytes.size(), pf);
    ::fclose(pf);

    std::list<std::shared_ptr<MocapApi::bvh::PackageBase>> packages;
    MocapApi::bvh::PackageParser packageParser([&](std::shared_ptr<MocapApi::bvh::PackageBase> package) {
        packages.push_back(package);
    });
    packageParser.parse(FooBuffer(&bytes[40], bytes.size()-40));
    std::cout << bytes.size() << ":" << packages.size() << std::endl;
    
}

void handleMotionData(const MocapApi::MCPEvent_MotionData_t & motionData_)
{
    MocapApi::IMCPAvatar * mcpAvatar = nullptr;
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPAvatar_Version,
        reinterpret_cast<void**>(&mcpAvatar)), MocapApi::Error_None);
    uint32_t index =0;
    mcpAvatar->GetAvatarPostureIndex(&index, motionData_.avatarHandle);
    std::cout << index << std::endl;
}

TEST_F(mocap, test_bvh) 
{

    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPApplication_Version,
        reinterpret_cast<void **>(&appMgr)), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version,
        reinterpret_cast<void**>(&settingsMgr)), MocapApi::Error_None);

    MocapApi::MCPSettingsHandle_t settingsHandle = 0;
    ASSERT_EQ(settingsMgr->CreateSettings(&settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsUDP(8088, settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhRotation(MocapApi::BvhRotation_YXZ,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhData(MocapApi::BvhDataType_Binary,
        settingsHandle), MocapApi::Error_None);

    MocapApi::MCPApplicationHandle_t applicationHandle = 0;
    ASSERT_EQ(appMgr->CreateApplication(&applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->SetApplicationSettings(settingsHandle, applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->DestroySettings(settingsHandle), MocapApi::Error_None);

    {
        MocapApi::IMCPRenderSettings * mcpRenderSettings = nullptr;
        ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPRenderSettings_Version,
            reinterpret_cast<void**>(&mcpRenderSettings)), MocapApi::Error_None);
        MocapApi::MCPRenderSettingsHandle_t renderSettingsHandle = 0;
#if 0
        mcpRenderSettings->GetPreDefRenderSettings(MocapApi::PreDefinedRenderSettings_Unity3D, 
            &renderSettingsHandle);
        appMgr->SetApplicationRenderSettings(renderSettingsHandle, applicationHandle);
#else
        mcpRenderSettings->CreateRenderSettings(&renderSettingsHandle);
        mcpRenderSettings->SetUpVector(MocapApi::UpVector_ZAxis, 1, renderSettingsHandle);
        mcpRenderSettings->SetFrontVector(MocapApi::FrontVector_ParityEven, 1, renderSettingsHandle);
        mcpRenderSettings->SetCoordSystem(MocapApi::CoordSystem_RightHanded, renderSettingsHandle);
        mcpRenderSettings->SetUnit(MocapApi::Unit_Centimeter, renderSettingsHandle);
        appMgr->SetApplicationRenderSettings(renderSettingsHandle, applicationHandle);
        mcpRenderSettings->DestroyRenderSettings(renderSettingsHandle);
#endif

        
    }

    ASSERT_EQ(appMgr->OpenApplication(applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPAvatar_Version,
        reinterpret_cast<void**>(&mcpAvatar)), MocapApi::Error_None);

    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPJoint_Version,
        reinterpret_cast<void**>(&mcpJoint)), MocapApi::Error_None);

    MocapApi::IMCPRigidBody * mcpRigidBody = nullptr;
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPRigidBody_Version,
        reinterpret_cast<void**>(&mcpRigidBody)), MocapApi::Error_None);


//    MocapApi::MCPEvent_t vEvents[3];
    uint32_t sizeEvent = 3;

//     vEvents[0].size = sizeof(MocapApi::MCPEvent_t);
//     vEvents[1].size = sizeof(MocapApi::MCPEvent_t);
//     vEvents[2].size = sizeof(MocapApi::MCPEvent_t);

    std::chrono::steady_clock::time_point tpstart = std::chrono::steady_clock::now();
    
    do 
    {
#if 0
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
        alloc_events:
        sizeEvent = 0;
        appMgr->PollApplicationNextEvent(nullptr, &sizeEvent, applicationHandle);
        if (sizeEvent > 0) {
            std::vector<MocapApi::MCPEvent_t> vEvents;
            vEvents.resize(sizeEvent);
            for (auto & e : vEvents)
            {
                e.size = sizeof(MocapApi::MCPEvent_t);
            }
            auto err = appMgr->PollApplicationNextEvent(&vEvents[0], &sizeEvent, applicationHandle);
            if (err == MocapApi::Error_InsufficientBuffer) {
                goto alloc_events;
            }
            vEvents.resize(sizeEvent);
            if (sizeEvent > 0) {
                std::cout << sizeEvent << std::endl;
                for (const auto & e : vEvents){
                    std::cout << e << std::endl;
                    switch (e.eventType) {
                    case MocapApi::MCPEvent_AvatarUpdated:
                        handleMotionData(e.eventData.motionData);
                        break;
                    }
                }

#if 1
                ASSERT_EQ(vEvents[0].eventType, MocapApi::MCPEvent_AvatarUpdated);
                uint32_t avatarIndevX_ = 0;
                ASSERT_EQ(mcpAvatar->GetAvatarIndex(&avatarIndevX_, vEvents[0].eventData.motionData.avatarHandle), MocapApi::Error_None);
#if 0
                uint32_t joinsNumber = 0;
                mcpAvatar->GetAvatarJoints(vEvents[0].eventData.avatarHandle, nullptr, &joinsNumber);
                std::vector<MocapApi::MCPJointHandle_t> joins;
                joins.resize(joinsNumber);
                mcpAvatar->GetAvatarJoints(vEvents[0].eventData.avatarHandle, &joins[0], &joinsNumber);
                for (auto join_ : joins) {
                    const char * name_ = nullptr;
                    mcpJoin->GetJointName(join_, &name_);
                    float vX_ = 0.0f, vY_ = 0.0f, vZ_ = 0.0f;
                    mcpJoin->GetJointLocalTransformation(join_, &vX_, &vY_, &vZ_);
                    std::cout << name_ << " : [" << vX_ << ", " << vY_ << ", " << vZ_ << "]" << std::endl;
                }
#else
                MocapApi::MCPJointHandle_t joint = 0;
                mcpAvatar->GetAvatarRootJoint(&joint,
                    vEvents[0].eventData.motionData.avatarHandle);
                travalChildJoints(joint,
                    [this](MocapApi::MCPJointHandle_t joint) {
                    const char * name_ = nullptr;
                    MocapApi::EMCPJointTag jointTag;
                    mcpJoint->GetJointTag(&jointTag, joint);
                    mcpJoint->GetJointName(&name_, joint);
                    const char * tagName = nullptr;
                    mcpJoint->GetJointNameByTag(&tagName, jointTag);
                    ASSERT_EQ(0, strcmp(tagName, name_));

                    float vX_ = 0.0f, vY_ = 0.0f, vZ_ = 0.0f;
                    mcpJoint->GetJointLocalPosition(&vX_, &vY_, &vZ_, joint);
                    float qX_ = 0.0f, qY_ = 0.0f, qZ_ = 0.0f, qW_ = 0.0f;
                    mcpJoint->GetJointLocalRotation(&qX_, &qY_, &qZ_, &qW_, joint);
                    std::cout << name_ << " : [" << vX_ << ", " << vY_ << ", " << vZ_ << "]" << std::endl;
                });
                uint32_t sizeRigidBodies = 0;
                mcpAvatar->GetAvatarRigidBodies(nullptr, &sizeRigidBodies, vEvents[0].eventData.motionData.avatarHandle);
                if (sizeRigidBodies > 0) {
                    std::vector<MocapApi::MCPRigidBodyHandle_t> vRigidBodies;
                    vRigidBodies.resize(sizeRigidBodies);
                    mcpAvatar->GetAvatarRigidBodies(&vRigidBodies[0], &sizeRigidBodies, vEvents[0].eventData.motionData.avatarHandle);

                    for (auto hRigidBodiy : vRigidBodies) {
                        int id = 0;
                        mcpRigidBody->GetRigidBodyId(&id, hRigidBodiy);
                        std::cout << id << std::endl;
                        float qX_ = 0.0f, qY_ = 0.0f, qZ_ = 0.0f, qW_ = 0.0f;
                        mcpRigidBody->GetRigidBodyRotation(&qX_, &qY_, &qZ_, &qW_, hRigidBodiy);
                        std::cout << " [" << qX_ << ", " << qY_ << ", " << qZ_ << ", " << qW_ << "]" << std::endl;
                        float vX_ = 0.0f, vY_ = 0.0f, vZ_ = 0.0f;
                        mcpRigidBody->GetRigidBodyPosition(&vX_, &vY_, &vZ_, hRigidBodiy);
                        std::cout << " [" << vX_ << ", " << vY_ << ", " << vZ_ << "]" << std::endl;
                    }


                }
#endif
#endif
            }

        }

    } while (true);//(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - tpstart).count() > 1);
    

    appMgr->CloseApplication(applicationHandle);

    appMgr->DestroyApplication(applicationHandle);
}


TEST_F(mocap, test_calc)
{

    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPApplication_Version,
        reinterpret_cast<void **>(&appMgr)), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version,
        reinterpret_cast<void**>(&settingsMgr)), MocapApi::Error_None);

    MocapApi::MCPSettingsHandle_t settingsHandle = 0;
    ASSERT_EQ(settingsMgr->CreateSettings(&settingsHandle), MocapApi::Error_None);

    ASSERT_EQ(settingsMgr->SetSettingsCalcData(settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsUDP(7010, settingsHandle), MocapApi::Error_None);
    

    MocapApi::MCPApplicationHandle_t applicationHandle = 0;
    ASSERT_EQ(appMgr->CreateApplication(&applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->SetApplicationSettings(settingsHandle, applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->DestroySettings(settingsHandle), MocapApi::Error_None);

    ASSERT_EQ(appMgr->OpenApplication(applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPAvatar_Version,
        reinterpret_cast<void**>(&mcpAvatar)), MocapApi::Error_None);

    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPJoint_Version,
        reinterpret_cast<void**>(&mcpJoint)), MocapApi::Error_None);

    MocapApi::IMCPSensorModule * mcpSensorModule = nullptr;
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSensorModule_Version,
        reinterpret_cast<void**>(&mcpSensorModule)), MocapApi::Error_None);

    MocapApi::IMCPBodyPart * mcpBodyPart = nullptr;
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPBodyPart_Version,
        reinterpret_cast<void**>(&mcpBodyPart)), MocapApi::Error_None);


    MocapApi::MCPEvent_t vEvents[3];
    uint32_t sizeEvent = 3;

    vEvents[0].size = sizeof(MocapApi::MCPEvent_t);
    vEvents[1].size = sizeof(MocapApi::MCPEvent_t);
    vEvents[2].size = sizeof(MocapApi::MCPEvent_t);

    do
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        sizeEvent = 3;
        appMgr->PollApplicationNextEvent(vEvents, &sizeEvent, applicationHandle);
        if (sizeEvent > 0) {
            ASSERT_EQ(vEvents[0].eventType, MocapApi::MCPEvent_AvatarUpdated);
//             uint32_t avatarIndevX_ = 0;
//             ASSERT_EQ(mcpAvatar->GetAvatarIndex(&avatarIndevX_, vEvents[0].eventData.avatarHandle), MocapApi::Error_None);
// #if 0
            uint32_t joinsNumber = 0;
            mcpAvatar->GetAvatarJoints(nullptr, &joinsNumber, vEvents[0].eventData.motionData.avatarHandle);
            std::vector<MocapApi::MCPJointHandle_t> joins;
            joins.resize(joinsNumber);
            mcpAvatar->GetAvatarJoints(&joins[0], &joinsNumber, vEvents[0].eventData.motionData.avatarHandle);
            for (auto join_ : joins) {
                const char * name_ = nullptr;
                mcpJoint->GetJointName(&name_, join_);
                std::cout << name_ << " ";
                MocapApi::MCPBodyPartHandle_t bodyPartHandle = 0;
                if (mcpJoint->GetJointBodyPart(&bodyPartHandle, join_) == MocapApi::Error_None) {
                    float qx, qy, qz, qw;
                    if (mcpBodyPart->GetBodyPartPosture(&qx, &qy, &qz, &qw, bodyPartHandle) == MocapApi::Error_None) {
                        std::cout << "bdq :[" << qx << ", " << qy << ", " << qz << ", " << qw << "]; ";
                    }
                    float px, py, pz;
                    if (mcpBodyPart->GetJointPosition(&px, &py, &pz, bodyPartHandle) == MocapApi::Error_None) {
                        std::cout << "bdp :[" << px << ", " << py << ", " << pz << "]; ";
                    }
                    float dsx, dsy, dsz;
                    if (mcpBodyPart->GetJointDisplacementSpeed(&dsx, &dsy, &dsz, bodyPartHandle) == MocapApi::Error_None) {
                        std::cout << "bdds :[" << dsx << ", " << dsy << ", " << dsz << "]; ";
                    }
                }

                MocapApi::MCPSensorModuleHandle_t sensorModuleHandle = 0;
                if (mcpJoint->GetJointSensorModule(&sensorModuleHandle, join_) == MocapApi::Error_None) {
                    float accVx, accVy, accVz;
                    if (mcpSensorModule->GetSensorModuleAcceleratedVelocity(&accVx, &accVy, &accVz, sensorModuleHandle) == MocapApi::Error_None) {
                        std::cout << "sm-accv :[" << accVx << ", " << accVy << ", " << accVz << "]; ";
                    }
                    float avx, avy, avz;
                    if (mcpSensorModule->GetSensorModuleAngularVelocity(&avx, &avy, &avz, sensorModuleHandle) == MocapApi::Error_None) {
                        std::cout << "sm-angv :[" << avx <<", " << avy <<", "<< avz << "]; ";
                    }
                    float qx, qy, qz, qw;
                    if (mcpSensorModule->GetSensorModulePosture(&qx, &qy, &qz, &qw, sensorModuleHandle) == MocapApi::Error_None) {
                        std::cout << "smq:[" << qx << ", " << qy << ", "<< qz <<", " << qw << "]; ";
                    }
                }
            }
// #else
//             MocapApi::MCPJointHandle_t joint = 0;
//             mcpAvatar->GetAvatarRootJoint(&joint,
//                 vEvents[0].eventData.avatarHandle);
//             travalChildJoints(joint,
//                 [this](MocapApi::MCPJointHandle_t joint) {
//                 const char * name_ = nullptr;
//                 mcpJoint->GetJointName(&name_, joint);
//                 float vX_ = 0.0f, vY_ = 0.0f, vZ_ = 0.0f;
//                 mcpJoint->GetJointLocalTransformation(&vX_, &vY_, &vZ_, joint);
//                 float qX_ = 0.0f, qY_ = 0.0f, qZ_ = 0.0f, qW_ = 0.0f;
//                 mcpJoint->GetJointLocalRotation(&qX_, &qY_, &qZ_, &qW_, joint);
//                 std::cout << name_ << " : [" << vX_ << ", " << vY_ << ", " << vZ_ << "]" << std::endl;
//             });
// 
// 
// 
// #endif
            break;
        }

    } while (true);


    appMgr->CloseApplication(applicationHandle);

    appMgr->DestroyApplication(applicationHandle);
}

TEST_F(mocap, cache) 
{
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPApplication_Version,
        reinterpret_cast<void **>(&appMgr)), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version,
        reinterpret_cast<void**>(&settingsMgr)), MocapApi::Error_None);

    MocapApi::MCPSettingsHandle_t settingsHandle = 0;
    ASSERT_EQ(settingsMgr->CreateSettings(&settingsHandle), MocapApi::Error_None);
#if 0
    ASSERT_EQ(settingsMgr->SetSettingsUDP(8088, settingsHandle), MocapApi::Error_None);
#else
    ASSERT_EQ(settingsMgr->SetSettingsTCP("127.0.0.1", 8088, settingsHandle), MocapApi::Error_None);
#endif
    ASSERT_EQ(settingsMgr->SetSettingsBvhRotation(MocapApi::BvhRotation_YXZ,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhData(MocapApi::BvhDataType_Binary,
        settingsHandle), MocapApi::Error_None);

    MocapApi::MCPApplicationHandle_t applicationHandle = 0;
    ASSERT_EQ(appMgr->CreateApplication(&applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->EnableApplicationCacheEvents(applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->SetApplicationSettings(settingsHandle, applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->DestroySettings(settingsHandle), MocapApi::Error_None);


    ASSERT_EQ(appMgr->OpenApplication(applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPAvatar_Version,
        reinterpret_cast<void**>(&mcpAvatar)), MocapApi::Error_None);

    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPJoint_Version,
        reinterpret_cast<void**>(&mcpJoint)), MocapApi::Error_None);

    MocapApi::IMCPRigidBody * mcpRigidBody = nullptr;
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPRigidBody_Version,
        reinterpret_cast<void**>(&mcpRigidBody)), MocapApi::Error_None);


    MocapApi::MCPEvent_t vEvents[3];
    uint32_t sizeEvent = 3;

    vEvents[0].size = sizeof(MocapApi::MCPEvent_t);
    vEvents[1].size = sizeof(MocapApi::MCPEvent_t);
    vEvents[2].size = sizeof(MocapApi::MCPEvent_t);

    std::chrono::steady_clock::time_point tpstart = std::chrono::steady_clock::now();

    do
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        sizeEvent = 3;
        appMgr->PollApplicationNextEvent(vEvents, &sizeEvent, applicationHandle);
        if (sizeEvent > 0) {
            for (uint32_t i=0; i < sizeEvent; ++i){
                std::cout << vEvents[i] << std::endl;
            }
            
        }

    } while (true);//(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - tpstart).count() > 1);


    appMgr->CloseApplication(applicationHandle);

    appMgr->DestroyApplication(applicationHandle);
}


TEST_F(mocap, tcp_reopen)
{
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPApplication_Version,
        reinterpret_cast<void **>(&appMgr)), MocapApi::Error_None);
    ASSERT_EQ(MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version,
        reinterpret_cast<void**>(&settingsMgr)), MocapApi::Error_None);

    MocapApi::MCPSettingsHandle_t settingsHandle = 0;
    ASSERT_EQ(settingsMgr->CreateSettings(&settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsTCP("127.0.0.1", 8088, settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhRotation(MocapApi::BvhRotation_YXZ,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable,
        settingsHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->SetSettingsBvhData(MocapApi::BvhDataType_Binary,
        settingsHandle), MocapApi::Error_None);

    MocapApi::MCPApplicationHandle_t applicationHandle = 0;
    ASSERT_EQ(appMgr->CreateApplication(&applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->EnableApplicationCacheEvents(applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(appMgr->SetApplicationSettings(settingsHandle, applicationHandle), MocapApi::Error_None);
    ASSERT_EQ(settingsMgr->DestroySettings(settingsHandle), MocapApi::Error_None);


    auto open_and_run = [=]() {
        ASSERT_EQ(appMgr->OpenApplication(applicationHandle), MocapApi::Error_None);

        MocapApi::MCPEvent_t vEvents[3];
        uint32_t sizeEvent = 3;

        vEvents[0].size = sizeof(MocapApi::MCPEvent_t);
        vEvents[1].size = sizeof(MocapApi::MCPEvent_t);
        vEvents[2].size = sizeof(MocapApi::MCPEvent_t);

        std::chrono::steady_clock::time_point tpstart = std::chrono::steady_clock::now();

        do
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            sizeEvent = 3;
            appMgr->PollApplicationNextEvent(vEvents, &sizeEvent, applicationHandle);
            if (sizeEvent > 0) {
                break;
            }

        } while (true);//(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - tpstart).count() > 1);


        appMgr->CloseApplication(applicationHandle);
    };

    open_and_run();

    open_and_run();
    

    appMgr->DestroyApplication(applicationHandle);
}