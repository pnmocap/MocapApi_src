#pragma once

#include <boost/asio.hpp>
#include "debug.h"
#include <winreg.h>
#include <atlstr.h>
#include <atlconv.h>

struct PreDefineItem {
    int nCoordSystem;
    int nUpVector;
    int nFrontVector;
    int nRotatingDirection;
    int nUnit;
};

template<typename MocapPanel>
class SettingsPanelT
    : public CAxDialogImpl<SettingsPanelT<MocapPanel>>
{

public:
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::m_hWnd;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::GetClientRect;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::GetDC;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::GetDlgItem;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::ScreenToClient;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::GetWindowRect;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::GetParent;
    using CAxDialogImpl<SettingsPanelT<MocapPanel>>::MoveWindow;

    enum {
        IDD = IDD_DIALOG_SETTINGS
    };
    explicit SettingsPanelT(MocapPanel& mocapPanel)
        : CAxDialogImpl<SettingsPanelT<MocapPanel>>()
        , _mocapPanel(mocapPanel)
        , _settingsLayoutItems{
            {IDC_DATA_TYPE_STATIC, IDC_DATA_TYPE_COMBO},
            {IDC_BVH_ROTATION_STATIC, IDC_BVH_ROTATION_COMBO},
            {IDC_BVH_TRANSFORMATION_STATIC, IDC_BVH_TRANSFORMATION_COMBO},
            {IDC_PROTOCOL_STATIC, IDC_PROTOCOL_COMBO},
            {IDC_TCP_SERVER_IP_STATIC, IDC_TCP_SERVER_IPADDRESS},
            {IDC_TCP_SERVER_PORT_STATIC, IDC_TCP_SERVER_PORT_EDIT},
            {IDC_UDP_LOCAL_IP_STATIC, IDC_UDP_LOCAL_IPADDRESS},
            {IDC_UDP_LOCAL_PORT_STATIC, IDC_UDP_LOCAL_PORT_EDIT},
            {IDC_UDP_SERVER_IP_STATIC, IDC_UDP_SERVER_IPADDRESS},
            {IDC_UDP_SERVER_PORT_STATIC, IDC_UDP_SERVER_PORT_EDIT},
        }
        , _renderSettingsLayoutItems{
            {IDC_PRE_DEFINED_STATIC, IDC_PRE_DEFINED_COMBO},
            {IDC_COORD_SYSTEM_STATIC, IDC_COORD_SYSTEM_COMBO},
            {IDC_UP_VECTOR_STATIC, IDC_UP_VECTOR_COMBO},
            {IDC_FRONT_VECTOR_STATIC, IDC_FRONT_VECTOR_COMBO},
            {IDC_ROTATING_DIRECTION_STATIC, IDC_ROTATING_DIRECTION_COMBO},
            {IDC_UNIT_STATIC, IDC_UNIT_COMBO},
        }
        , _disableHandleResize(true)
    {}

    BEGIN_MSG_MAP(SettingsPanelT)
        CHAIN_MSG_MAP_ALT(CAxDialogImpl<SettingsPanelT<MocapPanel>>, dwMsgMapID)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
//        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBackground)
        COMMAND_HANDLER(IDC_DATA_TYPE_COMBO, CBN_SELCHANGE, OnDataTypeComboSelChange)
        COMMAND_HANDLER(IDC_PRE_DEFINED_COMBO, CBN_SELCHANGE, OnPreDefinedComboSelChange)
        COMMAND_HANDLER(IDC_COORD_SYSTEM_COMBO, CBN_SELCHANGE, OnCoordSystemComboSelChange)
        COMMAND_HANDLER(IDC_UP_VECTOR_COMBO, CBN_SELCHANGE, OnUpVectorComboSelChange)
        COMMAND_HANDLER(IDC_FRONT_VECTOR_COMBO, CBN_SELCHANGE, OnFrontVectorComboSelChange)
        COMMAND_HANDLER(IDC_ROTATING_DIRECTION_COMBO, CBN_SELCHANGE, OnRotatingDirectionComboSelChange)
        COMMAND_HANDLER(IDC_UNIT_COMBO, CBN_SELCHANGE, OnUnitComboSelChange)
        COMMAND_HANDLER(IDC_PROTOCOL_COMBO, CBN_SELCHANGE, OnProtocolComboSelChange)
        MESSAGE_HANDLER(WM_SIZE, OnSize)
        MESSAGE_HANDLER(WM_MOVE, OnMove)
    END_MSG_MAP()

    BEGIN_DDX_MAP(SettingsPanelT)
    END_DDX_MAP()

    void initRenderSettings(MocapApi::MCPApplicationHandle_t applicationHandle) 
    {
        MocapApi::MCPRenderSettingsHandle_t mcpRenderSettingHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .renderSettings()
            .CreateRenderSettings(&mcpRenderSettingHandle));    // Brian.Wang todo [06/03/2023] 
        switch (_coordSystem) //coordSystem config
        {
        case ECoordSystem::RightHanded:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetCoordSystem(MocapApi::CoordSystem_RightHanded, mcpRenderSettingHandle));
            break;
        case ECoordSystem::LeftHanded:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetCoordSystem(MocapApi::CoordSystem_LeftHanded, mcpRenderSettingHandle));
            break;
        default:
            ATLASSERT(false);
            break;
        }

        switch (_upVector)
        {
        case EUpVector::XAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_XAxis, 1, mcpRenderSettingHandle));
            break;
        case EUpVector::YAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_YAxis, 1, mcpRenderSettingHandle));
            break;
        case EUpVector::ZAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_ZAxis, 1, mcpRenderSettingHandle));
            break;
        case EUpVector::minusXAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_XAxis, -1, mcpRenderSettingHandle));
            break;
        case EUpVector::minusYAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_YAxis, -1, mcpRenderSettingHandle));
            break;
        case EUpVector::minusZAxis:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUpVector(MocapApi::UpVector_ZAxis, -1, mcpRenderSettingHandle));
            break;
        default:
            ATLASSERT(false);
            break;
        }

        switch (_frontVector)
        {
        case EFrontVector::ParityEven:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetFrontVector(MocapApi::FrontVector_ParityEven, 1, mcpRenderSettingHandle));
            break;
        case EFrontVector::ParityOdd:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetFrontVector(MocapApi::FrontVector_ParityOdd, 1, mcpRenderSettingHandle));
            break;
        case EFrontVector::minusParityOdd:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetFrontVector(MocapApi::FrontVector_ParityOdd, -1, mcpRenderSettingHandle));
            break;
        case EFrontVector::minusParityEven:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetFrontVector(MocapApi::FrontVector_ParityEven, -1, mcpRenderSettingHandle));
            break;
        default:
            ATLASSERT(false);
            break;
        }

        switch (_rotatingDirection)
        {
        case ERotatingDirection::Clockwise:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetRotatingDirection(MocapApi::RotatingDirection_Clockwise, mcpRenderSettingHandle));
            break;
        case ERotatingDirection::CounterClockwise:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetRotatingDirection(MocapApi::RotatingDirection_CounterClockwise, mcpRenderSettingHandle));
            break;
        default:
            ATLASSERT(false);
            break;
        }

        switch (_unit)
        {
        case EUnit::Centimeter:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUnit(MocapApi::Unit_Centimeter, mcpRenderSettingHandle));
            break;
        case EUnit::Meter:
            MCP_VERIFY(MocapApiService::Get()
                .renderSettings()
                .SetUnit(MocapApi::Uint_Meter, mcpRenderSettingHandle));
            break;
        default:
            ATLASSERT(false);
            break;
        }
        MCP_VERIFY(MocapApiService::Get()
            .application()
            .SetApplicationRenderSettings(mcpRenderSettingHandle, applicationHandle));

        MCP_VERIFY(MocapApiService::Get()
            .renderSettings()
            .DestroyRenderSettings(mcpRenderSettingHandle));
    }

    void initSettings(MocapApi::MCPApplicationHandle_t applicationHandle)
    {
        MocapApi::MCPSettingsHandle_t settingsHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .settings()
            .CreateSettings(&settingsHandle));
        switch (_dataType)
        {
        case EDataTye::kBvh:
            setBvhSettings(settingsHandle);
            break;
        case EDataTye::kCalc:
            MocapApiService::Get()
                .settings()
                .SetSettingsCalcData(settingsHandle);
            break;
        default:
            ATLASSERT(false);
            break;
        }
        switch (_protocol)
        {
        case EProtocol::kUdp:
            setUdpSettings(settingsHandle);
            break;
        case EProtocol::kTcp:
            setTcpSettings(settingsHandle);
            break;
        default:
            ATLASSERT(false);
            break;
        }
        MCP_VERIFY(MocapApiService::Get()
            .application()
            .SetApplicationSettings(settingsHandle, applicationHandle));
        MCP_VERIFY(MocapApiService::Get()
            .settings()
            .DestroySettings(settingsHandle));
    }

    void SaveSettingsToRegistry()
    {
        HKEY hKey = nullptr;
        LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, kRegistryPath, 0, nullptr,
            REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr);
        if (result != ERROR_SUCCESS) {
            return;
        }

        // 保存DataType
        DWORD dwValue = static_cast<DWORD>(_dataType);
        RegSetValueExW(hKey, L"DataType", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存Protocol
        dwValue = static_cast<DWORD>(_protocol);
        RegSetValueExW(hKey, L"Protocol", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存BVH Rotation
        dwValue = CComboBox(GetDlgItem(IDC_BVH_ROTATION_COMBO)).GetCurSel();
        RegSetValueExW(hKey, L"BvhRotation", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存BVH Transformation
        dwValue = CComboBox(GetDlgItem(IDC_BVH_TRANSFORMATION_COMBO)).GetCurSel();
        RegSetValueExW(hKey, L"BvhTransformation", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存PreDefined
        dwValue = static_cast<DWORD>(_preDefined);
        RegSetValueExW(hKey, L"PreDefined", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存CoordSystem
        dwValue = static_cast<DWORD>(_coordSystem);
        RegSetValueExW(hKey, L"CoordSystem", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存UpVector
        dwValue = static_cast<DWORD>(_upVector);
        RegSetValueExW(hKey, L"UpVector", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存FrontVector
        dwValue = static_cast<DWORD>(_frontVector);
        RegSetValueExW(hKey, L"FrontVector", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存RotatingDirection
        dwValue = static_cast<DWORD>(_rotatingDirection);
        RegSetValueExW(hKey, L"RotatingDirection", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存Unit
        dwValue = static_cast<DWORD>(_unit);
        RegSetValueExW(hKey, L"Unit", 0, REG_DWORD, (const BYTE*)&dwValue, sizeof(DWORD));

        // 保存TCP Server IP
        DWORD dwIpv4 = 0;
        CIPAddressCtrl(GetDlgItem(IDC_TCP_SERVER_IPADDRESS)).GetAddress(&dwIpv4);
        if (dwIpv4 != 0) {
            boost::asio::ip::address_v4 ipv4(dwIpv4);
            std::string ipStr = ipv4.to_string();
            CStringW wipStr(ipStr.c_str());
            RegSetValueExW(hKey, L"TcpServerIP", 0, REG_SZ, (const BYTE*)wipStr.GetString(), (wipStr.GetLength() + 1) * sizeof(wchar_t));
        }

        // 保存TCP Server Port
        CStringW portStr;
        CEdit(GetDlgItem(IDC_TCP_SERVER_PORT_EDIT)).GetWindowText(portStr);
        if (!portStr.IsEmpty()) {
            RegSetValueExW(hKey, L"TcpServerPort", 0, REG_SZ, (const BYTE*)portStr.GetString(), (portStr.GetLength() + 1) * sizeof(wchar_t));
        }

        // 保存UDP Server IP
        CIPAddressCtrl(GetDlgItem(IDC_UDP_SERVER_IPADDRESS)).GetAddress(&dwIpv4);
        if (dwIpv4 != 0) {
            boost::asio::ip::address_v4 ipv4(dwIpv4);
            std::string ipStr = ipv4.to_string();
            CStringW wipStr(ipStr.c_str());
            RegSetValueExW(hKey, L"UdpServerIP", 0, REG_SZ, (const BYTE*)wipStr.GetString(), (wipStr.GetLength() + 1) * sizeof(wchar_t));
        }

        // 保存UDP Server Port
        portStr.Empty();
        CEdit(GetDlgItem(IDC_UDP_SERVER_PORT_EDIT)).GetWindowText(portStr);
        if (!portStr.IsEmpty()) {
            RegSetValueExW(hKey, L"UdpServerPort", 0, REG_SZ, (const BYTE*)portStr.GetString(), (portStr.GetLength() + 1) * sizeof(wchar_t));
        }

        // 保存UDP Local IP
        CIPAddressCtrl(GetDlgItem(IDC_UDP_LOCAL_IPADDRESS)).GetAddress(&dwIpv4);
        if (dwIpv4 != 0) {
            boost::asio::ip::address_v4 ipv4(dwIpv4);
            std::string ipStr = ipv4.to_string();
            CStringW wipStr(ipStr.c_str());
            RegSetValueExW(hKey, L"UdpLocalIP", 0, REG_SZ, (const BYTE*)wipStr.GetString(), (wipStr.GetLength() + 1) * sizeof(wchar_t));
        }

        // 保存UDP Local Port
        portStr.Empty();
        CEdit(GetDlgItem(IDC_UDP_LOCAL_PORT_EDIT)).GetWindowText(portStr);
        if (!portStr.IsEmpty()) {
            RegSetValueExW(hKey, L"UdpLocalPort", 0, REG_SZ, (const BYTE*)portStr.GetString(), (portStr.GetLength() + 1) * sizeof(wchar_t));
        }

        RegCloseKey(hKey);
    }

private:
    MocapPanel& _mocapPanel;
    enum class EDataTye : UINT {
        kCalc,
        kBvh,
    }_dataType = EDataTye::kBvh;
    enum class EProtocol : UINT {
        kUdp,
        kTcp,
    } _protocol = EProtocol::kUdp;
    enum class EPreDefined : UINT {
        kCustom,
        kDefault,
        kUnrealEngine,
        kUnity3D,
    } _preDefined;
    enum class ECoordSystem : UINT {
        RightHanded,
        LeftHanded,
    } _coordSystem;
    enum class EUpVector : UINT {
        XAxis,
        YAxis,
        ZAxis,
        minusXAxis,
        minusYAxis,
        minusZAxis,
    } _upVector;
    enum class EFrontVector :UINT {
        ParityEven,
        ParityOdd,
        minusParityEven,
        minusParityOdd,
    } _frontVector;
    enum class ERotatingDirection :UINT {
        Clockwise,
        CounterClockwise,
    } _rotatingDirection;
    enum class EUnit :UINT {
        Centimeter,
        Meter,
    } _unit;

    std::unordered_map<PreDefineItem, EPreDefined> _preDefineItems;
    bool _disableHandleResize;

    struct LAYOUT_ITEM
    {
        UINT _id0;
        UINT _id1;
        UINT _h;
        UINT _w;
    };
    std::vector<LAYOUT_ITEM> _settingsLayoutItems;
    std::vector<LAYOUT_ITEM> _renderSettingsLayoutItems;

    void setUdpProtocol()
    {
        showTcpCtrls(false);
        showUdpCtrls(true);
    }

    void setTcpProtocol()
    {
        showTcpCtrls(true);
        showUdpCtrls(false);
    }

    void setCalcPanel() 
    {
        _mocapPanel.switchCalcPanel();
        showBvhCtrls(false);
    }

    void setBvhPanel()
    {
        _mocapPanel.switchBvhPanel();
        showBvhCtrls(true);
    }

    template<typename IDS>
    void showCtrls(const IDS& ids, bool show) 
    {
        std::for_each(ids.begin(), ids.end(),
            [this, show](UINT id) {
                GetDlgItem(id).ShowWindow(show ? SW_SHOW : SW_HIDE);
            });
    }

    void showBvhCtrls(bool show) 
    {
        static const std::array<UINT, 4> kBvhCtrls = {
            IDC_BVH_ROTATION_STATIC,
            IDC_BVH_ROTATION_COMBO,
            IDC_BVH_TRANSFORMATION_STATIC,
            IDC_BVH_TRANSFORMATION_COMBO
        };
        showCtrls(kBvhCtrls, show);
    }

    void showTcpCtrls(bool show) 
    {
        static const std::array<UINT, 4> kTcpCtrls = {
            IDC_TCP_SERVER_IP_STATIC,
            IDC_TCP_SERVER_IPADDRESS,
            IDC_TCP_SERVER_PORT_STATIC,
            IDC_TCP_SERVER_PORT_EDIT,
        };
        showCtrls(kTcpCtrls, show);
    }

    void showUdpCtrls(bool show) 
    {
        static const std::array<UINT, 8> kUdpCtrls = {
            IDC_UDP_LOCAL_IP_STATIC,
            IDC_UDP_LOCAL_IPADDRESS,
            IDC_UDP_LOCAL_PORT_STATIC,
            IDC_UDP_LOCAL_PORT_EDIT,
            IDC_UDP_SERVER_IP_STATIC,
            IDC_UDP_SERVER_IPADDRESS,
            IDC_UDP_SERVER_PORT_STATIC,
            IDC_UDP_SERVER_PORT_EDIT
        };
        showCtrls(kUdpCtrls, show);
    }

    void updateSelectedRenderSettings()
    {
        PreDefineItem preDefineItem = {
            CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).GetCurSel(),
            CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).GetCurSel(),
            CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).GetCurSel(),
            CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).GetCurSel(),
            CComboBox(GetDlgItem(IDC_UNIT_COMBO)).GetCurSel(),
        };
        auto iter = _preDefineItems.find(preDefineItem);
        if (iter != _preDefineItems.end()) {
            CComboBox(GetDlgItem(IDC_PRE_DEFINED_COMBO)).SetCurSel(static_cast<UINT>(iter->second));
        }
        else {
            CComboBox(GetDlgItem(IDC_PRE_DEFINED_COMBO)).SetCurSel(static_cast<UINT>(0));
        }
    }

    void setDefault()
    {
        CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).SetCurSel(3);
        CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UNIT_COMBO)).SetCurSel(1);
    }

    void setUnrealEngine()
    {
        CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).SetCurSel(2);
        CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UNIT_COMBO)).SetCurSel(1);
    }

    void setUnity3D()
    {
        CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).SetCurSel(4);
        CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).SetCurSel(1);
        CComboBox(GetDlgItem(IDC_UNIT_COMBO)).SetCurSel(1);
    }

    void setBvhSettings(MocapApi::MCPSettingsHandle_t settingsHandle)
    {
        MCP_VERIFY(MocapApiService::Get()
            .settings()
            .SetSettingsBvhData(MocapApi::BvhDataType_Binary, settingsHandle));
        switch (CComboBox(GetDlgItem(IDC_BVH_ROTATION_COMBO)).GetCurSel())
        {
        case 0:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_XYZ, settingsHandle));
            break;// XYZ;
        case 1:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_XZY, settingsHandle));
            break;// XZY;
        case 2:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_YXZ, settingsHandle));
            break;// YXZ; 
        case 3:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_YZX, settingsHandle));
            break;// YZX; 
        case 4:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_ZXY, settingsHandle));
            break;// ZXY; 
        case 5:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhRotation(
                    MocapApi::BvhRotation_ZYX, settingsHandle));
            break;// ZYX;
        default:
            ATLASSERT(false);
            break;
        }
        switch (CComboBox(GetDlgItem(IDC_BVH_TRANSFORMATION_COMBO)).GetCurSel())
        {
        case 0:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhTransformation(
                    MocapApi::BvhTransformation_Enable, settingsHandle));
            break;//With Transformation;
        case 1:
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsBvhTransformation(
                    MocapApi::BvhTransformation_Disable, settingsHandle));
            break;//Without Transformation;"
        default:
            ATLASSERT(false);
            break;
        }
    }

    void setUdpSettings(MocapApi::MCPSettingsHandle_t settingsHandle)
    {
        {
            std::string addr;
            UINT port;
            if (GetAddressAndPort(IDC_UDP_LOCAL_IPADDRESS,
                IDC_UDP_LOCAL_PORT_EDIT, addr, port)) {
                MCP_VERIFY(MocapApiService::Get()
                    .settings()
                    .SetSettingsUDP(port, settingsHandle));
                int a = 0xcc;
            }
            else {
                AtlMessageBox(m_hWnd, L"UDP Local IP or Port error!");
            }
        }
        {
            std::string addr;
            UINT port;
            if (GetAddressAndPort(IDC_UDP_SERVER_IPADDRESS,
                IDC_UDP_SERVER_PORT_EDIT, addr, port)) {
                MCP_VERIFY(MocapApiService::Get()
                    .settings()
                    .SetSettingsUDPServer(addr.data(), port, settingsHandle));
                int a = 0xcc;
            }
            else {
                AtlMessageBox(m_hWnd, L"UDP Server IP or Port error!");
            }
        }
    }

    void setTcpSettings(MocapApi::MCPSettingsHandle_t settingsHandle)
    {
        std::string addr;
        UINT port;
        if (GetAddressAndPort(IDC_TCP_SERVER_IPADDRESS,
            IDC_TCP_SERVER_PORT_EDIT, addr, port)) {
            MCP_VERIFY(MocapApiService::Get()
                .settings()
                .SetSettingsTCP(addr.data(), port, settingsHandle));
        }
        else {
            AtlMessageBox(m_hWnd, L"TCP Server IP address or port error!");
        }
    }

    BOOL GetAddressAndPort(int nAddrId, int nPortId,
        std::string& addr, UINT& port)
    {
        DWORD dwIpv4;
        CIPAddressCtrl(GetDlgItem(nAddrId))
            .GetAddress(&dwIpv4);
        CStringW str;
        CEdit(GetDlgItem(nPortId)).GetWindowText(str);
        port = std::stoul(str.GetBuffer());
        if (dwIpv4 != 0 && port != 0) {
            boost::asio::ip::address_v4 ipv4(dwIpv4);
            addr = ipv4.to_string();
            return TRUE;
        }
        else {
            return FALSE;
        }
    }

    void relayout() 
    {
        static const int kGroupVSpace = 5;

        CRect rcSettingsGroup;
        GetDlgItem(IDC_SETTINGS_GROUP).GetWindowRect(rcSettingsGroup);
        ScreenToClient(rcSettingsGroup);
        const int kSettingsWidth = rcSettingsGroup.Width();
        CRect rcClient;
        GetClientRect(rcClient);
        rcSettingsGroup.left = (rcClient.Width() - kSettingsWidth) / 2;
        rcSettingsGroup.right = rcSettingsGroup.left + kSettingsWidth;
        rcSettingsGroup.top = MocapPanel::kControllerPanelConfig.SettingsGroupOffset.y;

        // settings items [3/28/2023 Brian.Wang]
        int offset = MocapPanel::kControllerPanelConfig.TopSpace 
            + rcSettingsGroup.top;
        std::for_each(_settingsLayoutItems.begin(), 
            _settingsLayoutItems.end(),
            [this, &offset, &rcSettingsGroup](const LAYOUT_ITEM & item) {
                if (isItemVisible(item)) {
                    CRect rc;
                    rc.top = offset;
                    rc.bottom = rc.top + item._h;
                    rc.left = rcSettingsGroup.left
                        + MocapPanel::kControllerPanelConfig.LeftSpace;
                    rc.right = rcSettingsGroup.right 
                        - MocapPanel::kControllerPanelConfig.RightSpace;
                    moveItem(item, rc);
                    offset += item._h;
                    offset += MocapPanel::kControllerPanelConfig.VSpace;
                }
            });
        offset += MocapPanel::kControllerPanelConfig.BottomSpace;
        // settings group [3/28/2023 Brian.Wang]
        rcSettingsGroup.bottom = offset;
        GetDlgItem(IDC_SETTINGS_GROUP).MoveWindow(rcSettingsGroup);

        // render settings [3/28/2023 Brian.Wang]
        CRect rcRenderSettingsGroup;
        rcRenderSettingsGroup.left = (rcClient.Width() - kSettingsWidth) / 2;
        rcRenderSettingsGroup.right = rcRenderSettingsGroup.left + kSettingsWidth;
        rcRenderSettingsGroup.top = rcSettingsGroup.bottom + kGroupVSpace;
        
        // render settings items [3/28/2023 Brian.Wang]
        int renderItemOffset = rcRenderSettingsGroup.top 
            + MocapPanel::kControllerPanelConfig.TopSpace;
        std::for_each(_renderSettingsLayoutItems.begin(), 
            _renderSettingsLayoutItems.end(), 
            [this, &renderItemOffset, &rcRenderSettingsGroup](const LAYOUT_ITEM& item) {
                CRect rc;
                rc.top = renderItemOffset;
                rc.bottom = rc.top + item._h;
                rc.left = rcRenderSettingsGroup.left
                    + MocapPanel::kControllerPanelConfig.LeftSpace;
                rc.right = rcRenderSettingsGroup.right -
                    MocapPanel::kControllerPanelConfig.RightSpace;
                moveItem(item, rc);
                renderItemOffset += item._h;
                renderItemOffset += MocapPanel::kControllerPanelConfig.VSpace;
            });
        renderItemOffset += MocapPanel::kControllerPanelConfig.BottomSpace;
        // render setting group [3/28/2023 Brian.Wang]
        rcRenderSettingsGroup.bottom = renderItemOffset;
        GetDlgItem(IDC_RENDER_SETTINGS_GROUP).MoveWindow(rcRenderSettingsGroup);

        _disableHandleResize = false;
        CRect rcWin;
        GetWindowRect(rcWin);
        rcWin.bottom = rcWin.top + rcRenderSettingsGroup.bottom;
        GetParent().ScreenToClient(rcWin);
        MoveWindow(rcWin, TRUE);
        _mocapPanel.resizeEventPanel();
        _disableHandleResize = true;
    }

    static const int kHSpace = 2;

    void moveItem(const LAYOUT_ITEM& item, const CRect& rc) 
    {
        static const float kLabelScale = 0.41f;
        static const UINT kLabelHeight = 15;
        CRect rc0, rc1;
        rc0.left = rc.left;
        rc0.top = rc.top + (rc.Height() - kLabelHeight) / 2;
        rc0.right = rc0.left + (rc.Width()- kHSpace) *0.41f;
        rc0.bottom = rc0.top + kLabelHeight;

        rc1.left = rc0.right + kHSpace;
        rc1.top = rc.top;
        rc1.right = rc1.left + rc.Width() - kHSpace - rc0.Width();
        rc1.bottom = rc.bottom;
        GetDlgItem(item._id0).MoveWindow(rc0, FALSE);
        GetDlgItem(item._id1).MoveWindow(rc1, FALSE);
    }

    void initLayout(std::vector<LAYOUT_ITEM>& items) 
    {
        std::for_each(items.begin(), items.end(), 
            [this](LAYOUT_ITEM & item) {
                CRect rc0, rc1;
                GetDlgItem(item._id0).GetWindowRect(rc0);
                GetDlgItem(item._id1).GetWindowRect(rc1);
                item._h = (std::max)(rc0.Height(), rc1.Height());
                item._w = rc0.Width() + rc1.Width() + kHSpace;
                ATLASSERT(GetDlgItem(item._id0).GetParent() == m_hWnd);
                ATLASSERT(GetDlgItem(item._id1).GetParent() == m_hWnd);
            });
    }

    bool isItemVisible(const LAYOUT_ITEM& item)
    {
        return isVisible(item._id0) && isVisible(item._id1);
    }

    bool isVisible(UINT id) 
    {
        return (GetDlgItem(id).GetWindowLong(GWL_STYLE) & WS_VISIBLE) == WS_VISIBLE;
    }

    static constexpr const wchar_t* kRegistryPath = L"SOFTWARE\\noitom\\MocapApiWTL";

    void LoadSettingsFromRegistry()
    {
        HKEY hKey = nullptr;
        LONG result = RegOpenKeyExW(HKEY_CURRENT_USER, kRegistryPath, 0, KEY_READ, &hKey);
        if (result != ERROR_SUCCESS) {
            // 注册表不存在，使用默认值
            return;
        }

        // 读取DataType
        DWORD dwType = REG_DWORD;
        DWORD dwValue = 0;
        DWORD dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"DataType", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            if (dwValue == 0) {
                _dataType = EDataTye::kCalc;
            } else {
                _dataType = EDataTye::kBvh;
            }
        }

        // 读取Protocol
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"Protocol", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            if (dwValue == 0) {
                _protocol = EProtocol::kUdp;
            } else {
                _protocol = EProtocol::kTcp;
            }
        }

        // 读取BVH Rotation
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"BvhRotation", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            CComboBox(GetDlgItem(IDC_BVH_ROTATION_COMBO)).SetCurSel(dwValue);
        }

        // 读取BVH Transformation
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"BvhTransformation", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            CComboBox(GetDlgItem(IDC_BVH_TRANSFORMATION_COMBO)).SetCurSel(dwValue);
        }

        // 读取PreDefined
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"PreDefined", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _preDefined = static_cast<EPreDefined>(dwValue);
            CComboBox(GetDlgItem(IDC_PRE_DEFINED_COMBO)).SetCurSel(dwValue);
        }

        // 读取CoordSystem
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"CoordSystem", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _coordSystem = static_cast<ECoordSystem>(dwValue);
            CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).SetCurSel(dwValue);
        }

        // 读取UpVector
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"UpVector", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _upVector = static_cast<EUpVector>(dwValue);
            CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).SetCurSel(dwValue);
        }

        // 读取FrontVector
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"FrontVector", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _frontVector = static_cast<EFrontVector>(dwValue);
            CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).SetCurSel(dwValue);
        }

        // 读取RotatingDirection
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"RotatingDirection", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _rotatingDirection = static_cast<ERotatingDirection>(dwValue);
            CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).SetCurSel(dwValue);
        }

        // 读取Unit
        dwValue = 0;
        dwSize = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"Unit", nullptr, &dwType, (LPBYTE)&dwValue, &dwSize) == ERROR_SUCCESS) {
            _unit = static_cast<EUnit>(dwValue);
            CComboBox(GetDlgItem(IDC_UNIT_COMBO)).SetCurSel(dwValue);
        }

        // 读取TCP Server IP
        wchar_t szValue[256] = {0};
        DWORD dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"TcpServerIP", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            try {
                USES_CONVERSION;
                auto ip = boost::asio::ip::address_v4::from_string(W2A(szValue));
                CIPAddressCtrl(GetDlgItem(IDC_TCP_SERVER_IPADDRESS)).SetAddress(ip.to_uint());
            } catch (...) {
                // 忽略无效IP地址
            }
        }

        // 读取TCP Server Port
        dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"TcpServerPort", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            CEdit(GetDlgItem(IDC_TCP_SERVER_PORT_EDIT)).SetWindowText(szValue);
        }

        // 读取UDP Server IP
        dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"UdpServerIP", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            try {
                USES_CONVERSION;
                auto ip = boost::asio::ip::address_v4::from_string(W2A(szValue));
                CIPAddressCtrl(GetDlgItem(IDC_UDP_SERVER_IPADDRESS)).SetAddress(ip.to_uint());
            } catch (...) {
                // 忽略无效IP地址
            }
        }

        // 读取UDP Server Port
        dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"UdpServerPort", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            CEdit(GetDlgItem(IDC_UDP_SERVER_PORT_EDIT)).SetWindowText(szValue);
        }

        // 读取UDP Local IP
        dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"UdpLocalIP", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            try {
                USES_CONVERSION;
                auto ip = boost::asio::ip::address_v4::from_string(W2A(szValue));
                CIPAddressCtrl(GetDlgItem(IDC_UDP_LOCAL_IPADDRESS)).SetAddress(ip.to_uint());
            } catch (...) {
                // 忽略无效IP地址
            }
        }

        // 读取UDP Local Port
        dwValueSize = sizeof(szValue);
        dwType = REG_SZ;
        if (RegQueryValueExW(hKey, L"UdpLocalPort", nullptr, &dwType, (LPBYTE)szValue, &dwValueSize) == ERROR_SUCCESS) {
            CEdit(GetDlgItem(IDC_UDP_LOCAL_PORT_EDIT)).SetWindowText(szValue);
        }

        RegCloseKey(hKey);
    }

private:
    LRESULT OnInitDialog(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {
        bHandled = true;
        initLayout(_settingsLayoutItems);
        initLayout(_renderSettingsLayoutItems);

        // 从注册表加载设置（在设置默认值之前）
        LoadSettingsFromRegistry();

        switch (_dataType)
        {
        case EDataTye::kBvh:
            CComboBox(GetDlgItem(IDC_DATA_TYPE_COMBO)).SetCurSel(1);
            setBvhPanel();
            break;
        case EDataTye::kCalc:
            CComboBox(GetDlgItem(IDC_DATA_TYPE_COMBO)).SetCurSel(0);
            setCalcPanel();
            break;
        default:
            // Brian.Wang todo [28/03/2023] 
            ATLASSERT(false);
            break;
        }
        switch (_protocol)
        {
        case EProtocol::kUdp:
            CComboBox(GetDlgItem(IDC_PROTOCOL_COMBO)).SetCurSel(0);
            setUdpProtocol();
            break;
        case EProtocol::kTcp:
            CComboBox(GetDlgItem(IDC_PROTOCOL_COMBO)).SetCurSel(1);
            setTcpProtocol();
            break;
        default:
            // Brian.Wang todo [28/03/2023] 
            ATLASSERT(false);
            break;
        }
        relayout();

        // 只有在从注册表加载失败时才使用默认值
        // LoadSettingsFromRegistry已经设置了从注册表读取的值
        // 这里设置其他默认值（仅在注册表中不存在时）
        if (CComboBox(GetDlgItem(IDC_BVH_ROTATION_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_BVH_ROTATION_COMBO)).SetCurSel(2);
        }
        if (CComboBox(GetDlgItem(IDC_BVH_TRANSFORMATION_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_BVH_TRANSFORMATION_COMBO)).SetCurSel(0);
        }

        if (CComboBox(GetDlgItem(IDC_PRE_DEFINED_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_PRE_DEFINED_COMBO)).SetCurSel(1);
            _preDefined = EPreDefined::kDefault;
        }
        if (CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_COORD_SYSTEM_COMBO)).SetCurSel(0);
            _coordSystem = ECoordSystem::RightHanded;
        }
        if (CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_UP_VECTOR_COMBO)).SetCurSel(1);
            _upVector = EUpVector::YAxis;
        }
        if (CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_FRONT_VECTOR_COMBO)).SetCurSel(0);
            _frontVector = EFrontVector::ParityEven;
        }
        if (CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_ROTATING_DIRECTION_COMBO)).SetCurSel(1);
            _rotatingDirection = ERotatingDirection::CounterClockwise;
        }
        if (CComboBox(GetDlgItem(IDC_UNIT_COMBO)).GetCurSel() == CB_ERR) {
            CComboBox(GetDlgItem(IDC_UNIT_COMBO)).SetCurSel(0);
            _unit = EUnit::Centimeter;
        }
        return 0;
    }
    LRESULT OnDataTypeComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel()) {
        case 0:
            if (_dataType != EDataTye::kCalc) {
                _dataType = EDataTye::kCalc;
                setCalcPanel();
                relayout();
            }   break;
        case 1:
            if (_dataType != EDataTye::kBvh) {
                _dataType = EDataTye::kBvh;
                setBvhPanel();
                relayout();
            }   break;
            break;
        default:
            ATLASSERT(FALSE);
            break;
        }
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnProtocolComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel()) {
        case 0:
            if (_protocol != EProtocol::kUdp) {
                _protocol = EProtocol::kUdp;
                setUdpProtocol();
                relayout();
            }   break;
        case 1:
            if (_protocol != EProtocol::kTcp) {
                _protocol = EProtocol::kTcp;
                setTcpProtocol();
                relayout();
            }   break;
        default:
            ATLASSERT(FALSE);
            break;
        }
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnUpVectorComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel())
        {
        case 0:
            if (_upVector != EUpVector::XAxis)
                _upVector = EUpVector::XAxis;
            break;
        case 1:
            if (_upVector != EUpVector::YAxis)
                _upVector = EUpVector::YAxis;
            break;
        case 2:
            if (_upVector != EUpVector::YAxis)
                _upVector = EUpVector::ZAxis;
            break;
        case 3:
            if (_upVector != EUpVector::minusXAxis)
                _upVector = EUpVector::minusXAxis;
            break;
        case 4:
            if (_upVector != EUpVector::minusYAxis)
                _upVector = EUpVector::minusYAxis;
            break;
        case 5:
            if (_upVector != EUpVector::minusZAxis)
                _upVector = EUpVector::minusZAxis;
            break;

        default:
            ATLASSERT(false);
            break;
        }
        updateSelectedRenderSettings();
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnPreDefinedComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        ATLTRACE("%d\n", cmb.GetCurSel());
        switch (cmb.GetCurSel()) {
        case 0:
            if (_preDefined != EPreDefined::kCustom) {
                _preDefined = EPreDefined::kCustom;
                cmb.SetCurSel(static_cast<UINT>(_preDefined));
            }   break;
        case 1:
            if (_preDefined != EPreDefined::kDefault) {
                _preDefined = EPreDefined::kDefault;
                setDefault();
            }   break;
        case 2:
            if (_preDefined != EPreDefined::kUnrealEngine) {
                _preDefined = EPreDefined::kUnrealEngine;
                setUnrealEngine();
            }   break;
        case 3:
            if (_preDefined != EPreDefined::kUnity3D) {
                _preDefined = EPreDefined::kUnity3D;
                setUnity3D();

            }   break;
        default:
            ATLASSERT(FALSE);
            break;
        }
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnCoordSystemComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel())
        {
        case 0:
            if (_coordSystem != ECoordSystem::RightHanded)
                _coordSystem = ECoordSystem::RightHanded;
            break;
        case 1:
            if (_coordSystem != ECoordSystem::LeftHanded)
                _coordSystem = ECoordSystem::LeftHanded;
            break;
        default:
            ATLASSERT(false);
            break;
        }
        updateSelectedRenderSettings();
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnFrontVectorComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel())
        {
        case 0:
            if (_frontVector != EFrontVector::ParityEven)
                _frontVector = EFrontVector::ParityEven;
            break;
        case 1:
            if (_frontVector != EFrontVector::ParityOdd)
                _frontVector = EFrontVector::ParityOdd;
            break;
        case 2:
            if (_frontVector != EFrontVector::minusParityEven)
                _frontVector = EFrontVector::minusParityEven;
            break;
        case 3:
            if (_frontVector != EFrontVector::minusParityOdd)
                _frontVector = EFrontVector::minusParityOdd;
            break;
        default:
            ATLASSERT(false);
            break;
        }
        updateSelectedRenderSettings();
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnRotatingDirectionComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel())
        {
        case 0:
            if (_rotatingDirection != ERotatingDirection::Clockwise)
                _rotatingDirection = ERotatingDirection::Clockwise;
            break;
        case 1:
            if (_rotatingDirection != ERotatingDirection::CounterClockwise)
                _rotatingDirection = ERotatingDirection::CounterClockwise;
            break;
        default:
            ATLASSERT(false);
            break;
        }
        updateSelectedRenderSettings();
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnUnitComboSelChange(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        CComboBox cmb(hWnd);
        switch (cmb.GetCurSel())
        {
        case 0:
            if (_unit != EUnit::Centimeter)
                _unit = EUnit::Centimeter;
            break;
        case 1:
            if (_unit != EUnit::Meter)
                _unit = EUnit::Meter;
            break;
        default:
            ATLASSERT(false);
            break;
        }
        updateSelectedRenderSettings();
        bHandled = TRUE;
        return 1;
    }
    LRESULT OnEraseBackground(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {
        CDC dc(GetDC());
        CBrush brush;
        brush.CreateSolidBrush(RGB(255, 0, 0));
        CRect rc;
        GetClientRect(rc);
        dc.FillRect(rc, brush);
        brush.DeleteObject();
        ;
        return 1;
    }

    LRESULT OnSize(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {
        if (_disableHandleResize) {
            relayout();
        }
        bHandled = TRUE;
        return 0;
    }

    LRESULT OnMove(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {
        bHandled = TRUE;
        return 0;
    }
};