#include "MocapApi.h"

#include <boost/algorithm/string.hpp>
#include <cassert>
#include <cstring>
#include <string_view>

#include "Version"
#include "interface_item.h"
#include "mcp_alice_data.h"
#include "mcp_alice_hub.h"
#include "mcp_application.h"
#include "mcp_avatar.h"
#include "mcp_body_part.h"
#include "mcp_calibrate_motion_progress.h"
#include "mcp_command.h"
#include "mcp_joint.h"
#include "mcp_marker.h"
#include "mcp_pwr.h"
#include "mcp_record_notify.h"
#include "mcp_render_settings.h"
#include "mcp_rigid_body.h"
#include "mcp_robot.h"
#include "mcp_sensor_module.h"
#include "mcp_settings.h"
#include "mcp_system.h"
#include "mcp_tracker.h"

#define DEF_UINT(r) 0x##r
#define TO_UINT(ver) DEF_UINT(ver)

namespace MocapApi {
const std::unordered_map<std::string, CPP_INTERFACE_ITEM> kCPPInterfaceMap = {
#define INTERFACE_ITEM(n) \
  { "IMCP" #n, CPP_INTERFACE_ITEM(IMCP##n##_Version, CMCP##n::Manager::get) }
    INTERFACE_ITEM(Application),
    INTERFACE_ITEM(Settings),
    INTERFACE_ITEM(Avatar),
    INTERFACE_ITEM(Joint),
    INTERFACE_ITEM(RenderSettings),
    INTERFACE_ITEM(SensorModule),
    INTERFACE_ITEM(BodyPart),
    INTERFACE_ITEM(RigidBody),
    INTERFACE_ITEM(Tracker),
    INTERFACE_ITEM(Command),
    INTERFACE_ITEM(CalibrateMotionProgress),
    INTERFACE_ITEM(RecordNotify),
    INTERFACE_ITEM(AliceHub),
    INTERFACE_ITEM(Marker),
    INTERFACE_ITEM(PWR),
    INTERFACE_ITEM(System),
    INTERFACE_ITEM(Robot),
#undef INTERFACE_ITEM
};
namespace {
const std::string kVersionString(MOCAP_API_FILE_VERSION_STRING);

template <typename Version>
bool testCompatiblity(const Version& curv, const std::vector<uint32_t>& reqv) {
  auto curvv = reinterpret_cast<const uint32_t*>(&curv);
  if (reqv[1] != curvv[1]) {
    return false;  // ????????? [4/18/2023 Brian.Wang]
  } else {
    return reqv[0] <= curvv[0];  // ???????????????? [4/18/2023 Brian.Wang]
  }
}

template <typename Version>
bool testCompatiblity(const Version& v, const std::vector<std::string>& vs) {
  std::vector<uint32_t> vv;
  vv.reserve(2);
  std::for_each(vs.begin() + 1, vs.end(), [&vv](const auto& s) {
    auto sc = boost::trim_copy_if(s, boost::is_any_of("_\0 "));
    if (!sc.empty()) {
      char* endPtr = nullptr;
      vv.push_back(std::strtod(s.data(), &endPtr));
    }
  });
  while (vv.size() < 2) {
    vv.push_back(0);
  }
  return testCompatiblity(v, vv);
}

template <typename Fn, typename Map>
EMCPError getInterfaceCalass(Fn&& fn, const std::string& interfaceDesc,
                             const Map& interfaceMap) {
  std::vector<std::string> vers;
  vers.reserve(4);
  boost::algorithm::split(vers, interfaceDesc,
                          boost::algorithm::is_any_of("_"));
  if (vers.size() > 1) {
    auto iter = interfaceMap.find(vers[0]);
    if (iter != interfaceMap.end()) {
      auto& item = iter->second;
      if (testCompatiblity(item, vers)) {
        fn(item);
        return Error_None;
      } else {
        return Error_InterfaceIncompatible;
      }
    } else {
      return Error_InvalidParameter;
    }
  } else {
    return Error_InvalidParameter;
  }
}

EMCPError GetGenericInterface(const char* pchInterfaceVersion,
                              void** ppInterface) {
  const static char kProcTable[] = "PROC_TABLE:";
  *ppInterface = nullptr;
  if (!boost::algorithm::starts_with(pchInterfaceVersion, kProcTable)) {
    return getInterfaceCalass(
        [ppInterface](auto& item) { *ppInterface = item._pfGetInterface(); },
        std::string(pchInterfaceVersion), kCPPInterfaceMap);
  } else {
    return getInterfaceCalass(
        [ppInterface](auto& item) {
          *ppInterface = const_cast<void*>(item._obj);
        },
        std::string(&pchInterfaceVersion[sizeof(kProcTable) - 1]),
        kCInterfaceMap);
  }
}
}  // namespace

MCP_INTERFACE EMCPError MCP_CALLTYPE
MCPGetGenericInterface(const char* pchInterfaceVersion, void** ppInterface) {
  return GetGenericInterface(pchInterfaceVersion, ppInterface);
}

MCP_INTERFACE void MCP_CALLTYPE MCPGetMocapApiVersion(uint32_t* major,
                                                      uint32_t* minor,
                                                      uint32_t* build,
                                                      uint32_t* revision) {
  *major = MOCAP_API_VERSION_MAJOR;
  *minor = MOCAP_API_VERSION_MINOR;
  *build = MOCAP_API_VERSION_BUILD;
  *revision = TO_UINT(MOCAP_API_VERSION_REVISION);
}

MCP_INTERFACE const char* MCP_CALLTYPE MCPGetMocapApiVersionString(void) {
  return kVersionString.data();
}

}  // namespace MocapApi