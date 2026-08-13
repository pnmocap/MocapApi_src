# MocapApi

MocapApi 是诺亦腾（Noitom）的动作捕捉数据接收 SDK，也是下一代
NeuronDataReader（NDR）。它通过 UDP/TCP 接收 Axis Studio、PnLab 等软件外发的
动作捕捉数据，并以统一的 C++、C 和 C# 接口提供角色、骨骼、刚体、传感器、
追踪器及光学标记点数据。

当前源码版本：`v0.0.62`。

## 主要能力

- 接收 BVH、Calc、Tracker、Alice 等协议数据。
- 支持 UDP、TCP、单向数据接收和双向命令通信。
- 支持 Poll 和回调两种事件消费模式。
- 支持坐标系转换以及 Unity3D、Unreal Engine 预定义渲染配置。
- 提供 C++、C、C# 接口和基于句柄的跨语言 ABI。
- 支持 Windows、Linux、macOS/iOS、Android 等目标平台。
- 提供人体动作到机器人骨架的 Retarget 和逆运动学能力。

## 架构

```text
Axis Studio / PnLab
        |
        | UDP / TCP
        v
CMCPApplication + Socket/libdu
        |
        +-- BVH Parser --------+
        +-- Calc Parser -------+
        +-- Tracker Parser ----+--> Avatar / Joint / RigidBody / Sensor /
        +-- Alice Parser ------+    Tracker / Marker / PWR / Robot
        +-- MessagePort -------+
        |
        v
PackageCache + MCPEvent_t
        |
        +-- PollApplicationNextEvent()
        +-- RegisterEventHandler()
        |
        v
C++ API / generated C API / C# PInvoke / Unity / Unreal
```

### 分层说明

| 层次 | 主要职责 | 关键代码 |
| --- | --- | --- |
| 公开接口层 | 定义接口、句柄、错误码、事件和数据结构 | `include/MocapApi.h` |
| 接口实现层 | 创建应用、设置连接参数、管理生命周期 | `src/MocapApi/mcp_*.{h,cpp}` |
| 网络层 | 封装 UDP/TCP 和异步 I/O | `src/MocapApi/socket.*`、`src/libdu/` |
| 协议层 | 识别并解析 BVH、Calc、Tracker、Alice 和双向消息 | `bvh_application.*`、`calc_package.*`、`alice_package.*`、`bidirection.*` |
| 数据模型层 | 用句柄组织角色、关节、刚体、传感器等对象 | `mcp_avatar.*`、`mcp_joint.*` 等 |
| 事件层 | 缓存数据帧并通过轮询或回调通知调用方 | `package_cache.*`、`event_poller.h` |
| 语言适配层 | 从 C++ 接口生成 C API，并提供 C# P/Invoke 接口 | `build/interface_generator.py`、`include/MocapCApi.h`、`include/MocapApi.cs` |

## 工作原理

1. 调用方通过 `MCPGetGenericInterface` 和接口版本字符串取得无状态接口对象。
2. 接口的 `Manager` 单例创建业务对象，并返回 `uint64_t` 句柄。
3. `IMCPApplication` 根据 `IMCPSettings` 打开 UDP 或 TCP 连接。
4. 网络线程按包头识别协议，并交给对应 Parser 解码。
5. Parser 将数据转换成 Avatar、Joint、Tracker 等内部对象，必要时缓存完整帧。
6. SDK 生成 `MCPEvent_t`，调用方通过 Poll 或回调读取更新。
7. 双向命令由 `MessagePort` 编解码，执行状态通过 CommandReply 事件返回。

典型接口使用方式：

```cpp
MocapApi::IMCPApplication* application = nullptr;
MocapApi::EMCPError error = MocapApi::MCPGetGenericInterface(
    MocapApi::IMCPApplication_Version,
    reinterpret_cast<void**>(&application));
```

## 架构原则

- **接口与对象分离**：接口对象无状态，业务对象由句柄定位，便于维护稳定的 C ABI。
- **版本化接口**：每个 `IMCP*` 接口都有独立版本字符串；修改公开接口时必须递增版本。
- **Manager 统一管理**：每类对象由 `Manager` 单例负责创建、销毁和句柄查找。
- **解析器隔离**：不同协议使用独立 Parser，共享统一的数据对象和事件出口。
- **事件驱动**：网络接收与业务消费解耦，同时支持轮询和回调。
- **跨平台抽象**：网络 I/O 基于 libuv/libdu，平台差异集中在构建和少量适配代码中。
- **线程安全**：事件派发、错误状态和帧缓存分别使用互斥量或读写锁保护。
- **生成式语言绑定**：C API 由 C++ 接口生成，减少多语言接口不一致。

## 技术栈

| 类别 | 技术 |
| --- | --- |
| 核心语言 | C++17、C、C# |
| 构建系统 | CMake 3.14+、Visual Studio/Xcode/Ninja/Make |
| 异步网络 | libuv 1.34.0、libdu |
| 基础库 | Boost 1.81.0、Eigen 3.3.7 |
| 数据格式 | nlohmann/json、RapidJSON、protobuf 3.11.2 |
| 数学与图形 | GLM、Eigen |
| 日志 | spdlog 1.5.0 |
| 测试 | GoogleTest 1.10.0 |
| 接口生成 | Python 3.9、clang Python binding、libclang/LLVM |

## 目录结构

```text
include/                公开的 C++、C、C# 接口
src/MocapApi/           SDK 核心实现和协议解析
src/libdu/              基于 libuv 的网络封装
src/librobot/           机器人 Retarget 和逆运动学
samples/                示例程序
doc/user/               用户文档
doc/dev/                协议和开发文档
third_part/             随仓库提供的第三方依赖
cmake/                  第三方库和工具链 CMake 模块
build/                  接口生成及各平台构建脚本
```

## 获取完整代码

仓库位于公司内网，需要接入公司网络并具有仓库读取权限：

```powershell
git clone --recursive http://platgit.ng.noitom.com.cn/scm/mocapapi/mocapapi.git
Set-Location mocapapi
```

如果代码已经克隆，执行以下命令补齐或更新子模块：

```powershell
git submodule update --init --recursive
```

`third_part/json` 和 `third_part/glm` 是 Git submodule。Boost 和 Eigen 不在这些
子模块中，需要按下文所示放到 `DEVLIBS`。

## Windows 编译环境

推荐使用 Windows x64。现有 Windows 构建脚本使用 Visual Studio 2022。

### 1. 安装工具

- Git
- CMake 3.14 或更高版本
- Visual Studio 2022，并安装“使用 C++ 的桌面开发”和 Windows SDK
- Python 3.9
- LLVM 14，确保安装目录中存在 `bin\libclang.dll`

确认工具可用：

```powershell
git --version
cmake --version
py -3.9 --version
```

### 2. 准备外部依赖

准备如下目录：

```text
C:\develop\dev_libs\
├── boost_1_81_0\
└── eigen3.3.7\
```

设置当前 PowerShell 会话的环境变量：

```powershell
$env:DEVLIBS = 'C:\develop\dev_libs'
$env:DEVTOOLS = 'C:\develop\dev_tools'  # 可选，供额外 CMake 模块使用
$env:LLVM_BIN_DIR = 'C:\Program Files\LLVM\bin'
```

也可以将这些变量配置为用户或系统环境变量。Boost 的 Windows 预编译库目录应与
项目使用的 `vc141_mt\lib` 布局兼容。

### 3. 准备接口生成环境

Windows CMake 配置固定使用仓库根目录下的 `.venv`：

```powershell
py -3.9 -m venv .venv
.\.venv\Scripts\python.exe -m pip install --upgrade pip
.\.venv\Scripts\python.exe -m pip install clang==14.0
```

CMake 在需要时自动运行 `build/interface_generator.py`，生成构建目录中的
`MocapCApi.cpp`，通常不需要手动执行 `build/interface_generator.bat`。

## Windows 编译

### 编译动态库

首次构建建议关闭单元测试，只构建 SDK：

```powershell
cmake -S . -B build-vs2022 `
  -G "Visual Studio 17 2022" -A x64 `
  -DBUILD_SHARED=ON `
  -DBUILD_STATIC=OFF `
  -DBUILD_UNITTEST=OFF

cmake --build build-vs2022 --config Release --target MocapApi
```

主要产物：

```text
build-vs2022\bin\MocapApi.dll
build-vs2022\lib\MocapApi.lib
```

Debug 构建将 `Release` 改为 `Debug`，产物名带 `D` 后缀。

### 编译静态库

```powershell
cmake -S . -B build-static `
  -G "Visual Studio 17 2022" -A x64 `
  -DBUILD_SHARED=OFF `
  -DBUILD_STATIC=ON `
  -DBUILD_UNITTEST=OFF

cmake --build build-static --config Release --target MocapApi_s
```

### 编译并运行单元测试

```powershell
cmake -S . -B build-tests `
  -G "Visual Studio 17 2022" -A x64 `
  -DBUILD_SHARED=ON `
  -DBUILD_STATIC=ON `
  -DBUILD_UNITTEST=ON

cmake --build build-tests --config Release `
  --target unittest internal_unittest libdu_unittest

.\build-tests\bin\unittest.exe
.\build-tests\bin\internal_unittest.exe
.\build-tests\bin\libdu_unittest.exe
```

### 使用仓库脚本

`build\win_build.bat` 会清理 `win32_build`，构建 Release 动态库和 WTL 示例，
并将产物复制到指定发布目录。普通开发优先使用上面的显式 CMake 命令。

`build\build.bat` 是发布脚本，会递增 `src\MocapApi\Version` 中的版本号并同时
触发 Windows/Android 打包，不应作为日常编译入口。

## CMake 选项

| 选项 | 默认值 | 说明 |
| --- | --- | --- |
| `BUILD_SHARED` | `ON` | 构建动态库 `MocapApi` |
| `BUILD_STATIC` | `OFF` | 构建静态库 `MocapApi_s` |
| `BUILD_UNITTEST` | `ON` | 构建 GoogleTest 测试 |

## 其他平台

仓库提供了以下脚本，可作为平台构建入口或配置模板：

| 平台 | 脚本 | 前置条件与注意事项 |
| --- | --- | --- |
| Linux x64/AArch64 | `build/linux_build.sh` | 需要 GCC/Clang、CMake、Python/libclang 和 `DEVLIBS`；脚本含开发机路径，使用前需调整 |
| Android | `build/android_build.bat` | 需要 Android SDK、NDK `22.1.7171670`、CMake `3.18.1` 和 Ninja；检查并修改本机 SDK 路径 |
| iOS | `build/ios_build.sh` | 需要 macOS、Xcode 和 ios-cmake；脚本中的签名身份及 Team ID 必须替换 |
| macOS 接口生成 | `build/interface_generator.sh` | 需要 Python clang binding，并正确设置 libclang 路径 |

这些脚本包含历史开发环境的绝对路径或签名配置，不能直接视为通用 CI 脚本。

## 公开接口与文档

- C++ 接口：`include/MocapApi.h`
- C 接口：`include/MocapCApi.h`
- C# 接口：`include/MocapApi.cs`
- [中文用户文档](doc/user/MocapApi_zh.md)
- [双向通信方案](doc/dev/MocapApi双向通信方案.md)

修改公开接口时，应同步递增对应的 `IMCP*_Version`，重新生成 C 接口，并检查
C# 接口是否需要同步更新。自动生成的 `include/MocapCApi.h` 和
`MocapCApi.cpp` 不应手动编辑。
