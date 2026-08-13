#include <MocapApi.h>
#include <windows.h>
#include <chrono>
#include <thread>
#include <windowsnumerics.h>
#include <timeapi.h>
#include <signal.h>
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <ctime>
#include <memory>
#include <iomanip>
#include <sstream>
#include <cstdarg>
#include <filesystem>
#include <cstdio>
#include <algorithm>
#pragma comment(lib,"winmm.lib")

using namespace MocapApi;
using namespace Windows::Foundation::Numerics;

// 服务配置
std::string strServerIP = "127.0.0.1";
uint32_t strServerPort = 8002;

// 日志配置
bool bPrint2Buffer = true;
size_t nBufferLen = 1024 * 200 * 1024;
char* logBuffer = nullptr;
int logOffset = 0;

// File log
static std::ofstream g_logFile;

// Protocol: true = TCP, false = UDP (default)
bool g_useTCP = false;

// AvatarUpdated logging switch
bool g_verboseAvatarUpdatedLog = true;

// Other event logging switches (loaded from local config)
bool g_verboseMarkerLog = true;
bool g_verboseImuLog = true;
bool g_verboseRigidbodyLog = true;

// New flags: control whether to continue processing after printing server/device timestamps
bool g_verboseTrackerLog = true;
bool g_verboseDeviceLog = true;

// Debug/diagnostic logging switch
// false: disable extra debug prints (event count/type, logDtMs, local NowTimestamp)
bool g_verboseDebugLog = true;

static void loadLogConfig()
{
    const char* fileName = "mocap_log.cfg";
    std::ifstream in(fileName);
    if (!in.is_open()) {
        return;
    }

    std::string line;
    while (std::getline(in, line)) {
        auto trim = [](std::string& s) {
            while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
            size_t i = 0;
            while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
            s.erase(0, i);
        };

        trim(line);
        if (line.empty() || line[0] == '#') continue;

        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        trim(key);
        trim(val);

        auto parseBool = [](const std::string& v, bool* out) {
            if (!out) return;
            if (v == "1" || v == "true" || v == "TRUE" || v == "True") *out = true;
            else if (v == "0" || v == "false" || v == "FALSE" || v == "False") *out = false;
        };

        if (key == "verbose_avatar") parseBool(val, &g_verboseAvatarUpdatedLog);
        else if (key == "verbose_marker") parseBool(val, &g_verboseMarkerLog);
        else if (key == "verbose_imu") parseBool(val, &g_verboseImuLog);
        else if (key == "verbose_rigidbody") parseBool(val, &g_verboseRigidbodyLog);
        else if (key == "verbose_tracker") parseBool(val, &g_verboseTrackerLog);
        else if (key == "verbose_device") parseBool(val, &g_verboseDeviceLog);
        else if (key == "verbose_debug") parseBool(val, &g_verboseDebugLog);
        else if (key == "use_tcp") parseBool(val, &g_useTCP);
        else if (key == "server_ip") {
            if (!val.empty()) strServerIP = val;
        }
        else if (key == "server_port") {
            try {
                int p = std::stoi(val);
                if (p > 0) strServerPort = static_cast<uint32_t>(p);
            } catch(...) { }
        }
    }
}

// helper: thread-safe localtime wrapper (Windows/localtime_s)
static std::tm safeLocalTime(std::time_t tt)
{
    std::tm tmv{};
    // localtime_s returns errno_t; ignore error but return zeroed tm on failure
    localtime_s(&tmv, &tt);
    return tmv;
}

// 骨骼节点定义
const char* tagnames[] = {
    "JointTag_Hips", "JointTag_RightUpLeg", "JointTag_RightLeg", "JointTag_RightFoot",
    "JointTag_LeftUpLeg", "JointTag_LeftLeg", "JointTag_LeftFoot", "JointTag_Spine",
    "JointTag_Spine1", "JointTag_Spine2", "JointTag_Neck", "JointTag_Neck1", "JointTag_Head",
    "JointTag_RightShoulder", "JointTag_RightArm", "JointTag_RightForeArm", "JointTag_RightHand",
    "JointTag_RightHandThumb1", "JointTag_RightHandThumb2", "JointTag_RightHandThumb3",
    "JointTag_RightInHandIndex", "JointTag_RightHandIndex1", "JointTag_RightHandIndex2",
    "JointTag_RightHandIndex3", "JointTag_RightInHandMiddle", "JointTag_RightHandMiddle1",
    "JointTag_RightHandMiddle2", "JointTag_RightHandMiddle3", "JointTag_RightInHandRing",
    "JointTag_RightHandRing1", "JointTag_RightHandRing2", "JointTag_RightHandRing3",
    "JointTag_RightInHandPinky", "JointTag_RightHandPinky1", "JointTag_RightHandPinky2",
    "JointTag_RightHandPinky3", "JointTag_LeftShoulder", "JointTag_LeftArm", "JointTag_LeftForeArm",
    "JointTag_LeftHand", "JointTag_LeftHandThumb1", "JointTag_LeftHandThumb2", "JointTag_LeftHandThumb3",
    "JointTag_LeftInHandIndex", "JointTag_LeftHandIndex1", "JointTag_LeftHandIndex2", "JointTag_LeftHandIndex3",
    "JointTag_LeftInHandMiddle", "JointTag_LeftHandMiddle1", "JointTag_LeftHandMiddle2", "JointTag_LeftHandMiddle3",
    "JointTag_LeftInHandRing", "JointTag_LeftHandRing1", "JointTag_LeftHandRing2", "JointTag_LeftHandRing3",
    "JointTag_LeftInHandPinky", "JointTag_LeftHandPinky1", "JointTag_LeftHandPinky2", "JointTag_LeftHandPinky3",
    "JointTag_JointsCount"
};

// 全局接口及句柄
EMCPError error = EMCPError::Error_None;
IMCPApplication* pGlobalApp = nullptr;
MCPApplicationHandle_t globalAppHandle = 0;
IMCPSettings* pGlobalSetting = nullptr;
MCPSettingsHandle_t globalSettingHandle = 0;
IMCPAliceHub* pAliceDataHub = nullptr;
MCPAliceBusHandle_t aliceBusHandle = 0;
IMCPAvatar* pAvatarInterface = nullptr;
MCPAvatarHandle_t avatarHandle = 0;
IMCPTracker* pDeviceInterface = nullptr;
MCPTrackerHandle_t deviceHandle = 0;
IMCPSensorModule* pImuInterface = nullptr;
MCPSensorModuleHandle_t imuHandle = 0;
IMCPMarker* pMarkerInterface = nullptr;
MCPMarkerHandle_t markerHandle = 0;
IMCPRigidBody* pRigidbodyInterface = nullptr;
MCPRigidBodyHandle_t rigidbodyHandle = 0;
IMCPPWR* pPWRInterface = nullptr;
MCPPWRHandle_t pwrHandle = 0;
IMCPRenderSettings* pRenderSetting = nullptr;
MCPRenderSettingsHandle_t renderSettingHandle = 0;

// 事件处理配置
static constexpr uint32_t nMaxEventCount = 16;
MCPEvent_t pEvents[nMaxEventCount] = {};
uint32_t nEventCount = 0;
MCPJointHandle_t joint = 0;
MCPJointHandle_t alljoint[59] = {};

// forward declarations
int setMCPSettings(IMCPSettings* setting, MCPSettingsHandle_t handle);
void setup();
void destroy();
void logQuit();
static void closeLogFile();

static BOOL WINAPI ConsoleControlHandler(DWORD ctrlType)
{
    switch (ctrlType) {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
    case CTRL_CLOSE_EVENT:
    case CTRL_LOGOFF_EVENT:
    case CTRL_SHUTDOWN_EVENT:
        logQuit();
        closeLogFile();
        return FALSE;
    default:
        return FALSE;
    }
}

// 获取错误码对应的中文提示
const char* getErrorMsg(EMCPError error) {
    switch (error) {
    case Error_None: return "No error";
    case Error_MoreEvent: return "More events available";
    case Error_InsufficientBuffer: return "Insufficient buffer";
    case Error_InvalidObject: return "Invalid object";
    case Error_InvalidHandle: return "Invalid handle";
    case Error_InvalidParameter: return "Invalid parameter";
    case Error_NotSupported: return "Not supported";
    case Error_IgnoreUDPSetting: return "Ignore UDP setting";
    case Error_IgnoreTCPSetting: return "Ignore TCP setting";
    case Error_IgnoreBvhSetting: return "Ignore BVH setting";
    case Error_JointNotFound: return "Joint not found";
    case Error_WithoutTransformation: return "Without transformation";
    case Error_NoneMessage: return "No message available";
    case Error_NoneParent: return "No parent";
    case Error_NoneChild: return "No child";
    case Error_AddressInUse: return "Address in use";
    case Error_ServerNotReady: return "Server not ready";
    case Error_ClientNotReady: return "Client not ready";
    case Error_IncompleteCommand: return "Incomplete command";
    case Error_UDP: return "UDP error";
    case Error_TCP: return "TCP error";
    case Error_QueuedCommandFaild: return "Queued command failed";
    case Error_InterfaceIncompatible: return "Interface incompatible";
    default: return "Unknown error";
    }
}

//日志打印宏定义
#define PrintInfo(...) logPrint(__VA_ARGS__)

// 日志缓冲区检查
void logQuit()
{
    if (!logBuffer || logOffset <= 0) return;

    if (g_logFile.is_open()) {
        g_logFile.write(logBuffer, logOffset);
        g_logFile.flush();
    } else {
        std::ofstream outfile("./record.log", std::ios::app | std::ios::binary);
        if (outfile.is_open()) {
            outfile.write(logBuffer, logOffset);
            outfile.close();
        }
    }

    logOffset = 0;
    logBuffer[0] = '\0';
}

// helper to get exe directory
static std::string GetExeDirectory()
{
    char buffer[MAX_PATH] = {0};
    GetModuleFileNameA(NULL, buffer, MAX_PATH);
    std::string path(buffer);
    size_t pos = path.find_last_of("\\/");
    if (pos != std::string::npos) return path.substr(0, pos);
    return ".";
}

static void openLogFile()
{
    try {
        std::string dir = GetExeDirectory();
        std::time_t t = std::time(nullptr);
        std::tm tmv = safeLocalTime(t);
        char filename[128];
        std::snprintf(filename, sizeof(filename), "mocap_log_%04d%02d%02d_%02d%02d%02d.txt",
            tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday, tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
        std::filesystem::path p = std::filesystem::path(dir) / filename;
        g_logFile.open(p.string(), std::ios::out | std::ios::app | std::ios::binary);
    }
    catch (...) {
        // ignore
    }

    if (bPrint2Buffer && !logBuffer && nBufferLen > 0) {
        logBuffer = new char[nBufferLen];
        logBuffer[0] = '\0';
        logOffset = 0;
    }
}

static void closeLogFile()
{
    if (g_logFile.is_open()) {
        g_logFile.flush();
        g_logFile.close();
    }
}

static void logPrint(const char* format, ...)
{
    char buf[8192];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);

    if (n < 0) return;

    // Ensure null-termination
    buf[sizeof(buf) - 1] = '\0';

    printf("%s", buf);

    if (bPrint2Buffer) {
        if (!logBuffer || nBufferLen == 0) return;

        size_t toWrite = static_cast<size_t>(n);
        if (toWrite >= sizeof(buf)) {
            toWrite = sizeof(buf) - 1;
        }

        if (static_cast<size_t>(logOffset) + toWrite + 1 > nBufferLen) {
            size_t newLen = nBufferLen;
            while (static_cast<size_t>(logOffset) + toWrite + 1 > newLen) {
                newLen *= 2;
            }

            char* newBuffer = new char[newLen];
            if (logOffset > 0) {
                memcpy(newBuffer, logBuffer, logOffset);
            }
            newBuffer[logOffset] = '\0';
            delete[] logBuffer;
            logBuffer = newBuffer;
            nBufferLen = newLen;
        }

        memcpy(logBuffer + logOffset, buf, toWrite);
        logOffset += static_cast<int>(toWrite);
        logBuffer[logOffset] = '\0';
    }
    else {
        if (g_logFile.is_open()) {
            g_logFile << buf;
        }
    }
}

// Now unify localtime usage in timestamp printing functions
void printGenericTimestampEx(const char* type, uint64_t microseconds)
{
    uint64_t seconds = microseconds / 1000000;
    uint32_t milliseconds = (microseconds / 1000) % 1000;

    std::time_t tt = static_cast<std::time_t>(seconds);
    std::tm datetime = safeLocalTime(tt);

    PrintInfo("[%s] Timestamp: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        type,
        datetime.tm_year + 1900,
        datetime.tm_mon + 1,
        datetime.tm_mday,
        datetime.tm_hour,
        datetime.tm_min,
        datetime.tm_sec,
        milliseconds);
}

void printGenericTimestamp(const char* dataType, uint64_t timestamp)
{
    uint64_t seconds = timestamp / 1000;
    uint32_t milliseconds = timestamp % 1000;

    std::time_t tt = static_cast<std::time_t>(seconds);
    std::tm datetime = safeLocalTime(tt);

    PrintInfo("========================================\n");
    PrintInfo("[%s] Timestamp: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        dataType,
        datetime.tm_year + 1900,
        datetime.tm_mon + 1,
        datetime.tm_mday,
        datetime.tm_hour,
        datetime.tm_min,
        datetime.tm_sec,
        milliseconds);
    PrintInfo("========================================\n");
}

void printDeviceTimestamp()
{
    auto now = std::chrono::system_clock::now();
    std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm = safeLocalTime(now_time_t);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    PrintInfo("========================================\n");
    PrintInfo("[Device] Timestamp: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        now_tm.tm_year + 1900,
        now_tm.tm_mon + 1,
        now_tm.tm_mday,
        now_tm.tm_hour,
        now_tm.tm_min,
        now_tm.tm_sec,
        static_cast<int>(ms.count()));
    PrintInfo("----------------------------------------\n");
}

// Helper: print a local "NowTimestamp" block and call logDtMs for the given tag.
static uint64_t logDtMs(const char* tag); // forward declaration
static void printLocalNowTimestamp(const char* tag, const char* label)
{
    if (!g_verboseDebugLog) return;
    logDtMs(tag);

   

    auto now = std::chrono::system_clock::now();
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::time_t now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm now_tm = safeLocalTime(now_time_t);

    PrintInfo("========================================\n");
    PrintInfo("[%s] NowTimes: %04d-%02d-%02d %02d:%02d:%02d.%03d\n",
        label,
        now_tm.tm_year + 1900,
        now_tm.tm_mon + 1,
        now_tm.tm_mday,
        now_tm.tm_hour,
        now_tm.tm_min,
        now_tm.tm_sec,
        static_cast<int>(ms.count()));
    PrintInfo("========================================\n");
}

static uint64_t nowMs()
{
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
}

static uint64_t logDtMs(const char* tag)
{
    static uint64_t s_lastByTag[8] = {};
    static const char* s_tags[8] = {};

    int slot = -1;
    for (int i = 0; i < 8; ++i) {
        if (s_tags[i] && strcmp(s_tags[i], tag) == 0) {
            slot = i;
            break;
        }
        if (!s_tags[i] && slot == -1) slot = i;
    }

    if (slot >= 0 && !s_tags[slot]) {
        s_tags[slot] = tag;
    }

    const uint64_t now = nowMs();
    uint64_t dt = 0;
    if (slot >= 0) {
        dt = (s_lastByTag[slot] == 0) ? 0 : (now - s_lastByTag[slot]);
        s_lastByTag[slot] = now;
    }

    if (g_verboseDebugLog) {
        PrintInfo("----[%s] begin----\n", tag);
        PrintInfo("----[%s] dt=%llums-----\n", tag, (unsigned long long)dt);
        PrintInfo("----[%s] end----\n", tag);
    }

    return dt;
}



void updateJoints(MCPJointHandle_t joint, MCPAvatarHandle_t avatar)
{
    IMCPJoint* jointMgr = nullptr;
    MCPGetGenericInterface(IMCPJoint_Version, reinterpret_cast<void**>(&jointMgr));
    if (!jointMgr) return;

    const char* name = nullptr;
    error = jointMgr->GetJointName(&name, joint);
    if (!name) return;

    MCPJointHandle_t tmpjoint = 0;
    pAvatarInterface->GetAvatarJointByName(name, &tmpjoint, avatar);

    float3 p;
    float4 r;
    MCPJointHandle_t childjoints[5];
    EMCPJointTag jointtags[5];
    uint32_t numberOfChildren = 0;
    EMCPJointTag jointT;

    if (joint) {
        error = jointMgr->GetJointLocalRotation(&r.x, &r.y, &r.w, &r.z, joint);
        error = jointMgr->GetJointLocalPosition(&p.x, &p.y, &p.z, joint);

        // 处理位移数据可能的错误
        if (error != Error_None) {
            PrintInfo("Failed to retrieve position for joint <%s> (displacement possibly not enabled), defaulting to (0,0,0)\n", name);
            p.x = p.y = p.z = 0;
        }

        error = jointMgr->GetJointTag(&jointT, joint);

        PrintInfo("  Joint: %s (Tag: %d - %s)\n"
            "    Position: (%.3f, %.3f, %.3f)\n"
            "    Quaternion: (%.6f, %.6f, %.6f, %.6f)\n"
            , name, jointT, tagnames[jointT]
            , p.x, p.y, p.z
            , r.w, r.x, r.y, r.z);

        // 获取欧拉角
        error = jointMgr->GetJointLocalRotationByEuler(&p.x, &p.y, &p.z, joint);
        PrintInfo("    Euler Angles: (%.3f, %.3f, %.3f)\n\n", p.x, p.y, p.z);

        // 处理子关节
        error = jointMgr->GetJointChild(nullptr, &numberOfChildren, joint);


        if (numberOfChildren > 0) {
            error = jointMgr->GetJointChild(childjoints, &numberOfChildren, joint);
            for (uint32_t j = 0; j < numberOfChildren; j++) {
                updateJoints(childjoints[j], avatar);
            }
        }
    }
}



static std::string formatTimestamp(double timestamp, uint64_t rawTimestamp)
{
    if (timestamp <= 0.0 && rawTimestamp == 0) {
        return "---- (--)";
    }

    uint64_t rawValue = 0;
    uint64_t msecs = 0;

    if (rawTimestamp > 0) {
        rawValue = rawTimestamp;
        msecs = rawTimestamp / 1000000ULL;
    } else {
        rawValue = static_cast<uint64_t>(timestamp * 1000.0);
        msecs = rawValue;
    }

    std::time_t tt = static_cast<std::time_t>(msecs / 1000ULL);
    std::tm tmv = safeLocalTime(tt);
    uint32_t ms = static_cast<uint32_t>(msecs % 1000ULL);

    std::ostringstream oss;
    oss << std::setfill('0')
        << (tmv.tm_year + 1900) << '-'
        << std::setw(2) << (tmv.tm_mon + 1) << '-'
        << std::setw(2) << tmv.tm_mday << ' '
        << std::setw(2) << tmv.tm_hour << ':'
        << std::setw(2) << tmv.tm_min << ':'
        << std::setw(2) << tmv.tm_sec << '.'
        << std::setw(3) << ms
        << " (" << rawValue << ")";

    return oss.str();
}

// 设置MCP参数
int setMCPSettings(IMCPSettings* setting, MCPSettingsHandle_t handle)
{
    if (!setting || handle == 0) return 1;

    error = setting->SetSettingsBvhData(BvhDataType_Binary, handle);
    error = setting->SetSettingsBvhRotation(BvhRotation_YXZ, handle);
    error = setting->SetSettingsBvhTransformation(BvhTransformation_Disable, handle);

    if (g_useTCP) {
        error = setting->SetSettingsTCP(strServerIP.c_str(), strServerPort, handle);
    } else {
        error = setting->SetSettingsUDP(strServerPort, handle);
    }

    return 0;
}

// 初始化设置
void setup()
{
    // Create and init global App
    error = MCPGetGenericInterface(IMCPApplication_Version, reinterpret_cast<void**>(&pGlobalApp));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPApplication: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    error = pGlobalApp->CreateApplication(&globalAppHandle);
    if (error != Error_None) {
        PrintInfo("Failed to create application: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    // Create and init global Settings
    error = MCPGetGenericInterface(IMCPSettings_Version, reinterpret_cast<void**>(&pGlobalSetting));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPSettings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    error = pGlobalSetting->CreateSettings(&globalSettingHandle);
    if (error != Error_None) {
        PrintInfo("Failed to create settings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    if (setMCPSettings(pGlobalSetting, globalSettingHandle) != 0) {
        PrintInfo("Failed to set MCP settings\n");
        return;
    }

    // Apply settings
    error = pGlobalApp->SetApplicationSettings(globalSettingHandle, globalAppHandle);
    if (error != Error_None) {
        PrintInfo("Failed to apply settings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    error = pGlobalSetting->DestroySettings(globalSettingHandle);
    if (error != Error_None) {
        PrintInfo("Failed to destroy settings: %s (code: %d)\n", getErrorMsg(error), error);
    }

    // Init data receive interfaces
    error = MCPGetGenericInterface(IMCPAvatar_Version, reinterpret_cast<void**>(&pAvatarInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPAvatar: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPSensorModule_Version, reinterpret_cast<void**>(&pImuInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPSensorModule: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPMarker_Version, reinterpret_cast<void**>(&pMarkerInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPMarker: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPRigidBody_Version, reinterpret_cast<void**>(&pRigidbodyInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPRigidBody: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPPWR_Version, reinterpret_cast<void**>(&pPWRInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPPWR: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPAliceHub_Version, reinterpret_cast<void**>(&pAliceDataHub));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPAliceHub: %s (code: %d)\n", getErrorMsg(error), error);
    }

    error = MCPGetGenericInterface(IMCPTracker_Version, reinterpret_cast<void**>(&pDeviceInterface));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPTracker: %s (code: %d)\n", getErrorMsg(error), error);
    }

    // Init event structs
    for (uint32_t i = 0; i < nMaxEventCount; i++) {
        pEvents[i].size = sizeof(MCPEvent_t);
    }

    // Init render settings
    error = MCPGetGenericInterface(IMCPRenderSettings_Version, reinterpret_cast<void**>(&pRenderSetting));
    if (error != Error_None) {
        PrintInfo("Failed to get IMCPRenderSettings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    error = pRenderSetting->GetPreDefRenderSettings(PreDefinedRenderSettings_Default, &renderSettingHandle);
    if (error != Error_None) {
        PrintInfo("Failed to get default render settings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    error = pGlobalApp->SetApplicationRenderSettings(renderSettingHandle, globalAppHandle);
    if (error != Error_None) {
        PrintInfo("Failed to apply render settings: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }

    // Open application
    error = pGlobalApp->OpenApplication(globalAppHandle);
    if (error != Error_None) {
        PrintInfo("Failed to open application: %s (code: %d)\n", getErrorMsg(error), error);
        return;
    }
}

// 资源销毁
void destroy()
{
    if (pGlobalApp) {
        error = pGlobalApp->CloseApplication(globalAppHandle);
        error = pGlobalApp->DestroyApplication(globalAppHandle);
    }
    if (logBuffer) {
        logQuit();
        delete[] logBuffer;
        logBuffer = nullptr;
    }
    closeLogFile();
}

int main(int argc, char** argv)
{

    loadLogConfig();
    openLogFile();
    SetConsoleCtrlHandler(ConsoleControlHandler, TRUE);

    PrintInfo("***MocapAPI Client***\n");
    PrintInfo("Server IP: %s    Port: %d\n", strServerIP.c_str(), strServerPort);

    // 初始化设置错误处理
    setup();

    bool isListening = true;
    bool isPaused = false;
    bool prevRButtonDown = false;

    while (isListening) {
        if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
            PrintInfo("[Control] Exit requested\n");
            isListening = false;
            continue;
        }

        // Toggle pause/resume on mouse right click.
        const bool rButtonDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        if (rButtonDown && !prevRButtonDown) {
            isPaused = !isPaused;
            PrintInfo("[Control] %s\n", isPaused ? "Paused" : "Resumed");
        }
        prevRButtonDown = rButtonDown;

        if (isPaused) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        nEventCount = 0;
        error = pGlobalApp->PollApplicationNextEvent(nullptr, &nEventCount, globalAppHandle);

        if (nEventCount) {

            error = pGlobalApp->PollApplicationNextEvent(pEvents, &nEventCount, globalAppHandle);
            if (error != Error_None) {
                PrintInfo("warn: %s\n", getErrorMsg(error));
            }
            if (g_verboseDebugLog && nEventCount >= 1)
            {
                PrintInfo("[Debug] nEventCount=%u\n", nEventCount);
                for (uint32_t k = 0; k < nEventCount; ++k) {
                    PrintInfo("[Debug]  pEvents[%u].eventType=%d\n", k, (int)pEvents[k].eventType);
                }
           }
            for (uint32_t i = 0; i < nEventCount; i++) {

                switch (pEvents[i].eventType)
                {
                case MCPEvent_AvatarUpdated: {
                    avatarHandle = pEvents[i].eventData.motionData.avatarHandle;
                    // print local now timestamp + dt if enabled
                    printLocalNowTimestamp("AvatarUpdated", "Avatar");

                    double avatarTimestamp = pEvents[i].fTimestamp; // fallback
                    uint64_t avatarRawTimestamp = 0;
                    uint32_t ptpSec = 0, ptpNano = 0;
                    if (pAvatarInterface->GetAvatarPosturePtpTime(&ptpSec, &ptpNano, avatarHandle) == MocapApi::Error_None) {
                        avatarTimestamp = static_cast<double>(ptpSec) + static_cast<double>(ptpNano) / 1000000000.0;
                        avatarRawTimestamp = static_cast<uint64_t>(ptpSec) * 1000000000ULL + static_cast<uint64_t>(ptpNano);
                    }
                    if (avatarRawTimestamp == 0 && avatarTimestamp > 0.0) {
                        avatarRawTimestamp = static_cast<uint64_t>(avatarTimestamp * 1000000000.0);
                    }

                    PrintInfo("[Avatar] Timestamp: %s\n", formatTimestamp(avatarTimestamp, avatarRawTimestamp).c_str());

                    uint32_t hour = 0, minute = 0, second = 0, millisecond = 0;
                    error = pAvatarInterface->GetAvatarPostureTime(&hour, &minute, &second, &millisecond, avatarHandle);
                    if (error == Error_None) {
                        PrintInfo("[Avatar] PostureTime: %02u:%02u:%02u.%03u\n",
                            hour, minute, second, millisecond);
                    }
                    else {
                        PrintInfo("[Avatar] PostureTime unavailable: %s (code: %d)\n", getErrorMsg(error), error);
                    }

                    if (!g_verboseAvatarUpdatedLog) {
                        break;
                    }
                    const char* avatarName = nullptr;

                    error = pAvatarInterface->GetAvatarRootJoint(&joint, avatarHandle);
                    if (error != Error_None) {
                        PrintInfo("Failed to get avatar root joint: %s (code: %d)\n", getErrorMsg(error), error);
                    }

                    error = pAvatarInterface->GetAvatarName(&avatarName, avatarHandle);
                    if (error != Error_None) {
                        PrintInfo("Failed to get avatar name: %s (code: %d)\n", getErrorMsg(error), error);
                        avatarName = "Unknown";
                    }

                    PrintInfo("[Avatar] Name: %s\n", avatarName);

                    uint32_t jointSize = 0;
                    error = pAvatarInterface->GetAvatarJoints(nullptr, &jointSize, avatarHandle);
                    if (error != Error_None) {
                        PrintInfo("Failed to query joint count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    error = pAvatarInterface->GetAvatarJoints(alljoint, &jointSize, avatarHandle);
                    if (error != Error_None) {
                        PrintInfo("Failed to get joint list: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    MCPJointHandle_t jointHandle = 0;
                    error = pAvatarInterface->GetAvatarJointByName("Hips", &jointHandle, avatarHandle);
                    if (error == Error_None && jointSize > 0) {
                        updateJoints(jointHandle, avatarHandle);
                    }
                    else if (error != Error_None) {
                        PrintInfo("Failed to get joint 'Hips': %s (code: %d)\n", getErrorMsg(error), error);
                    }
                    break;
                }

                case MCPEvent_AliceMarkerUpdated: {
                    // print local now timestamp + dt if enabled
                    printLocalNowTimestamp("MarkerUpdated", "Marker");
                    uint64_t timestamp;
                    error = pAliceDataHub->GetMarkerTimestamp(&timestamp);
                    if (error != Error_None) {
                        PrintInfo("Failed to get marker timestamp: %s (code: %d)\n", getErrorMsg(error), error);
                        timestamp = 0;
                    }
                    printGenericTimestamp("Marker", timestamp);
                    if (!g_verboseMarkerLog) {
                        break;
                    }

                    uint32_t count = 0;
                    error = pAliceDataHub->GetMarkerList(nullptr, &count);
                    if (error != Error_None) {
                        PrintInfo("Failed to query marker count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    if (count > 0) {
                        auto recv = std::make_unique<MCPMarkerHandle_t[]>(count);
                        error = pAliceDataHub->GetMarkerList(recv.get(), &count);
                        if (error != Error_None) {
                            PrintInfo("Failed to get marker list: %s (code: %d)\n", getErrorMsg(error), error);
                            break;
                        }

                        PrintInfo("Marker Count: %u\n", count);
                        for (size_t j = 0; j < count; ++j) {
                            float pos[3];
                            error = pMarkerInterface->GetMarkerPosition(&pos[0], &pos[1], &pos[2], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Failed to get marker %zu position: %s (code: %d)\n",
                                    j + 1, getErrorMsg(error), error);
                            }
                            else {
                                PrintInfo("  Marker %zu: (%.3f, %.3f, %.3f)\n",
                                    j + 1, pos[0], pos[1], pos[2]);
                            }
                        }
                    }

                    break;
                }

                case MCPEvent_AliceIMUUpdated: {
                    // print local now timestamp + dt if enabled
                    printLocalNowTimestamp("IMUUpdated", "IMU");
                    uint64_t timestamp;
                    error = pAliceDataHub->GetSensorModuleTimestamp(&timestamp);
                    if (error != Error_None) {
                        PrintInfo("Failed to get IMU timestamp: %s (code: %d)\n", getErrorMsg(error), error);
                        timestamp = 0;
                    }
                    printGenericTimestamp("IMU", timestamp);
                    if (!g_verboseImuLog) {
                        break;
                    }

                    uint32_t count = 0;
                    error = pAliceDataHub->GetSensorModuleList(nullptr, &count);
                    if (error != Error_None) {
                        PrintInfo("Failed to query IMU count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    if (count > 0) {
                        auto recv = std::make_unique<MCPSensorModuleHandle_t[]>(count);
                        error = pAliceDataHub->GetSensorModuleList(recv.get(), &count);
                        if (error != Error_None) {
                            PrintInfo("Failed to get IMU list: %s (code: %d)\n", getErrorMsg(error), error);
                            break;
                        }

                        PrintInfo("IMU Count: %u\n", count);
                        for (size_t j = 0; j < count; ++j) {
                            uint32_t id;
                            float acce[3], gyro[3], quat[4];

                            error = pImuInterface->GetSensorModuleId(&id, recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Failed to get IMU id: %s (code: %d)\n", getErrorMsg(error), error);
                                continue;
                            }

                            error = pImuInterface->GetSensorModuleAcceleratedVelocity(&acce[0], &acce[1], &acce[2], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  IMU %u failed to get acceleration: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                            }

                            error = pImuInterface->GetSensorModuleAngularVelocity(&gyro[0], &gyro[1], &gyro[2], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  IMU %u failed to get angular velocity: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                            }

                            error = pImuInterface->GetSensorModulePosture(&quat[0], &quat[1], &quat[2], &quat[3], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  IMU %u failed to get posture: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                            }

                            PrintInfo("  IMU %u:\n"
                                "    Accelerometer: (%.3f, %.3f, %.3f)\n"
                                "    Gyroscope: (%.3f, %.3f, %.3f)\n"
                                "    Quaternion: (%.6f, %.6f, %.6f, %.6f)\n",
                                id, acce[0], acce[1], acce[2],
                                gyro[0], gyro[1], gyro[2],
                                quat[0], quat[1], quat[2], quat[3]);
                        }
                    }

                    break;
                }

                case MCPEvent_AliceRigidbodyUpdated: {
                    uint32_t count = 0;
                    error = pAliceDataHub->GetRigidBodyList(nullptr, &count);
                    if (error != Error_None) {
                        PrintInfo("Failed to query rigidbody count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }
                    // print local now timestamp + dt if enabled
                    printLocalNowTimestamp("_AliceRigidbodyUpdated", "RigidBody");
                    uint64_t timestamp;
                    error = pAliceDataHub->GetRigidBodyTimestamp(&timestamp);
                    PrintInfo("timestamp: %llu\n", timestamp);
                    if (error != Error_None) {
                        PrintInfo("Failed to get rigidbody timestamp: %s (code: %d)\n", getErrorMsg(error), error);
                        timestamp = 0;
                    }
                    printGenericTimestamp("RigidBody", timestamp);
                    if (!g_verboseRigidbodyLog) {
                        break;
                    }

                    if (count > 0) {
                        auto recv = std::make_unique<MCPRigidBodyHandle_t[]>(count);
                        error = pAliceDataHub->GetRigidBodyList(recv.get(), &count);
                        if (error != Error_None) {
                            PrintInfo("Failed to get rigidbody list: %s (code: %d)\n", getErrorMsg(error), error);
                            break;
                        }


                        PrintInfo("Rigid Body Count: %u\n", count);

                        for (size_t j = 0; j < count; ++j) {
                             int id;
                             float pos[3], quat[4], axisAngle[4];

                             error = pRigidbodyInterface->GetRigidBodyId(&id, recv[j]);
                             if (error != Error_None) {
                                PrintInfo("  Failed to get rigidbody id: %s (code: %d)\n", getErrorMsg(error), error);
                                continue;
                             }

                             error = pRigidbodyInterface->GetRigidBodyPosition(&pos[0], &pos[1], &pos[2], recv[j]);
                             if (error != Error_None) {
                                PrintInfo("  RigidBody %d failed to get position: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                             }

                             error = pRigidbodyInterface->GetRigidBodyRotation(&quat[0], &quat[1], &quat[2], &quat[3], recv[j]);
                             if (error != Error_None) {
                                PrintInfo("  RigidBody %d failed to get rotation: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                             }

                             error = pRigidbodyInterface->GetRigidBodyAxisAngle(&axisAngle[0], &axisAngle[1], &axisAngle[2], &axisAngle[3], recv[j]);
                             if (error != Error_None) {
                                PrintInfo("  RigidBody %d failed to get axis-angle: %s (code: %d)\n", id, getErrorMsg(error), error);
                            }
                            else {
                                PrintInfo("  RigidBody %d:\n"
                                    "    Position: (%.3f, %.3f, %.3f)\n"
                                    "    Quaternion: (%.6f, %.6f, %.6f, %.6f)\n"
                                    "    AxisAngle: (%.3f, %.3f, %.3f) %.3f\n",
                                    id, pos[0], pos[1], pos[2],
                                    quat[0], quat[1], quat[2], quat[3],
                                    axisAngle[0], axisAngle[1], axisAngle[2], axisAngle[3]);
                            }
                        }
                    }

                    break;
                }

                case MCPEvent_AliceTrackerUpdated: {
                 
                    printLocalNowTimestamp("TrackerUpdated", "Tracker");
                    uint32_t count = 0;
                    error = pAliceDataHub->GetPWRList(nullptr, &count);
                    if (error != Error_None) {
                        PrintInfo("Failed to query tracker count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    if (count > 0) {
                        auto recv = std::make_unique<MCPPWRHandle_t[]>(count);
                        error = pAliceDataHub->GetPWRList(recv.get(), &count);
                        if (error != Error_None) {
                            PrintInfo("Failed to get tracker list: %s (code: %d)\n", getErrorMsg(error), error);
                            break;
                        }

                        uint64_t timestamp;
                        error = pAliceDataHub->GetPWRTimestamp(&timestamp);
                        if (error != Error_None) {
                            PrintInfo("Failed to get tracker timestamp: %s (code: %d)\n", getErrorMsg(error), error);
                            timestamp = 0;
                        }
                        printGenericTimestamp("Tracker", timestamp);

                        // if disabled by config, skip the rest of tracker processing
                        if (!g_verboseTrackerLog) {
                            break;
                        }

                        PrintInfo("Tracker Count: %u\n", count);
                        if (!g_verboseAvatarUpdatedLog) {
                            break;
                        }
                        for (size_t j = 0; j < count; ++j) {
                            uint32_t id;
                            int status;
                            float pos[3], quat[4];

                            error = pPWRInterface->GetPWRId(&id, recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Failed to get tracker id: %s (code: %d)\n", getErrorMsg(error), error);
                                continue;
                            }

                            error = pPWRInterface->GetPWRStatus(&status, recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Tracker %u failed to get status: %s (code: %d)\n", id, getErrorMsg(error), error);
                                status = -1;
                            }

                            error = pPWRInterface->GetPWRPosition(&pos[0], &pos[1], &pos[2], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Tracker %u failed to get position: %s (code: %d)\n", id, getErrorMsg(error), error);
                                continue;
                            }

                            error = pPWRInterface->GetPWRQuaternion(&quat[0], &quat[1], &quat[2], &quat[3], recv[j]);
                            if (error != Error_None) {
                                PrintInfo("  Tracker %u failed to get quaternion: %s (code: %d)\n", getErrorMsg(error), error);
                            }
                            else {
                                PrintInfo("  Tracker %u:\n"
                                    "    Status: %d\n"
                                    "    Position: (%.3f, %.3f, %.3f)\n"
                                    "    Quaternion: (%.6f, %.6f, %.6f, %.6f)\n",
                                    id, status, pos[0], pos[1], pos[2],
                                    quat[0], quat[1], quat[2], quat[3]);
                            }
                        }
                    }

                    break;
                }

                case MCPEvent_TrackerUpdated: {
                    printLocalNowTimestamp("DeviceUpdated", "Device");
                    deviceHandle = pEvents[i].eventData.trackerData._trackerHandle;
                    int count = 0;
                    error = pDeviceInterface->GetDeviceCount(&count, deviceHandle);
                    if (error != Error_None) {
                        PrintInfo("Failed to get device count: %s (code: %d)\n", getErrorMsg(error), error);
                        break;
                    }

                    printDeviceTimestamp();

                    // if disabled by config, skip the rest of device processing
                    if (!g_verboseDeviceLog) {
                        break;
                    }

                    PrintInfo("Device Count: %d\n", count);

                    for (int j = 0; j < count; ++j) {
                        const char* name;
                        float pos[3], quat[4];

                        error = pDeviceInterface->GetDeviceName(j, &name, deviceHandle);
                        if (error != Error_None) {
                            PrintInfo("  Failed to get device %d name: %s (code: %d)\n", j + 1, getErrorMsg(error), error);
                            continue;
                        }

                        error = pDeviceInterface->GetTrackerPosition(&pos[0], &pos[1], &pos[2], name, deviceHandle);
                        if (error != Error_None) {
                            PrintInfo("  Device %s failed to get position: %s (code: %d)\n", name, getErrorMsg(error), error);
                            continue;
                        }

                        error = pDeviceInterface->GetTrackerRotation(&quat[0], &quat[1], &quat[2], &quat[3], name, deviceHandle);
                        if (error != Error_None) {
                            PrintInfo("  Device %s failed to get rotation: %s (code: %d)\n", name, getErrorMsg(error), error);
                        }
                        else {
                            PrintInfo("  Device %s:\n"
                                "    Position: (%.3f, %.3f, %.3f)\n"
                                "    Quaternion: (%.6f, %.6f, %.6f, %.6f)\n",
                                name, pos[0], pos[1], pos[2],
                                quat[0], quat[1], quat[2], quat[3]);
                        }
                    }
                    break;
                }

                default:
                    break;
                }
            }
        }

        // 短暂休眠避免CPU占用过高
     // std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    destroy();
    return 0;
}