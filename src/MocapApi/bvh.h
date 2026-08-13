#pragma once

#include <array>
#include <map>
#include <string>
#include <vector>
#include "MocapApi.h"

namespace MocapApi{
    namespace bvh {

        extern const std::array<std::string, JointTag_JointsCount> kJoints;

        extern const std::map<EMCPJointTag, std::vector<EMCPJointTag>> kHierarchy;

        extern const std::map<EMCPJointTag, std::vector<EMCPJointTag>> kLegacyHierarchy;

    }
}