#include <MocapApi.h>
#include "unittest/test_with_memory_check.hpp"
#include "unittest/unitest_common.hpp"
using namespace MocapApi;
TEST(grounding_info, base) { 
  int count = 0;
  IMCPAvatar * avatarInter = nullptr;
  ASSERT_EQ(MCPGetGenericInterface(
      IMCPAvatar_Version, 
      reinterpret_cast<void **>(&avatarInter)),
    EMCPError::Error_None);
  ASSERT_NE(avatarInter, nullptr);
  IMCPJoint * jointInter = nullptr;
  ASSERT_EQ(MCPGetGenericInterface(
    IMCPJoint_Version,
    reinterpret_cast<void **>(&jointInter)),
    EMCPError::Error_None);
  ASSERT_NE(jointInter, nullptr);
  do {
    std::vector<MCPEvent_t> vEvents;
    pollEvents(&vEvents);
    if ( vEvents.empty() ) { 
      continue;
    }
    auto iter = std::find_if(vEvents.begin(), vEvents.end(), 
      [] (const auto & evt){ 
      return evt.eventType == MCPEvent_AvatarUpdated;
    });
    if ( iter != vEvents.end() ) { 
      ++count;
      iter->eventData.motionData.avatarHandle;
      uint32_t numberOfJoints =0;
      ASSERT_EQ(EMCPError::Error_None, avatarInter->GetAvatarJoints(
        nullptr, &numberOfJoints, iter->eventData.motionData.avatarHandle));

      uint32_t seconds, nanoseconds;
      avatarInter->GetAvatarPosturePtpTime(&seconds, &nanoseconds, iter->eventData.motionData.avatarHandle);

      std::vector<MCPJointHandle_t> joints;
      joints.resize(numberOfJoints);
      ASSERT_EQ(EMCPError::Error_None, avatarInter->GetAvatarJoints(
        joints.data(), &numberOfJoints, iter->eventData.motionData.avatarHandle));

      std::for_each(joints.begin(), joints.end(), 
        [&] (auto joint){ 
        EMCPGroundingState groundingState = GroundingState_Flying;
        if ( jointInter->GetJointGroundingState(&groundingState, joint) == Error_None ) { 
          const char * ppStr = nullptr;
          ASSERT_EQ(EMCPError::Error_None, jointInter->GetJointName(&ppStr, joint));
          std::cout << ppStr << " : ";
          if ( groundingState == GroundingState_Flying ) { 
            std::cout << "Flying" << std::endl;
          } else { 
            std::cout << "Grounding" << std::endl;
          }
        }
        uint32_t numberOfPointsBuf;
        if ( jointInter->GetJointGroundablePoints(nullptr, &numberOfPointsBuf, nullptr, joint) == Error_None ) { 
          std::vector<float> buf;
          uint32_t plowest_index = 0;
          buf.resize(numberOfPointsBuf);
          ASSERT_EQ(jointInter->GetJointGroundablePoints(buf.data(), 
            &numberOfPointsBuf, &plowest_index, joint), Error_None);
          for (int i=0; i < numberOfPointsBuf/3; ++i ){
            std::cout << "(" << buf[i * 3 + 0] << ", " << buf[i * 3 + 0] << ", " << buf[i * 3 + 0];
            if ( i == plowest_index ) { 
              std::cout << ") *" << std::endl;
            } else { 
              std::cout << ")" << std::endl;
            }
          }
        }
      });
      
      /*
      * 
        return ;
      */
    }
  } while ( count < 100);
}