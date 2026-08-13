#include <MocapApi.h>
#include <gtest/gtest.h>
#include <windows.h>
#include <windowsnumerics.h>
#pragma comment( lib,"winmm.lib" )
using namespace MocapApi;

EMCPError mcpError = EMCPError::Error_None;
const char* tagnames[] = { "JointTag_Hips","JointTag_RightUpLeg","JointTag_RightLeg","JointTag_RightFoot","JointTag_LeftUpLeg","JointTag_LeftLeg","JointTag_LeftFoot","JointTag_Spine","JointTag_Spine1","JointTag_Spine2","JointTag_Neck","JointTag_Neck1","JointTag_Head","JointTag_RightShoulder","JointTag_RightArm","JointTag_RightForeArm","JointTag_RightHand","JointTag_RightHandThumb1","JointTag_RightHandThumb2","JointTag_RightHandThumb3","JointTag_RightInHandIndex","JointTag_RightHandIndex1","JointTag_RightHandIndex2","JointTag_RightHandIndex3","JointTag_RightInHandMiddle","JointTag_RightHandMiddle1","JointTag_RightHandMiddle2","JointTag_RightHandMiddle3","JointTag_RightInHandRing","JointTag_RightHandRing1","JointTag_RightHandRing2","JointTag_RightHandRing3","JointTag_RightInHandPinky","JointTag_RightHandPinky1","JointTag_RightHandPinky2","JointTag_RightHandPinky3","JointTag_LeftShoulder","JointTag_LeftArm","JointTag_LeftForeArm","JointTag_LeftHand","JointTag_LeftHandThumb1","JointTag_LeftHandThumb2","JointTag_LeftHandThumb3","JointTag_LeftInHandIndex","JointTag_LeftHandIndex1","JointTag_LeftHandIndex2","JointTag_LeftHandIndex3","JointTag_LeftInHandMiddle","JointTag_LeftHandMiddle1","JointTag_LeftHandMiddle2","JointTag_LeftHandMiddle3","JointTag_LeftInHandRing","JointTag_LeftHandRing1","JointTag_LeftHandRing2","JointTag_LeftHandRing3","JointTag_LeftInHandPinky","JointTag_LeftHandPinky1","JointTag_LeftHandPinky2","JointTag_LeftHandPinky3","JointTag_Spine3","JointTag_JointsCount" };

int setMCPSettings(IMCPSettings* mcpSettings, MCPSettingsHandle_t mcpSettingsHandle) {
	if ((mcpSettings == nullptr) | (mcpSettingsHandle == 0))
		return 1;
#if 1
//	mcpError = mcpSettings->SetSettingsBvhData(BvhDataType_Binary, mcpSettingsHandle);
	mcpError = mcpSettings->SetSettingsCalcData(mcpSettingsHandle);
// 	mcpError = mcpSettings->SetSettingsBvhRotation(BvhRotation_YXZ, mcpSettingsHandle);
// 	mcpError = mcpSettings->SetSettingsBvhTransformation(BvhTransformation_Enable, mcpSettingsHandle);
#endif
	//mcpSettings->SetSettingsCalcData(mcpSettingsHandle);
	//mcpError = mcpSettings->SetSettingsUDP(8088, mcpSettingsHandle);
	//mcpError = mcpSettings->SetSettingsUDP(7004, mcpSettingsHandle);
	mcpError = mcpSettings->SetSettingsUDP(7012, mcpSettingsHandle);
	return 0;
}

TEST(MCPApplication_pre, CreateDestroy) {
  IMCPApplication* mcpApplication = nullptr;
  mcpError = MCPGetGenericInterface(MocapApi::IMCPApplication_Version, reinterpret_cast<void**>(&mcpApplication));
  EXPECT_EQ(mcpError, 0); 
  MCPApplicationHandle_t _appcliation = 0;
  mcpError = mcpApplication->CreateApplication(&_appcliation);
  EXPECT_EQ(mcpError, 0);
  Sleep(1000);
  
  IMCPSettings* mcpSettings = nullptr;
  mcpError = MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version, reinterpret_cast<void**>(&mcpSettings));
  EXPECT_EQ(mcpError, 0);
  MCPSettingsHandle_t mcpSettingsHandle = 0;
  mcpError = mcpSettings->CreateSettings(&mcpSettingsHandle);
  EXPECT_EQ(mcpError, 0);
  mcpError = mcpSettings->SetSettingsUDP(8088, mcpSettingsHandle);
  mcpError = mcpSettings->SetSettingsBvhData(MocapApi::BvhDataType_Binary, mcpSettingsHandle);
  mcpError = mcpSettings->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable, mcpSettingsHandle);
  mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_YXZ, mcpSettingsHandle);
  mcpError = mcpApplication->SetApplicationSettings(mcpSettingsHandle, _appcliation);

  mcpError = mcpApplication->OpenApplication(_appcliation);
  EXPECT_EQ(mcpError, 0);
  
  const uint32_t MaxAvatar = 8;
  MCPEvent_t pEvent[MaxAvatar];
  for (int i = 0; i < MaxAvatar; i++) {
	  pEvent[i].size = sizeof(MocapApi::MCPEvent_t);
  }
  uint32_t unEvent = 0;
  mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
  mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
  mcpError = mcpApplication->CloseApplication(0);
  EXPECT_EQ(mcpError, 4);
  mcpError = mcpApplication->CloseApplication(_appcliation);
  EXPECT_EQ(mcpError, 0);
  mcpError = mcpApplication->DestroyApplication(0);
  EXPECT_EQ(mcpError, 4);
  mcpError = mcpApplication->DestroyApplication(_appcliation);
  EXPECT_EQ(mcpError, 0);
  
}

TEST(MCPSetting_pre, CreateDestroy) {
	MocapApi::IMCPSettings* mcpSettings = nullptr;
	mcpError = MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version, reinterpret_cast<void**>(&mcpSettings));
	EXPECT_EQ(mcpError, 0);
	MocapApi::MCPSettingsHandle_t mcpSettingsHandle = 0;
	mcpError = mcpSettings->CreateSettings(&mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	IMCPApplication* mcpApplication = nullptr;
	mcpError = MCPGetGenericInterface(MocapApi::IMCPApplication_Version, reinterpret_cast<void**>(&mcpApplication));
	MCPApplicationHandle_t _appcliation = 0;
	mcpError = mcpApplication->CreateApplication(&_appcliation);
	mcpError = mcpApplication->SetApplicationSettings(mcpSettingsHandle, _appcliation);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpApplication->SetApplicationSettings(mcpSettingsHandle, 0);
	EXPECT_EQ(mcpError, 4);
	mcpError = mcpApplication->SetApplicationSettings(0, _appcliation);
	EXPECT_EQ(mcpError, 4);
	mcpError = mcpSettings->DestroySettings(0);
	EXPECT_EQ(mcpError, 4);
	mcpError = mcpSettings->DestroySettings(mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
}
/*
class testMCPSetting : public testing::Test {
public:
	~testMCPSetting() override = default;
	void SetUp() override {
		//std::cout << "settings start up" << std::endl;
		mcpSettings = nullptr;
		MocapApi::MCPGetGenericInterface(MocapApi::IMCPSettings_Version, reinterpret_cast<void**>(&mcpSettings));
		mcpSettingsHandle = 0;
		mcpSettings->CreateSettings(&mcpSettingsHandle);
	}
	void TearDown() override {
	}
	IMCPSettings* mcpSettings = nullptr;
	MCPSettingsHandle_t mcpSettingsHandle = 0;
};

TEST_F(testMCPSetting, setDatatype) {
	mcpError = mcpSettings->SetSettingsBvhData(MocapApi::BvhDataType_Binary, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhData(MocapApi::BvhDataType_String, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 6);
	mcpError = mcpSettings->SetSettingsBvhData(MocapApi::BvhDataType_BinaryWithOldFrameHeader, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	//for PN
	mcpError = mcpSettings->SetSettingsBvhData((EMCPBvhData)(BvhDataType_Binary | BvhDataType_Mask_LegacyHumanHierarchy), mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsCalcData(mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
}

TEST_F(testMCPSetting, setDataformat) {
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_YXZ, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_YZX, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_XYZ, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_XZY, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_ZXY, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhRotation(MocapApi::BvhRotation_ZYX, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Disable, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
}

TEST_F(testMCPSetting, setbvhTrans) {
	mcpError = mcpSettings->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Enable, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsBvhTransformation(MocapApi::BvhTransformation_Disable, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
}

TEST_F(testMCPSetting, setProtocal) {
	mcpError = mcpSettings->SetSettingsUDP(8086, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 0);
	mcpError = mcpSettings->SetSettingsTCP("127.0.0.1", 7003, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 7);
	mcpError = mcpSettings->SetSettingsUDP(8088, mcpSettingsHandle);
	EXPECT_EQ(mcpError, 8);
}
*/


class testEvent : public testing::Test {
public:
	~testEvent() override = default;
	void SetUp() override {
		//std::cout << "settings start up" << std::endl;
		mcpError = MCPGetGenericInterface(IMCPApplication_Version, reinterpret_cast<void**>(&mcpApplication));
		mcpError = mcpApplication->CreateApplication(&_appcliation);
		MocapApi::MCPGetGenericInterface(IMCPSettings_Version, reinterpret_cast<void**>(&mcpSettings));
		mcpSettings->CreateSettings(&mcpSettingsHandle);
		int result = setMCPSettings(mcpSettings, mcpSettingsHandle);
		EXPECT_EQ(result, 0);
		mcpError = mcpApplication->SetApplicationSettings(mcpSettingsHandle, _appcliation);
		mcpError = mcpSettings->DestroySettings(mcpSettingsHandle);
		
		mcpError = MCPGetGenericInterface(IMCPAvatar_Version, reinterpret_cast<void**>(&avatarMgr));
		for (uint32_t i = 0; i < MaxAvatar; i++) {
			pEvent[i].size = sizeof(MCPEvent_t);
		}

		IMCPRenderSettings* renderSettings = nullptr;
		mcpError = MCPGetGenericInterface(IMCPRenderSettings_Version, reinterpret_cast<void**>(&renderSettings));
		MCPRenderSettingsHandle_t unity3DRenderSettings = 0;
		renderSettings->GetPreDefRenderSettings(PreDefinedRenderSettings_Unity3D, &unity3DRenderSettings);
		mcpApplication->SetApplicationRenderSettings(unity3DRenderSettings, _appcliation);
	}
	void TearDown() override {
		mcpSettings = nullptr;
		mcpSettingsHandle = 0;
		avatar = 0;
		joint = 0;
		mcpError = mcpApplication->CloseApplication(_appcliation);
		EXPECT_EQ(mcpError, 0);
		mcpError = mcpApplication->DestroyApplication(_appcliation);
		EXPECT_EQ(mcpError, 0);
		mcpApplication = nullptr;
		_appcliation = 0;
	}
	void updateJoints(MCPJointHandle_t joint, MCPAvatarHandle_t avatar);
	IMCPApplication* mcpApplication = nullptr;
	MCPApplicationHandle_t _appcliation = 0;
	IMCPSettings* mcpSettings = nullptr;
	MCPSettingsHandle_t mcpSettingsHandle = 0;
	const uint32_t MaxAvatar = 8;
	MCPEvent_t pEvent[8] = {};
	uint32_t unEvent = 0;
	IMCPAvatar* avatarMgr = nullptr;
	MCPAvatarHandle_t avatar = 0;
	uint32_t tmpIndex = 256;
	MCPJointHandle_t joint = 0;
	MCPJointHandle_t alljoint[59] = {};
	bool hasData = false;
};

TEST_F(testEvent, getEvent) {
	std::cout <<  "***Start to listen for the PN data for 5 sec.***" <<  std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	int times = 1;
	while (isListening) {
		
		unEvent = 2;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		EXPECT_EQ(mcpError, 5);
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		EXPECT_EQ(mcpError, 0);
//		std::cout << "unEvent: " << unEvent << std::endl;
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if ((mcpError == 2)&& (unEvent != 0)){			
			std::cout << "times run: " << times << "    mcpError: " << mcpError << "    unevent: " << unEvent << std::endl;			
		}
		else if (mcpError == 2){
			EXPECT_EQ(unEvent, 0);
			std::cout << "times run: " << times << "    mcpError: " << mcpError << "    unevent: " << unEvent << std::endl;
			continue;
		}
		else {
			EXPECT_EQ(mcpError, 0);
		}
		times++;
//		std::cout << "timestamp: " << pEvent->fTimestamp << std::endl;
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if ((pEvent[i].eventType == MCPEvent_AvatarUpdated)|| (pEvent[i].eventType == MCPEvent_RigidBodyUpdated)) {
					if (!hasData) {
						std::cout << "***---Data Received---***" << std::endl;
						hasData = true;
					}
					EXPECT_GT(pEvent->fTimestamp, 0);
//					std::cout << "timestamp: " << pEvent->fTimestamp << std::endl;
					EXPECT_GT(pEvent[i].eventData.motionData.avatarHandle, 0);
					EXPECT_GT(pEvent[i].fTimestamp, 0);
					if (i) {
						EXPECT_NEAR(pEvent[i].fTimestamp, pEvent[i-1].fTimestamp, 0.015f);
						if (pEvent[i].fTimestamp - pEvent[i - 1].fTimestamp > 0.015f) {
							std::cout << "i: " << i << std::endl;
						}
					}
				}
				else if (pEvent[i].eventType == MCPEvent_Error) {
					EXPECT_NE(pEvent[i].eventData.systemError.error, 0);
					std::cout << "systemk error" << pEvent[i].eventData.systemError.error << std::endl;
					if (pEvent[i].eventData.systemError.error != 0) {
						std::cout << "error: " << pEvent[i].eventData.systemError.error << "    unevent:" << unEvent << std::endl;
					}
				}
				else {
					EXPECT_EQ(pEvent[i].eventType, 0);
				}
			}
		}
		else {
			EXPECT_EQ(unEvent, 0);
		}
		t2 = timeGetTime();
		//printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		if ((t2 - t1) * 1.0 / 1000 > 5) {
			isListening = false;
		}
	}
}

TEST_F(testEvent, APPwithoutData) {
	std::cout << "***Start to listen for the PN data for 5 sec. NO DATA Test.***" << std::endl;
	DWORD t1,t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if (!unEvent) {
			if ((pEvent[0].eventType == MCPEvent_AvatarUpdated) || (pEvent[0].eventType == MCPEvent_RigidBodyUpdated)) {
				if (!hasData) {
					std::cout << "***---Data Received, please turn off data input. Stop this Test.---***" << std::endl;
					return;
				}
			}
			uint32_t punRBHandle = 0;
			mcpApplication->GetApplicationRigidBodies(nullptr, &punRBHandle, _appcliation);
			EXPECT_EQ(mcpError, 0);
			EXPECT_EQ(punRBHandle, 0);
			uint32_t punAHandle = 0;
			mcpError = mcpApplication->GetApplicationAvatars(nullptr, &punAHandle, _appcliation);
			EXPECT_EQ(mcpError, 0);
			EXPECT_EQ(punAHandle, 0);
		}
//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
		if ((t2 - t1) * 1.0 / 1000 > 5) {
			isListening = false;
		}
	}
}

TEST_F(testEvent, APPwithAvatarData_avatar) {
	std::cout << "***Start to listen for the PN data for 5 sec. With Avatar DATA Test -- one or more avatars.***" << std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if (pEvent[i].eventType == MCPEvent_AvatarUpdated) {
					if (!hasData) {
						std::cout << "***---Avatar Data Received---***" << std::endl;
						hasData = true;
					}
					avatar = pEvent[i].eventData.motionData.avatarHandle;
					const char* tmpName = nullptr;	
					mcpError = avatarMgr->GetAvatarRootJoint(&joint, 0);
					EXPECT_EQ(mcpError, 4);
					mcpError = avatarMgr->GetAvatarRootJoint(&joint, avatar);
					EXPECT_EQ(mcpError, 0);
					EXPECT_GT(joint, 0);
					mcpError = avatarMgr->GetAvatarIndex(&tmpIndex, 0);
					EXPECT_EQ(mcpError, 4);
//					mcpError = avatarMgr->GetAvatarIndex(&tmpIndex, avatar);
//					EXPECT_EQ(mcpError, 0);
//					EXPECT_GE(tmpIndex, i);
//					mcpError = avatarMgr->GetAvatarName(&tmpName, 0);
//					EXPECT_EQ(mcpError, 4);
//					mcpError = avatarMgr->GetAvatarName(&tmpName, avatar);			
//					EXPECT_EQ(mcpError, 0);
//					std::cout << "AvatarName: " << tmpName << std::endl;
//					EXPECT_GT(strlen(tmpName), 0);
//					std::cout << "pEvent index: " << i << "    Avatarindex: " << tmpIndex << "    Avatarname: " << tmpName << std::endl;
//					std::cout << "root joint: " << joint << std::endl;
					
					uint32_t tmpJointSize = 2;
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, avatar);
					EXPECT_EQ(mcpError, 5);
					tmpJointSize = 0;
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, 0);
					EXPECT_EQ(mcpError, 4);
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, avatar);
					EXPECT_EQ(mcpError, 0);
					EXPECT_EQ(tmpJointSize, 59);
					mcpError = avatarMgr->GetAvatarJoints(alljoint, &tmpJointSize, avatar);
					EXPECT_EQ(mcpError, 0);
					EXPECT_EQ(alljoint[0], joint);
					const char* Hierarchy = nullptr;
					mcpError = avatarMgr->GetAvatarJointHierarchy(&Hierarchy);
					EXPECT_EQ(mcpError, 0);
					EXPECT_EQ(strlen(Hierarchy), 7251);					
					uint32_t fIndex = 0;
					mcpError = avatarMgr->GetAvatarPostureIndex(&fIndex, 0);
					EXPECT_EQ(mcpError, 4);					
					mcpError = avatarMgr->GetAvatarPostureIndex(&fIndex, avatar);
					EXPECT_EQ(mcpError, 0);
					const char* name = nullptr;
					avatarMgr->GetAvatarName(&name, avatar);
					uint32_t index = 0;
					avatarMgr->GetAvatarIndex(& index, avatar);
					std::cout << "AvatarPostureIndex: " << fIndex << "; avatar (name : " << name << ", index : " << index << std::endl;
					uint32_t hour, minute, second, frame, rate = 0;
					mcpError = avatarMgr->GetAvatarPostureTimeCode(&hour, &minute, &second, &frame, &rate, 0);
					EXPECT_EQ(mcpError, 4);
					mcpError = avatarMgr->GetAvatarPostureTimeCode(&hour, &minute, &second, &frame, &rate, avatar);
#if 0
					EXPECT_EQ(mcpError, 12);
#endif
					if (!mcpError) {
						std::cout << "AvatarPostureTimecode: " << hour << ":" << minute << ":" << second << "    frame:" << frame << "   rate:" << rate << std::endl;
					}					
					MCPJointHandle_t tmpJoint = 0;
					mcpError = avatarMgr->GetAvatarJointByName("Hips", &tmpJoint, avatar);
					EXPECT_EQ(mcpError, 0);
					EXPECT_EQ(joint, tmpJoint);
					mcpError = avatarMgr->GetAvatarJointByName("Hips", &tmpJoint, 0);
					EXPECT_EQ(mcpError, 4);
					mcpError = avatarMgr->GetAvatarJointByName("NONE", &tmpJoint, avatar);
					EXPECT_EQ(mcpError, 10);
//					MCPRigidBodyHandle_t RBhandle[7] = {};
					uint32_t punRB = 2;
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, avatar);
					EXPECT_EQ(mcpError, 5);
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, 0);
					EXPECT_EQ(mcpError, 4);
					punRB = 0;
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, avatar);
					EXPECT_EQ(mcpError, 0);
//					EXPECT_EQ(punRB, 0);

				}
			}
		}
#if 0
		//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
		if ((t2 - t1) * 1.0 / 1000 > 5) {
//			isListening = false;
		}
#endif
	}
}

void testEvent::updateJoints(MCPJointHandle_t joint, MCPAvatarHandle_t avatar)
{
	MocapApi::IMCPJoint* jointMgr = nullptr;
	MocapApi::MCPGetGenericInterface(MocapApi::IMCPJoint_Version, reinterpret_cast<void**>(&jointMgr));

	const char* name = nullptr;
	mcpError = jointMgr->GetJointName(&name, 0);
	EXPECT_EQ(mcpError, 4);
	mcpError = jointMgr->GetJointName(&name, joint);
	EXPECT_EQ(mcpError, 0);
	MCPJointHandle_t tmpjoint = 0;
	avatarMgr->GetAvatarJointByName(name, &tmpjoint, avatar);
	EXPECT_EQ(joint, tmpjoint);
	Windows::Foundation::Numerics::float3 p;
	Windows::Foundation::Numerics::float4 r;
	MCPJointHandle_t childjoints[5];
	EMCPJointTag jointtags[5];
	uint32_t numberOfChildren = 0;
	EMCPJointTag jointT;
	if (joint) {
		mcpError = jointMgr->GetJointLocalRotation(&r.x, &r.y, &r.z, &r.w, 0);
		EXPECT_EQ(mcpError, 4);
		mcpError = jointMgr->GetJointLocalRotation(&r.x, &r.y, &r.z, &r.w, joint);
		EXPECT_EQ(mcpError, 0);
		mcpError = jointMgr->GetJointLocalPosition(&p.x, &p.y, &p.z, joint);
		EXPECT_EQ(mcpError, 0);
		mcpError = jointMgr->GetJointLocalPosition(&p.x, &p.y, &p.z, 0);
		EXPECT_EQ(mcpError, 4);
		mcpError = jointMgr->GetJointTag(&jointT, joint);
		EXPECT_EQ(mcpError, 0);
		mcpError = jointMgr->GetJointTag(&jointT, 0);
		EXPECT_EQ(mcpError, 4);
//		std::cout << "    Eular: " << p.x << "," << p.y << "," << p.z << std::endl;
		std::cout << "JointName: " << name << "   JointTag:" << jointT << tagnames[jointT] << std::endl;
		std::cout << "    pos: " << p.x << "," << p.y << "," << p.z << "   rotation:" << r.x << "," << r.y << "," << r.z << "," << r.w << std::endl;
		mcpError = jointMgr->GetJointLocalRotationByEuler(&p.x, &p.y, &p.z, joint);
		EXPECT_EQ(mcpError, 0);
		std::cout << "    Eular: " << p.x << "," << p.y << "," << p.z << std::endl;
		const char* tmpname = nullptr;
		mcpError = jointMgr->GetJointNameByTag(&tmpname, jointT);
		EXPECT_EQ(mcpError, 0);
		mcpError = jointMgr->GetJointNameByTag(&tmpname, JointTag_Invalid);
		EXPECT_EQ(mcpError, 5);
		EXPECT_STREQ(name, tmpname);
		EMCPJointTag tmpjointT;
		mcpError = jointMgr->GetJointParentJointTag(&tmpjointT, JointTag_Invalid);
		EXPECT_EQ(mcpError, 5);
		mcpError = jointMgr->GetJointParentJointTag(&tmpjointT, jointT);
		EXPECT_EQ(mcpError, 0);
		if (!strcmp(tagnames[jointT], "JointTag_Hips")) {
			EXPECT_EQ(tmpjointT, -1);
		}
		numberOfChildren = 2;
		mcpError = jointMgr->GetJointChildJointTag(nullptr, &numberOfChildren, jointT);
		EXPECT_EQ(mcpError, 5);
		numberOfChildren = 0;
		mcpError = jointMgr->GetJointChildJointTag(nullptr, &numberOfChildren, JointTag_Invalid);
		EXPECT_EQ(mcpError, 5);
		numberOfChildren = 0;
		mcpError = jointMgr->GetJointChildJointTag(nullptr, &numberOfChildren, jointT);
		EXPECT_EQ(mcpError, 0);
		if (numberOfChildren) {
			mcpError = jointMgr->GetJointChildJointTag(jointtags, &numberOfChildren, jointT);
			EXPECT_EQ(mcpError, 0);
			for (uint32_t j = 0; j < numberOfChildren; j++) {
				EXPECT_GT(jointtags[j], jointT);
			}
		}
		numberOfChildren = 1;
		mcpError = jointMgr->GetJointChild(nullptr, &numberOfChildren, joint);		
		EXPECT_EQ(mcpError, 5);
		numberOfChildren = 0;
		mcpError = jointMgr->GetJointChild(nullptr, &numberOfChildren, 0);
		EXPECT_EQ(mcpError, 4);
		numberOfChildren = 0;
		mcpError = jointMgr->GetJointChild(nullptr, &numberOfChildren, joint);
		EXPECT_EQ(mcpError, 0);
		
		if (numberOfChildren > 0) {				
			mcpError = jointMgr->GetJointChild(childjoints, &numberOfChildren, joint);
			EXPECT_EQ(mcpError, 0);
			for (uint32_t j = 0; j < numberOfChildren; j++) {
				updateJoints(childjoints[j], avatar);
			}
		}
	}
	return;
}

TEST_F(testEvent, APPwithAvatarData_joint) {
	std::cout << "***Start to listen for the PN data for 5 sec. With Avatar DATA Test -- one or more avatars.***" << std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	EXPECT_EQ(mcpError, 0);
	IMCPJoint* JointMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPJoint_Version, reinterpret_cast<void**>(&JointMgr));
	EXPECT_EQ(mcpError, 0);
	
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if (pEvent[i].eventType == MCPEvent_AvatarUpdated) {
					if (!hasData) {
						std::cout << "***---Avatar Data Received---***" << std::endl;
						hasData = true;
					}
					avatar = pEvent[i].eventData.motionData.avatarHandle;
					const char* tmpName = nullptr;
					mcpError = avatarMgr->GetAvatarRootJoint(&joint, avatar);
					mcpError = avatarMgr->GetAvatarName(&tmpName, avatar);
					std::cout << "AvatarName: " << tmpName << std::endl; 
					//					std::cout << "pEvent index: " << i << "    Avatarindex: " << tmpIndex << "    Avatarname: " << tmpName << std::endl;
					//					std::cout << "root joint: " << joint << std::endl;
					uint32_t tmpJointSize = 0;
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, avatar);
					mcpError = avatarMgr->GetAvatarJoints(alljoint, &tmpJointSize, avatar);
					MCPJointHandle_t tmpJoint = 0;
					mcpError = avatarMgr->GetAvatarJointByName("Hips", &tmpJoint, avatar);
					EXPECT_EQ(mcpError, 0);
					EXPECT_GT(tmpJoint, 0);
					updateJoints(tmpJoint, avatar);
				}
			}
		}
#if 0
		//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
		if ((t2 - t1) * 1.0 / 1000 > 10) {
			isListening = false;
		}
#endif
	}
}

//��Ҫ�м����ݣ��°�PNS�ɿ���
TEST_F(testEvent, APPwithAvatarData_sensor) {
	std::cout << "***Start to listen for the PN data for 5 sec. With Avatar Sensor Test -- one or more avatars.***" << std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	IMCPJoint* JointMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPJoint_Version, reinterpret_cast<void**>(&JointMgr));
	IMCPSensorModule* SensorMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPSensorModule_Version, reinterpret_cast<void**>(&SensorMgr));
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
//		std::cout << "unEvent1: " << unEvent << std::endl;
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
//		std::cout << "unEvent2: " << unEvent << std::endl;
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if (pEvent[i].eventType == MCPEvent_AvatarUpdated) {
					if (!hasData) {
						std::cout << "***---Avatar Data Received---***" << std::endl;
						hasData = true;
					}
					avatar = pEvent[i].eventData.motionData.avatarHandle;			
//crash					mcpError = avatarMgr->GetAvatarIndex(&tmpIndex, avatar);
//					EXPECT_EQ(mcpError, 0);
//					EXPECT_GE(tmpIndex, i);
					uint32_t fIndex = 0;
					mcpError = avatarMgr->GetAvatarPostureIndex(&fIndex, avatar);
					EXPECT_EQ(mcpError, 0);
					MCPSensorModuleHandle_t sensor = 0;
					uint32_t tmpJointSize = 0;
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, avatar);
					mcpError = avatarMgr->GetAvatarJoints(alljoint, &tmpJointSize, avatar);
					Windows::Foundation::Numerics::float3 angV, accV;
					Windows::Foundation::Numerics::float4 r;
					angV = accV = angV.zero();
					r = r.zero();
					for (uint32_t j = 0; j < tmpJointSize; j++){
						mcpError = JointMgr->GetJointSensorModule(&sensor, alljoint[j]);
						EXPECT_EQ(mcpError, 0);
						if ((!mcpError)&&(sensor)) {
							const char* tmpName = nullptr;
							mcpError = JointMgr->GetJointName(&tmpName, alljoint[j]);
							mcpError = SensorMgr->GetSensorModulePosture(&r.x, &r.y, &r.z, &r.w, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = SensorMgr->GetSensorModulePosture(&r.x, &r.y, &r.z, &r.w, sensor);
							EXPECT_EQ(mcpError, 0);
							mcpError = SensorMgr->GetSensorModuleAngularVelocity(&angV.x, &angV.y, &angV.z, sensor);
							EXPECT_EQ(mcpError, 0);
							mcpError = SensorMgr->GetSensorModuleAcceleratedVelocity(&accV.x, &accV.y, &accV.z, sensor);
							EXPECT_EQ(mcpError, 0);
							std::cout << "Avatar : " << avatar << "     JointName: " << tmpName  << std::endl;
							std::cout << "    SensorPosture: " << r.x << "," << r.y << "," << r.z << "," << r.w << "   AngV:" << angV.x << "," << angV.y << "," << angV.z <<  std::endl;
							std::cout << "    AccV: " << accV.x << "," << accV.y << "," << accV.z  << std::endl;
						}
					}
				}
			}
		}
		//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
// 		if ((t2 - t1) * 1.0 / 1000 > 5) {
// 			isListening = false;
// 		}
	}
}

//��ҪPNS�м�����
TEST_F(testEvent, APPwithAvatarData_Bodypart) {
	std::cout << "***Start to listen for the PN data for 5 sec. With Avatar BodyPart Test -- one or more avatars.***" << std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	IMCPJoint* JointMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPJoint_Version, reinterpret_cast<void**>(&JointMgr));
	IMCPBodyPart* BodypartMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPBodyPart_Version, reinterpret_cast<void**>(&BodypartMgr));
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if (pEvent[i].eventType == MCPEvent_AvatarUpdated) {
					if (!hasData) {
						std::cout << "***---Avatar Data Received---***" << std::endl;
						hasData = true;
					}
					avatar = pEvent[i].eventData.motionData.avatarHandle;
					mcpError = avatarMgr->GetAvatarIndex(&tmpIndex, avatar);
					MCPBodyPartHandle_t BPHandle = 0;
					uint32_t tmpJointSize = 0;
					mcpError = avatarMgr->GetAvatarJoints(nullptr, &tmpJointSize, avatar);
					mcpError = avatarMgr->GetAvatarJoints(alljoint, &tmpJointSize, avatar);

					{
						uint32_t hour, minute, second, millisecond;
						auto r = avatarMgr->GetAvatarPostureTime(
							&hour, &minute, &second, &millisecond, avatar);
						if ( r == Error_None ) { 
							std::cout << std::setw(2) << hour << ":" << minute <<":" << second << ":" << std::setw(3) << millisecond << std::endl;
						}
					}
					{
						uint32_t hour, minute, second, frame, rate;
						auto r = avatarMgr->GetAvatarPostureTimeCode(
							&hour, &minute, &second, &frame, &rate, avatar);
						if ( r == Error_None ) { 
							std::cout << std::setw(2) << hour << ":" << minute << ":" << second << ":" << std::setw(3) << frame << std::endl;
						}
					}
					Windows::Foundation::Numerics::float3 V, p, z;
					Windows::Foundation::Numerics::float4 r;		
					int numV = 0;
					for (uint32_t j = 0; j < tmpJointSize; j++) {
						V = p = z = V.zero();
						r = r.zero();
						mcpError = JointMgr->GetJointBodyPart(&BPHandle, alljoint[j]);
						if ((!mcpError) && (BPHandle)) {							
							const char* tmpName = nullptr;
							mcpError = JointMgr->GetJointName(&tmpName, alljoint[j]);
							mcpError = BodypartMgr->GetBodyPartPosture(&r.x, &r.y, &r.z, &r.w, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = BodypartMgr->GetBodyPartPosture(&r.x, &r.y, &r.z, &r.w, BPHandle);
							EXPECT_EQ(mcpError, 0);
							mcpError = BodypartMgr->GetJointDisplacementSpeed(&V.x, &V.y, &V.z, 0);
							EXPECT_EQ(mcpError, 4);
                            V.x = 100;
                            V.y = 100;
                            V.z = 100;
							mcpError = BodypartMgr->GetJointDisplacementSpeed(&V.x, &V.y, &V.z, BPHandle);
							EXPECT_EQ(mcpError, 0);
							if (V != z) {
								numV++;
							}
                            else {
                                std::cout << tmpName << std::endl;
                            }
							mcpError = BodypartMgr->GetJointPosition(&p.x, &p.y, &p.z, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = BodypartMgr->GetJointPosition(&p.x, &p.y, &p.z, BPHandle);
							EXPECT_EQ(mcpError, 0);
							std::cout << "Avatar : " << avatar << "     JointName: " << tmpName << std::endl;
							std::cout << "    BodyPartPosture: " << r.x << "," << r.y << "," << r.z << "," << r.w << "   Velocity:" << V.x << "," << V.y << "," << V.z << std::endl;
							std::cout << "    Position: " << p.x << "," << p.y << "," << p.z << std::endl;							
						}
						else {
							EXPECT_EQ(mcpError, 12);
						}							
					}
#if 1
//					std::cout << "Joint with V: " << numV << std::endl;
					EXPECT_EQ(numV, 21);
#endif
				}
			}
		}
		//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
#if 0
		if ((t2 - t1) * 1.0 / 1000 > 5) {
			isListening = false;
		}
#endif
	}
}

TEST_F(testEvent, APPwithAvatarData_RigidBody) {
	std::cout << "***Start to listen for the PN data for 5 sec. With Avatar DATA Test -- one or more avatars with RigidBodies.***" << std::endl;
	DWORD t1, t2;
	t1 = timeGetTime();
	mcpError = mcpApplication->OpenApplication(_appcliation);
	EXPECT_EQ(mcpError, 0);
	IMCPRigidBody* RBMgr = nullptr;
	mcpError = MCPGetGenericInterface(IMCPRigidBody_Version, reinterpret_cast<void**>(&RBMgr));
	EXPECT_EQ(mcpError, 0);
	bool isListening = true;
	while (isListening) {
		unEvent = 0;
		mcpError = mcpApplication->PollApplicationNextEvent(nullptr, &unEvent, _appcliation);
		mcpError = mcpApplication->PollApplicationNextEvent(pEvent, &unEvent, _appcliation);
		if (unEvent) {
			for (uint32_t i = 0; i < unEvent; i++) {
				if (pEvent[i].eventType == MCPEvent_RigidBodyUpdated) {
					if (!hasData) {
						std::cout << "***---only RB Data Received---***" << std::endl;
						hasData = true;
					}
					std::cout << "event type: " << pEvent[i].eventType << std::endl;
				}				
				else if (pEvent[i].eventType == MCPEvent_AvatarUpdated) {			
					if (!hasData) {
						std::cout << "***---Avatar Data Received---***" << std::endl;
						hasData = true;
					}
					avatar = pEvent[i].eventData.motionData.avatarHandle;
//					mcpError = avatarMgr->GetAvatarIndex(&tmpIndex, avatar);
					uint32_t fIndex = 0;
					mcpError = avatarMgr->GetAvatarPostureIndex(&fIndex, avatar);
					EXPECT_EQ(mcpError, 0);
					std::cout << "AvatarPostureIndex: " << fIndex << std::endl;
					MCPRigidBodyHandle_t RBhandle[7] = {};
					uint32_t punRB = 1;
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, avatar);
					EXPECT_EQ(mcpError, 5);
					punRB = 0;
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, 0);
					EXPECT_EQ(mcpError, 4);
					punRB = 0;
					mcpError = avatarMgr->GetAvatarRigidBodies(nullptr, &punRB, avatar);
					EXPECT_EQ(mcpError, 0);
					mcpError = avatarMgr->GetAvatarRigidBodies(RBhandle, &punRB, avatar);
					EXPECT_EQ(mcpError, 0);
					if (punRB) {
						
						int id, status = 0;
						Windows::Foundation::Numerics::float3 p;
						Windows::Foundation::Numerics::float4 r;
						p = p.zero();
						r = r.zero();
						for (uint32_t j = 0; j < punRB; j++) {
							mcpError = RBMgr->GetRigidBodyId(&id, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = RBMgr->GetRigidBodyId(&id, RBhandle[j]);
							EXPECT_EQ(mcpError, 0);
							EXPECT_GT(id, 0);
							mcpError = RBMgr->GetRigidBodyStatus(&status, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = RBMgr->GetRigidBodyStatus(&status, RBhandle[j]);
							EXPECT_EQ(mcpError, 0);
							EXPECT_GT(id, 0);
							mcpError = RBMgr->GetRigidBodyPosition(&p.x, &p.y, &p.z, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = RBMgr->GetRigidBodyPosition(&p.x, &p.y, &p.z, RBhandle[j]);
							EXPECT_EQ(mcpError, 0);
							mcpError = RBMgr->GetRigidBodyRotation(&r.x, &r.y, &r.z, &r.w, 0);
							EXPECT_EQ(mcpError, 4);
							mcpError = RBMgr->GetRigidBodyRotation(&r.x, &r.y, &r.z, &r.w, RBhandle[j]);
							EXPECT_EQ(mcpError, 0);
							std::cout << "Rigidbody ID: " << id << "    staus: " << status << std::endl;
							std::cout << "    pos: " << p.x << "," << p.y << "," << p.z << "   rotation:" << r.x << "," << r.y << "," << r.z << "," << r.w << std::endl;
						}
					}
				}
			}
		}
		//		printf("Use Time:%f\n", (t2 - t1) * 1.0 / 1000);
		t2 = timeGetTime();
		if ((t2 - t1) * 1.0 / 1000 > 5) {
			isListening = false;
		}
	}
}