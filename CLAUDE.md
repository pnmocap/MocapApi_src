# MocapApi — Claude Code 项目文档

## 项目简介

MocapApi 是诺亦腾（Noitom）动作捕捉数据接收 SDK，下一代 NeuronDataReader（NDR）。

- 接收来自 **AxisStudio**、**Pnlab** 的 Socket 外发数据
- 跨平台：Windows / Linux / macOS / Android
- 多语言接口：C++ / C / C#
- 引擎支持：Unity3D / Unreal Engine
- 当前版本：`v0.0.62`（`MOCAP_API_VERSION_BUILD`）

---

## 构建

### 依赖环境变量

```
DEVLIBS   = 第三方库根目录（含 boost_1_81_0、eigen3.3.7）
DEVTOOLS  = 开发工具根目录（含 cmake/libs）
PYTHON_DIR = C:/Python/Python39
LLVM_BIN_DIR = C:\Program Files\LLVM\bin
```

### 步骤

```bash
# 1. 生成 MocapCApi.h / MocapCApi.cpp（需 Python 3.9 venv）
build/interface_generator.bat

# 2. CMake 配置（Windows x64）
cmake -H./ -B./vs142 -G"Visual Studio 16 2019" -Ax64

# 3. 编译（或用 VS 打开 .sln）
cmake --build ./vs142 --config Release
```

### CMake 选项

| 选项 | 默认 | 说明 |
|------|------|------|
| `BUILD_SHARED` | ON | 构建动态库 MocapApi.dll/.so |
| `BUILD_STATIC` | OFF | 构建静态库 MocapApi_s |
| `BUILD_UNITTEST` | ON | 构建单元测试 |

### 输出目录

```
build/bin/   — 可执行文件
build/lib/   — 库文件
```

---

## 目录结构

```
master/
├── include/                    # 公开头文件（用户直接使用）
│   ├── MocapApi.h              # C++ 接口（主要）
│   ├── MocapCApi.h             # C 接口（自动生成）
│   └── MocapApi.cs             # C# 接口
├── src/
│   ├── MocapApi/               # 核心库实现
│   │   ├── MocapApi.h          # 内部完整接口声明（含实现类）
│   │   ├── MocapApi.cpp        # MCPGetGenericInterface 入口
│   │   ├── mcp_application.*   # IMCPApplication 主类
│   │   ├── mcp_settings.*      # IMCPSettings 连接配置
│   │   ├── mcp_render_settings.* # IMCPRenderSettings 坐标系
│   │   ├── mcp_avatar.*        # IMCPAvatar 角色数据
│   │   ├── mcp_joint.*         # IMCPJoint 骨骼关节（60个）
│   │   ├── mcp_body_part.*     # IMCPBodyPart 肢体部位
│   │   ├── mcp_sensor_module.* # IMCPSensorModule IMU传感器
│   │   ├── mcp_rigid_body.*    # IMCPRigidBody 刚体
│   │   ├── mcp_tracker.*       # IMCPTracker 外部追踪器
│   │   ├── mcp_marker.*        # IMCPMarker 光学标记点
│   │   ├── mcp_pwr.*           # IMCPPWR 位置旋转数据
│   │   ├── mcp_alice_hub.*     # IMCPAliceHub Alice总线聚合
│   │   ├── mcp_alice_data.*    # Alice 数据类型
│   │   ├── mcp_command.*       # IMCPCommand 命令系统
│   │   ├── mcp_calibrate_motion_progress.* # 校准进度
│   │   ├── mcp_record_notify.* # IMCPRecordNotify 录制通知
│   │   ├── mcp_system.*        # IMCPSystem 系统信息
│   │   ├── mcp_robot.*         # IMCPRobot 机器人Retarget
│   │   ├── bvh_application.*   # BVH 数据包解析（V1/V2/V3）
│   │   ├── calc_package.*      # Calc 数据包解析
│   │   ├── alice_package.*     # Alice 协议包解析
│   │   ├── alice_protocal.h    # Alice 协议定义
│   │   ├── tracker_application.* # Tracker 数据解析
│   │   ├── bidirection.*       # 双向通信 MessagePort
│   │   ├── command.*           # 命令编解码
│   │   ├── socket.*            # UDP/TCP 网络封装
│   │   ├── coordinate_system.* # 坐标系变换
│   │   ├── bvh_euler_2_quat.*  # 欧拉角→四元数
│   │   ├── package_cache.*     # 数据帧缓存
│   │   ├── render_system.*     # 渲染系统适配
│   │   ├── handle_manager.hpp  # 句柄管理模板
│   │   ├── handle_set.hpp      # 句柄集合
│   │   ├── posture_calc.*      # 姿态计算
│   │   ├── timecode_dec.*      # 时间码解码
│   │   ├── notify_handlers.*   # 通知处理
│   │   ├── event_poller.h      # 事件轮询抽象
│   │   ├── debug.*             # 调试工具
│   │   └── unittest/           # 内部单元测试
│   ├── libdu/                  # 网络底层库（libuv封装）
│   │   ├── libdu.h             # Buffer/Client/Server 接口
│   │   ├── client_impl.*       # TCP/UDP 客户端
│   │   └── server_impl.*       # TCP/UDP 服务端
│   └── librobot/               # 机器人运动学库
│       ├── include/robot.h     # 机器人接口
│       ├── include/ik.h        # 逆运动学
│       └── src/                # 实现
├── samples/
│   ├── wtl/                    # Windows WTL 可视化调试工具
│   └── terminal/               # 终端 Demo
├── doc/
│   ├── user/MocapApi_zh.md     # 用户文档（中文，详细 API 说明）
│   └── dev/                    # 开发文档（协议细节）
├── third_part/                 # 第三方依赖
│   ├── spdlog-1.5.0/           # 日志库
│   ├── rapidjson/              # JSON 解析
│   ├── libuv-1.34.0/           # 异步 I/O
│   ├── json/                   # nlohmann/json
│   └── glm/                    # 图形数学库
└── build/
    └── interface_generator.py  # 自动生成 MocapCApi.h/cpp
```

---

## 核心架构

### 接口设计模式

两种核心类型配合使用：

```cpp
// 句柄：对象索引，uint64_t，负责组织数据
MCPApplicationHandle_t hApp;

// 接口：无状态访问器，通过 MCPGetGenericInterface 获取
IMCPApplication* app = nullptr;
MCPGetGenericInterface(IMCPApplication_Version, (void**)&app);
```

**接口版本字符串**（每个接口都有，用于兼容性管理）：
```cpp
static const char * IMCPApplication_Version = "IMCPApplication_004";
static const char * IMCPJoint_Version        = "IMCPJoint_004";
static const char * IMCPAvatar_Version       = "IMCPAvatar_005";
// ... 以此类推
```

**修改接口时必须同步更新版本字符串**（数字递增）。

### Manager 模式

每个接口类都有内部 `Manager` 单例，同时继承接口类和句柄管理模板：

```cpp
class CMCPApplication::Manager
    : public IMCPApplication
    , public base::handle_manager<CMCPApplication, MCPApplicationHandle_t> {
    static Manager * get();  // 单例
    // ... 实现所有 IMCPApplication 方法
};
```

`MCPGetGenericInterface` 统一分发到各 Manager 单例：
```cpp
// src/MocapApi/MocapApi.cpp
EMCPError MCPGetGenericInterface(const char* pchInterfaceVersion, void** ppInterface) {
    // 匹配版本字符串 → 返回对应 Manager::get()
}
```

### C 接口自动生成

`MocapCApi.h`（C 接口）和 `MocapCApi.cpp` 由 `build/interface_generator.py` 从 `src/MocapApi/MocapApi.h` 自动生成，**不要手动编辑这两个文件**。

---

## 关键数据流

```
AxisStudio/Pnlab
      │ UDP/TCP Socket
      ▼
  CMCPApplication::onReceive()
      │
      ├─ BVH包 (0xDDFF...0xEEFF)    → bvh::PackageParser   → CMCPAvatar + CMCPJoint
      ├─ Calc包 (0xDCCF...0xECCF)   → calc::Parser          → CMCPAvatar (计算数据)
      ├─ Tracker包                   → tracker::PackageParser→ CMCPTracker
      ├─ Alice包                     → alice::Parser         → CMCPAliceHub
      └─ 双向通信 (0xD4DF...0xE4DF)  → bidirection::MessagePort → 命令响应
      │
      ▼
  PackageCache（可选缓存所有帧）
      │
      ▼
  MCPEvent_t 事件队列
      │
      ├─ Poll 模式: PollApplicationNextEvent()
      └─ 回调模式: RegisterEventHandler()
```

---

## 事件类型

| 事件 | 值 | 携带数据 |
|------|----|---------|
| `MCPEvent_AvatarUpdated` | 256 | `MCPAvatarHandle_t` |
| `MCPEvent_RigidBodyUpdated` | 512 | — |
| `MCPEvent_Error` | 768 | `EMCPError + info0` |
| `MCPEvent_SensorModulesUpdated` | 1024 | `MCPSensorModuleHandle_t` |
| `MCPEvent_TrackerUpdated` | 1280 | `MCPTrackerHandle_t` |
| `MCPEvent_CommandReply` | 1536 | `MCPCommandHandle_t + EMCPReplay` |
| `MCPEvent_Notify` | 1792 | `EMCPNotify + handle` |
| `MCPEvent_AliceIMUUpdated` | 4096 | Alice 数据 |

---

## BVH 数据包格式版本

| 版本 | 结构体 | 起始Token | 特性 |
|------|--------|-----------|------|
| V1 | `BVH_PIPE_DATA_FRAME` | 0xDDFF | 基础格式 |
| V2 | `BVH_PIPE_DATA_FRAME_EX` | 0xDDFF | +FrameIndex, +SMPTE时间码, +RigidBody, +接地信息 |
| V3 | `BVH_PIPE_DATA_FRAME_V_3` | 0xDDFF | +统一时间码类型(SMPTE/系统时间/PTP) |

---

## 命令系统

命令生命周期：

```cpp
// 创建命令
IMCPCommand* cmd;
MCPGetGenericInterface(IMCPCommand_Version, (void**)&cmd);
MCPCommandHandle_t hCmd;
cmd->CreateCommand(CommandStartCapture, &hCmd);

// 可选：设置参数
cmd->SetCommandExtraFlags(StartCaptureFlag_EnablePtp, hCmd);
cmd->SetCommandExtraLong(CommandExtraLong_AvatarName, (intptr_t)"avatarName", hCmd);

// 发送
app->QueuedServerCommand(hCmd, hApp);

// 结果通过事件回传：MCPEvent_CommandReply
// event.eventData.commandRespond._replay:
//   MCPReplay_Response = 0  (已收到)
//   MCPReplay_Running  = 1  (执行中)
//   MCPReplay_Result   = 2  (完成)

cmd->DestroyCommand(hCmd);
```

---

## 双向通信协议

消息帧格式（`src/MocapApi/bidirection.h`）：

```c
struct MESSAGE {
    uint16_t beginTag;    // 0xD4DF
    uint16_t subTag;      // 0x004A = JSON，0x434A = 压缩JSON
    uint32_t bytesLength;
    uint8_t  bytes[];     // JSON 内容
    uint16_t endTag;      // 0xE4DF
};
```

---

## 坐标系与渲染适配

预定义配置通过 `IMCPRenderSettings::GetPreDefRenderSettings` 获取：

| 配置 | UpVector | CoordSystem |
|------|----------|-------------|
| Default | Y+ | 右手 |
| UnrealEngine | Z+ | 左手 |
| Unity3D | Y+ | 左手 |

---

## 机器人接口（librobot）

`IMCPRobot` 将人体动捕 Retarget 到机器人骨架：

- 通过 JSON 配置文件定义骨架映射关系
- 支持 32 个关节（`EMCPRobotJointType`）
- 输出：关节角度、ROS JSON 帧
- 基于 Eigen + IK 算法（`src/librobot/`）

---

## 编码规范

- **C++ 标准**：C++17
- **命名空间**：`MocapApi`（接口和实现），`bvh`/`calc`/`alice`/`tracker`（数据解析），`libdu`（网络），`eba`（机器人）
- **接口类**：纯虚类，以 `IMCP` 为前缀
- **实现类**：以 `CMCP` 为前缀（如 `CMCPApplication`）
- **句柄**：`uint64_t` typedef，以 `Handle_t` 结尾
- **错误码**：所有公开函数返回 `EMCPError`，`Error_None = 0` 表示成功
- **线程安全**：`CMCPApplication` 使用 `std::shared_mutex` 保护 Avatar 事件缓存

---

## 单元测试

测试位于 `src/MocapApi/unittest/`，使用 GoogleTest 框架：

```bash
# 运行测试（构建后）
./build/bin/unittest
```

主要测试文件：
- `unittest.cpp` — BVH 解析、关节层级
- `unittest_bidirection.cpp` — 双向通信
- `unittest_grouding_info.cpp` — 接地信息
- `pnl_unittest.cpp` — Pnlab 数据

---

## 常见开发任务

### 新增接口方法

1. 在 `src/MocapApi/MocapApi.h` 对应 `IMCPXxx` 类中添加纯虚函数
2. **更新版本字符串**（递增数字）
3. 在 `src/MocapApi/mcp_xxx.h` 的 Manager 类中声明实现
4. 在 `src/MocapApi/mcp_xxx.cpp` 中实现
5. 重新运行 `build/interface_generator.bat` 更新 C 接口
6. 同步更新 `include/MocapApi.cs`（C# 接口需手动维护）

### 新增事件类型

1. 在 `EMCPEventType` 枚举中添加值
2. 在 `MCPEventData_t` union 中添加对应数据结构
3. 在 `CMCPApplication::pollNextEvent` 相关路径中处理

### 新增命令

1. 在 `EMCPCommand` 枚举中添加
2. 在 `src/MocapApi/command.cpp` 中实现命令编码
3. 在 `bidirection::MessagePort` 中处理响应解码
