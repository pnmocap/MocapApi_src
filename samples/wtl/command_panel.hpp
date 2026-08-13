#pragma once

#include <atlddx.h>
#include <atlstr.h>
#include "w_a_conv.h"
#include <coroutine>
#include <shlobj.h>

template<typename MocapPanel>
class CommandPanelT 
    : public CAxDialogImpl<CommandPanelT<MocapPanel>>
    , public CWinDataExchange<CommandPanelT<MocapPanel>>
{
    enum EAwait
    {
        kNoneOperation,
        kCalibratationMotionMessage,
        kSendCalibratationCommand,
    };
public:
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::m_hWnd;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::GetClientRect;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::GetDC;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::GetDlgItem;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::ScreenToClient;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::GetWindowRect;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::GetParent;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::MoveWindow;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::EnableWindow;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::Invalidate;
    using CAxDialogImpl<CommandPanelT<MocapPanel>>::MessageBox;
    using CWinDataExchange<CommandPanelT<MocapPanel>>::DDX_Check;
    using CWinDataExchange<CommandPanelT<MocapPanel>>::DDX_Text;
    using CWinDataExchange<CommandPanelT<MocapPanel>>::DDX_Int;

    enum {
        IDD = IDD_DIALOG_COMMAND
    };
    explicit CommandPanelT(MocapPanel& mocapPanel) 
        : CAxDialogImpl<CommandPanelT<MocapPanel>>()
        , _mocapPanel(mocapPanel)
        , _items({
            {IDC_COMMAND_TAG_STATIC,IDC_COMMAND_TAG_COMBO},
            {IDC_AVATAR_NAME_RADIO,IDC_DEVICE_RADIO_RADIO},
            {IDC_STATIC_DEVICE_RADIO, IDC_EDIT_DEVICE_RADIO},
            {IDC_STATIC_CHARACTER_NAME, IDC_EDIT_CHARACTER_NAME},
            {IDC_STATIC_STOP_CAPTURE_EXTRA, IDC_COMBO_STOP_CAPTURE_EXTRA},
            {IDC_STATIC_RECORD_TAKE_NAME,IDC_EDIT_RECORD_TAKE_NAME},
            {IDC_CHECK_MANUAL, IDC_CHECK_CANCEL },
            {IDC_CHECK_AUTO_RECALCULATE, IDC_CHECK_AUTO_EXPORT_BVH},
            {IDC_STATIC_BVH_EXPORT_PATH, IDC_EDIT_BVH_EXPORT_PATH},
            {0, IDC_BUTTON_BROWSE_BVH_PATH} })
        , _deviceRadio(2471)
        , _enableDeviceRadio(TRUE)
        , _enableCharacterName(FALSE)
        , _pendingCommand(0) 
    {}

    BEGIN_MSG_MAP(CommandPanelT)
        CHAIN_MSG_MAP_ALT(CAxDialogImpl<CommandPanelT<MocapPanel>>, dwMsgMapID)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        COMMAND_ID_HANDLER(IDC_SEND_BUTTON, OnSendCommand)
        COMMAND_HANDLER(IDC_COMMAND_TAG_COMBO, CBN_SELCHANGE, OnCommandTagComboSelChange)
        COMMAND_ID_HANDLER(IDC_AVATAR_NAME_RADIO, OnDeviceOrAvatar)
        COMMAND_ID_HANDLER(IDC_DEVICE_RADIO_RADIO, OnDeviceOrAvatar)
        COMMAND_ID_HANDLER(IDC_BUTTON_BROWSE_BVH_PATH, OnBrowseBvhPath)
        MESSAGE_HANDLER(WM_SIZE, OnSize)

    END_MSG_MAP()

    BEGIN_DDX_MAP(CommandPanelT)
        DDX_UINT_RANGE(IDC_EDIT_DEVICE_RADIO, _deviceRadio, 2400u, 2500u)
        DDX_CHECK(IDC_AVATAR_NAME_RADIO, _enableCharacterName)
        DDX_CHECK(IDC_DEVICE_RADIO_RADIO, _enableDeviceRadio)
        DDX_TEXT_LEN(IDC_EDIT_CHARACTER_NAME, _characterName, sizeof(_characterName)/sizeof(_characterName[0]))
        DDX_TEXT_LEN(IDC_EDIT_RECORD_TAKE_NAME, _takeName, sizeof(_takeName) / sizeof(_takeName[0]))
        DDX_CHECK(IDC_CHECK_AUTO_RECALCULATE, _autoRecalculate)
        DDX_CHECK(IDC_CHECK_AUTO_EXPORT_BVH, _autoExportBvh)
        DDX_TEXT_LEN(IDC_EDIT_BVH_EXPORT_PATH, _bvhExportPath, sizeof(_bvhExportPath) / sizeof(_bvhExportPath[0]))
    END_DDX_MAP()

    void appendEvent(LPCWSTR command,
        const MocapApi::MCPEvent_CommandRespond_t& commandRespond) 
    {
        std::wostringstream wostrstrm;
        switch (commandRespond._replay) {
        case MocapApi::MCPReplay_Response:
            wostrstrm << "Server recv \'" << command << "\' and will execute it shortly.";
            break;
        case MocapApi::MCPReplay_Result: {
          wostrstrm << "The server has completed the execution of the \'"
                    << command << "\' command:" << std::endl;
          uint32_t retCode = 0;
          MocapApiService::Get().commandInterface().GetCommandResultCode(
              &retCode, commandRespond._commandHandle);
          const char* szMessage = nullptr;
          MocapApiService::Get().commandInterface().GetCommandResultMessage(
              &szMessage, commandRespond._commandHandle);
          wostrstrm << "\t(" << retCode << ") \"" << szMessage << "\"";
        }
            break;
        case MocapApi::MCPReplay_Running:
            wostrstrm << "The server is currently executing the \'" << command << "\' command.";
            break;
        default:
            // Brian.Wang todo [24/10/2023] 
            ATLASSERT(false);
            break;
        }
        _mocapPanel.appendEvent(wostrstrm.str().data());
    }

    void handleCommandRespond(const MocapApi::MCPEvent_CommandRespond_t& commandRespond)
    {
        ATLASSERT(nullptr != _pendingTask);
        auto& promise = _pendingTask->_coroutine_handle.promise();
        if (promise._operation == kCalibratationMotionMessage) {
            _pendingTask->resumeByCommandRespond(commandRespond);
        }
        else {
            appendEvent(L"Unhandled ", commandRespond);
        }
    }

private:
    MocapPanel& _mocapPanel;
    UINT _deviceRadio;
    BOOL _enableDeviceRadio;
    BOOL _enableCharacterName;
    wchar_t _characterName[128] = {0};
    wchar_t _takeName[256] = {0};
    BOOL _autoRecalculate = FALSE;
    BOOL _autoExportBvh = FALSE;
    wchar_t _bvhExportPath[512] = {0};
    MocapApi::MCPCommandHandle_t _pendingCommand;
    

    struct Task 
    {
        struct promise_type;
        using coroutine_handle = std::coroutine_handle<promise_type>;

        Task(coroutine_handle coroutine_handle_)
            : _coroutine_handle(coroutine_handle_)
        {}

        ~Task()
        {}

        Task(const Task & other) = delete;
                
        Task& operator= (const Task & other) = delete;
                
        Task(Task&& other) 
            : _coroutine_handle(std::move(other._coroutine_handle))
        {}
                
        Task& operator= (Task && other) = delete;


        struct promise_type
        {
            promise_type() 
                : _commandRespond()
                , _operation(kCalibratationMotionMessage)
            {}

            Task get_return_object() 
            {
                return Task(coroutine_handle::from_promise(*this));
            }

            constexpr auto initial_suspend()
            {
                return std::suspend_never{};
            }

            constexpr auto final_suspend() noexcept
            {
                return std::suspend_never{};
            }

            void return_void() 
            {}

            void unhandled_exception() 
            {}

            void setCommandRespond(const MocapApi::MCPEvent_CommandRespond_t& commandRespond) 
            {
                _commandRespond = std::make_shared<MocapApi::MCPEvent_CommandRespond_t>(commandRespond);
            }

            std::shared_ptr<MocapApi::MCPEvent_CommandRespond_t> _commandRespond;
            EAwait _operation;
        };

        void resumeByCommandRespond(const MocapApi::MCPEvent_CommandRespond_t& commandRespond) 
        {
            _coroutine_handle.promise().setCommandRespond(commandRespond);
            _coroutine_handle.resume();
        }

        void resumeNextStep() 
        {
            _coroutine_handle.resume();
        }

        coroutine_handle _coroutine_handle;
    };
    std::unique_ptr<Task> _pendingTask;

private:

    void moveDlgItemOffset(CSize offset, UINT id, BOOL repaint)
    {
        auto win = GetDlgItem(id);
        CRect rc;
        win.GetWindowRect(rc);
        ScreenToClient(rc);
        rc.left += offset.cx;
        rc.top += offset.cy;
        rc.right += offset.cx;
        rc.bottom += offset.cy;
        win.MoveWindow(rc, repaint);
    }

    void setCommandDeviceRadioAndCharacterName(MocapApi::MCPCommandHandle_t cmdHandle)
    {
        if (_enableDeviceRadio) {
            DoDataExchange(TRUE, IDC_EDIT_DEVICE_RADIO);
            MCP_VERIFY(MocapApiService::Get()
                .commandInterface()
                .SetCommandExtraLong(MocapApi::CommandExtraLong_DeviceRadio,
                    _deviceRadio, cmdHandle));
        }
        else if (_enableCharacterName) {
            DoDataExchange(TRUE, IDC_EDIT_CHARACTER_NAME);
            if (_characterName[0] != L'\0') {
                MCP_VERIFY(MocapApiService::Get()
                    .commandInterface()
                    .SetCommandExtraLong(MocapApi::CommandExtraLong_AvatarName,
                        reinterpret_cast<intptr_t>(WToUtf8(_characterName).data()), cmdHandle));
            }
            else {
                MessageBox(L"Avatar can't be empty!");
            }
        }
    }

    Task performNormalCommand(MocapApi::MCPCommandHandle_t cmdHandle, LPCWSTR title) 
    {
        queuedCommand(cmdHandle);
        auto& commandRespond = co_await commandMessage();
        ATLASSERT(commandRespond._commandHandle == cmdHandle);
        //             ATLASSERT(commandRespond._replay == MocapApi::MCPReplay_Response);
        //             appendEvent(L"Calibrate Motion", commandRespond);
        ATLASSERT(commandRespond._replay == MocapApi::MCPReplay_Result);
        appendEvent(title, commandRespond);
        EnableWindow(TRUE);
        _pendingTask = nullptr;
        co_return;
    }

    void startCapture()
    {
        DoDataExchange(TRUE, IDC_EDIT_DEVICE_RADIO);

        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandStartCapture, &cmdHandle));
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .SetCommandExtraLong(MocapApi::CommandExtraLong_DeviceRadio,
                _deviceRadio, cmdHandle));

        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"Start capture"));
    }

    void stopCapture()
    {
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandStopCapture, &cmdHandle));
        setCommandDeviceRadioAndCharacterName(cmdHandle);
        static const std::array<MocapApi::EMCPCommandStopCatpureExtraFlag, 2> kStopCatpureExtraFlags = {
            MocapApi::StopCatpureExtraFlag_SensorsModulesHibernate,
            MocapApi::StopCatpureExtraFlag_SensorsModulesPowerOff,
        };
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .SetCommandExtraFlags(
                kStopCatpureExtraFlags[CComboBox(GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA)).GetCurSel()],
                cmdHandle));

        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"Stop capture"));
    }

    void zeroPosition()
    {
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandZeroPosition, &cmdHandle));
        setCommandDeviceRadioAndCharacterName(cmdHandle);
        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"Zero position"));
    }

    struct CMAwaitable{
        constexpr bool await_ready() const noexcept 
        {
            return false;
        }

        void await_suspend(Task::coroutine_handle cohandle) 
        {
            auto & promise_ = cohandle.promise();
            promise_._operation = kCalibratationMotionMessage;
            _cohandle = cohandle;
        }

        const MocapApi::MCPEvent_CommandRespond_t & await_resume() const
        {
            auto & promise_ = _cohandle.promise();
            promise_._operation = kNoneOperation;
            return *promise_._commandRespond;
        }

        Task::coroutine_handle _cohandle;
    };

    CMAwaitable commandMessage() 
    {
        return CMAwaitable();
    }

    struct NCCAwaitable 
    {
        NCCAwaitable() 
        {}

        ~NCCAwaitable() 
        {}

        constexpr bool await_ready() const noexcept
        {
            return false;
        }
        void await_suspend(Task::coroutine_handle cohandle)
        {
            _cohandle = cohandle;
            auto& promise_ = cohandle.promise();
            promise_._operation = kSendCalibratationCommand;
        }

        void await_resume() const
        {
            auto& promise_ = _cohandle.promise();
            promise_._operation = kNoneOperation;
        }
        Task::coroutine_handle _cohandle;
    };

    NCCAwaitable nextCommandClick()
    {
        return NCCAwaitable();
    }

    void displayCalibratationMotion(MocapApi::MCPCalibrateMotionProgressHandle_t calibrateMotionProgressHandle,
        MocapApi::IMCPCalibrateMotionProgress& caliMoProgress)
    {
        std::string pose;
        pose.resize(256);
        uint32_t step = 0, size = pose.size();
        MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressStepOfCurrentPose(
            &step, pose.data(), &size, calibrateMotionProgressHandle));
        pose.resize(size);
        std::wostringstream ostrstrm;
        switch (step)
        {
        case MocapApi::CalibrateMotionProgressStep_Prepare:
        {
            ostrstrm << L"Prepare " << AToW(pose.data()) << "calibration!";
        }   break;
        case MocapApi::CalibrateMotionProgressStep_Countdown:
        {
            uint32_t countdown = 0;
            MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressCountdownOfPose(
                &countdown, pose.data(), calibrateMotionProgressHandle));
            ostrstrm << L"Calibrate " << AToW(pose.data()) << " Countdown " << countdown << "!";
        }  break;
        case MocapApi::CalibrateMotionProgressStep_Progress:
        {
            uint32_t progress = 0;
            MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressProgressOfPose(
                &progress, pose.data(), calibrateMotionProgressHandle));
            ostrstrm << L"Calibrate " << AToW(pose.data()) << " progress " << progress << "!";
            if (progress >= 100) {
                GetDlgItem(IDC_SEND_BUTTON).EnableWindow(TRUE);
            }
        }   break;
        default:
            // Brian.Wang todo [30/03/2023] 
            ATLASSERT(false);
            break;
        }
        _mocapPanel.appendEvent(ostrstrm.str().data());
    }

    void displayCalibratatingPostures(MocapApi::MCPCalibrateMotionProgressHandle_t calibrateMotionProgressHandle,
        MocapApi::IMCPCalibrateMotionProgress& caliMoProgress) 
    {
        uint32_t count = 0;
        if (MocapApi::Error_None == caliMoProgress.GetCalibrateMotionProgressCountOfSupportPoses(
            &count, calibrateMotionProgressHandle)) {
            std::wostringstream ostrstrm;
            ostrstrm << "Calibration required for ";
            for (int i = 0; i < count; ++i) {
                std::string name;
                uint32_t len = 0;
                MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressNameOfSupportPose(
                    nullptr, &len, i, calibrateMotionProgressHandle));
                name.resize(len);
                MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressNameOfSupportPose(
                    name.data(), &len, i, calibrateMotionProgressHandle));
                ostrstrm << AToW(name.data()) << ",";
            }
            auto str = ostrstrm.str();
            _mocapPanel.appendEvent(str.substr(0, str.size() - 1).data());
        }
        else {
            _mocapPanel.appendEvent(L"During attitude calibration, no calibration status message was received.");
        }
    }

    template<typename Owner>
    struct DisablerForCalibrateMotion 
    {
        DisablerForCalibrateMotion(Owner& owner) 
            : _owner(owner)
        {
            std::for_each(ids.begin(), ids.end(),
                [this](auto id) {
                    _owner.GetDlgItem(id).EnableWindow(FALSE);
                });
        }

        ~DisablerForCalibrateMotion() 
        {
            std::for_each(ids.begin(), ids.end(),
                [this](auto id) {
                    _owner.GetDlgItem(id).EnableWindow(TRUE);
                });
        }

        DisablerForCalibrateMotion(const DisablerForCalibrateMotion & other) = delete;
                
        DisablerForCalibrateMotion& operator= (const DisablerForCalibrateMotion & other) = delete;
                
        DisablerForCalibrateMotion(DisablerForCalibrateMotion && other) = delete;
                
        DisablerForCalibrateMotion& operator= (DisablerForCalibrateMotion && other) = delete;

        inline static const std::array<UINT, 8> ids = {
            IDC_COMMAND_TAG_COMBO,
            IDC_AVATAR_NAME_RADIO,
            IDC_DEVICE_RADIO_RADIO,
            IDC_EDIT_DEVICE_RADIO,
            IDC_EDIT_CHARACTER_NAME,
            IDC_COMBO_STOP_CAPTURE_EXTRA,
            IDC_EDIT_RECORD_TAKE_NAME,
            IDC_CHECK_MANUAL};

        Owner& _owner;
    };

    Task calibrateMotionCoroutine() 
    {
        auto& commandInterface = MocapApiService::Get()
            .commandInterface();
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(commandInterface.CreateCommand(
            MocapApi::CommandCalibrateMotion, &cmdHandle));
        commandInterface.SetCommandExtraLong(MocapApi::CommandExtraLong_Extra2,
            MocapApi::CalibrateMotionFlag_ManualNextStep, cmdHandle);
        queuedCommand(cmdHandle, false);
        
        DisablerForCalibrateMotion disablerForCalibrateMotion(*this);

        GetDlgItem(IDC_SEND_BUTTON).EnableWindow(FALSE);
//         {
//             auto& commandRespond = co_await commandMessage();
//             ATLASSERT(commandRespond._commandHandle == cmdHandle);
//             ATLASSERT(commandRespond._replay == MocapApi::MCPReplay_Response);
//             appendEvent(L"Calibrate Motion", commandRespond);
//         }
        auto& caliMoProgress = MocapApiService::Get()
            .calibrateMotionProgress();
        MocapApi::MCPCalibrateMotionProgressHandle_t calibrateMotionProgressHandle = 0;
        {
            auto commandRespond = co_await commandMessage();
            ATLASSERT(commandRespond._replay == MocapApi::MCPReplay_Running);
            MCP_VERIFY(commandInterface.GetCommandProgress(MocapApi::EMCPCommandProgress::CommandProgress_CalibrateMotion
                , reinterpret_cast<intptr_t>(&calibrateMotionProgressHandle)
                , cmdHandle));
            displayCalibratatingPostures(
                calibrateMotionProgressHandle, caliMoProgress);
        }

        GetDlgItem(IDC_SEND_BUTTON).EnableWindow(TRUE);

        for(;;){
            if (GetDlgItem(IDC_SEND_BUTTON).IsWindowEnabled()) {
                Dbg("wait user click send command");
                co_await nextCommandClick();
                commandInterface.SetCommandExtraLong(MocapApi::CommandExtraLong_Extra3,
                    MocapApi::CalibrateMotionOperation_Next, cmdHandle);
                queuedCommand(cmdHandle, false);
                Dbg("send command");
                GetDlgItem(IDC_SEND_BUTTON).EnableWindow(FALSE);
            }
            auto& commandRespond = co_await commandMessage();
            if (commandRespond._replay == MocapApi::MCPReplay_Result) {
                appendEvent(L"Calibrate Motion", commandRespond);
                GetDlgItem(IDC_SEND_BUTTON).EnableWindow(TRUE);
                break;
            }
            else {
                displayCalibratationMotion(
                    calibrateMotionProgressHandle, caliMoProgress);
            }
        }
        _pendingTask = nullptr;
        co_return;
    }

    Task performCalibrateMotionCommand(MocapApi::MCPCommandHandle_t cmdHandle) 
    {
        queuedCommand(cmdHandle);
        auto& caliMoProgress = MocapApiService::Get()
            .calibrateMotionProgress();
        auto& commandInterface = MocapApiService::Get()
            .commandInterface();
        MocapApi::MCPCalibrateMotionProgressHandle_t calibrateMotionProgressHandle = 0;
        {
            auto commandRespond = co_await commandMessage();
            if ( commandRespond._replay == MocapApi::MCPReplay_Running ) { 
              MCP_VERIFY(commandInterface.GetCommandProgress(MocapApi::EMCPCommandProgress::CommandProgress_CalibrateMotion
                , reinterpret_cast<intptr_t>(&calibrateMotionProgressHandle)
                , cmdHandle));
              displayCalibratatingPostures(
                calibrateMotionProgressHandle, caliMoProgress);
              for ( ;;) {
                auto & commandRespond = co_await commandMessage();
                if ( commandRespond._replay == MocapApi::MCPReplay_Result ) {
                  appendEvent(L"Calibrate Motion", commandRespond);
                  break;
                } else {
                  displayCalibratationMotion(
                    calibrateMotionProgressHandle, caliMoProgress);
                }
              }
            }
        }
        
        EnableWindow(TRUE);
        _pendingTask = nullptr;
        co_return;
    }

    void calibrateMotion()
    {
        if (CButton(GetDlgItem(IDC_CHECK_MANUAL)).GetCheck() 
          && !CButton(GetDlgItem(IDC_CHECK_CANCEL)).GetCheck() ) {
            if (nullptr == _pendingTask) {
                _pendingTask = std::make_unique<Task>(calibrateMotionCoroutine());
            }
            else {
                auto & promise = _pendingTask->
                    _coroutine_handle.promise();
                if (promise._operation == kSendCalibratationCommand) {
                    _pendingTask->resumeNextStep();
                }
                else {
                    // Brian.Wang todo [26/10/2023] 
                    ATLASSERT(false);
                }
            }
        }
        else {
            MocapApi::MCPCommandHandle_t cmdHandle = 0;
            auto& commandInterface = MocapApiService::Get()
                .commandInterface();
            MCP_VERIFY(commandInterface.CreateCommand(
                MocapApi::CommandCalibrateMotion, &cmdHandle));
            if ( CButton(GetDlgItem(IDC_CHECK_MANUAL)).GetCheck() ) {
              commandInterface.SetCommandExtraLong(MocapApi::CommandExtraLong_Extra2,
                MocapApi::CalibrateMotionFlag_ManualNextStep, cmdHandle);
            }
            if ( CButton(GetDlgItem(IDC_CHECK_CANCEL)).GetCheck() ) { 
              commandInterface.SetCommandExtraLong(MocapApi::CommandExtraLong_Extra3,
                MocapApi::CalibrateMotionOperation_Cancel, cmdHandle);
            }
            
            setCommandDeviceRadioAndCharacterName(cmdHandle);
            _pendingTask = std::make_unique<Task>(performCalibrateMotionCommand(cmdHandle));
        }
    }

    void startRecored()
    {
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandStartRecored, &cmdHandle));
        DoDataExchange(TRUE, IDC_EDIT_RECORD_TAKE_NAME);
        if (_takeName[0] != L'\0') {
            MCP_VERIFY(MocapApiService::Get()
                .commandInterface()
                .SetCommandExtraLong(MocapApi::CommandExtraLong_Extra0,
                    reinterpret_cast<intptr_t>(WToUtf8(_takeName).data()), cmdHandle));
        }
        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"Start Record"));
    }

    void stopRecored()
    {
        DoDataExchange(TRUE, IDC_CHECK_AUTO_RECALCULATE);
        DoDataExchange(TRUE, IDC_CHECK_AUTO_EXPORT_BVH);
        DoDataExchange(TRUE, IDC_EDIT_BVH_EXPORT_PATH);
        
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandStopRecored, &cmdHandle));
        uint32_t flags = 0;
        if (_autoRecalculate) {
          flags |= MocapApi::EMCPRecoredFlag::RecoredFlag_AutoRecalculating;
        }
        if (_autoExportBvh) {
          flags |= MocapApi::EMCPRecoredFlag::RecoredFlag_AutoExportingBvh;
        }
        // 设置flags
        if (flags != 0) {
            MCP_VERIFY(MocapApiService::Get()
                .commandInterface()
                .SetCommandExtraLong(MocapApi::CommandExtraLong_Extra0,
                    static_cast<intptr_t>(flags), cmdHandle));
        }
        // 如果设置了自动导出BVH标志，设置导出路径
        if (_bvhExportPath[0] != L'\0') {
            std::string bvhPathUtf8 = WToUtf8(_bvhExportPath);
            MCP_VERIFY(MocapApiService::Get()
                .commandInterface()
                .SetCommandExtraLong(MocapApi::CommandExtraLong_Extra1,
                    reinterpret_cast<intptr_t>(bvhPathUtf8.data()), cmdHandle));
        }
        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"Stop Record"));
    }
    void enablePilotSimulationDriving(){
      MocapApi::MCPCommandHandle_t cmdHandle = 0;
      MCP_VERIFY(MocapApiService::Get().commandInterface().CreateCommand(
          MocapApi::CommandPilotSimulationDriving, &cmdHandle));
      MocapApiService::Get().commandInterface().SetCommandExtraLong(MocapApi::CommandExtraLong_Extra1, true, cmdHandle);
      _pendingTask =
          std::make_unique<Task>(performNormalCommand(cmdHandle, L"PilotSimulation-enable"));
    }
    void disablePilotSimulationDriving() {
      MocapApi::MCPCommandHandle_t cmdHandle = 0;
      MCP_VERIFY(MocapApiService::Get().commandInterface().CreateCommand(
          MocapApi::CommandPilotSimulationDriving, &cmdHandle));
      MocapApiService::Get().commandInterface().SetCommandExtraLong(
          MocapApi::CommandExtraLong_Extra1, false, cmdHandle);
      _pendingTask = std::make_unique<Task>(
          performNormalCommand(cmdHandle, L"PilotSimulation-disable"));
    }
    void resumeOriginalHandsPosture(){
      MocapApi::MCPCommandHandle_t cmdHandle = 0;
      MCP_VERIFY(MocapApiService::Get().commandInterface().CreateCommand(
          MocapApi::CommandResumeOriginalPosture, &cmdHandle));
      _pendingTask =
          std::make_unique<Task>(performNormalCommand(cmdHandle, L"ZeroVPose"));
    }
    void resumeOriginalPosture()
    {
        MocapApi::MCPCommandHandle_t cmdHandle = 0;
        MCP_VERIFY(MocapApiService::Get()
            .commandInterface()
            .CreateCommand(MocapApi::CommandResumeOriginalPosture, &cmdHandle));
        _pendingTask =
            std::make_unique<Task>(performNormalCommand(cmdHandle, L"ZeroAPose"));
    }
    void gpose() {
      MocapApi::MCPCommandHandle_t cmdHandle = 0;
      MCP_VERIFY(MocapApiService::Get().commandInterface().CreateCommand(
          MocapApi::CommandClearZeroMotionDrift, &cmdHandle));
      _pendingTask =
          std::make_unique<Task>(performNormalCommand(cmdHandle, L"GPose"));
    }

    void relayout() 
    {
        CRect rcCommandGroup;
        GetDlgItem(IDC_COMMAND_STATIC).GetWindowRect(rcCommandGroup);
        ScreenToClient(rcCommandGroup);

        CRect rcClient;
        GetClientRect(rcClient);
        const int kSettingsWidth = rcCommandGroup.Width();
        rcCommandGroup.left = (rcClient.Width() - kSettingsWidth) / 2;
        rcCommandGroup.right = rcCommandGroup.left + kSettingsWidth;
        rcCommandGroup.top = MocapPanel::kControllerPanelConfig.SettingsGroupOffset.y;

        auto offset = rcCommandGroup.top + MocapPanel::kControllerPanelConfig.TopSpace;
        std::for_each(_items.begin(), _items.end(), 
            [this, &offset](auto & item) {
                if (isItemVisible(item)) {
                    int delta = 0;
                    // Special handling for BVH Export Path: Static, Edit, and Browse button
                    if (item._id0 == IDC_STATIC_BVH_EXPORT_PATH && item._id1 == IDC_EDIT_BVH_EXPORT_PATH) {
                        // Move Static and Edit to same Y, but Static needs slight offset for text alignment
                        CRect rc0, rc1;
                        auto win0 = GetDlgItem(item._id0);
                        auto win1 = GetDlgItem(item._id1);
                        win0.GetWindowRect(rc0);
                        win1.GetWindowRect(rc1);
                        ScreenToClient(rc0);
                        ScreenToClient(rc1);
                        rc0.MoveToY(offset + 2);  // Static text slightly lower for alignment
                        rc1.MoveToY(offset);     // Edit at offset
                        win0.MoveWindow(rc0);
                        win1.MoveWindow(rc1);
                        delta = rc1.bottom;
                    }
                    else if (item._id0 == 0 && item._id1 == IDC_BUTTON_BROWSE_BVH_PATH) {
                        // Browse button should align with Edit on same line
                        CRect rc1, rcEdit;
                        auto win1 = GetDlgItem(item._id1);
                        auto winEdit = GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH);
                        win1.GetWindowRect(rc1);
                        winEdit.GetWindowRect(rcEdit);
                        ScreenToClient(rc1);
                        ScreenToClient(rcEdit);
                        rc1.MoveToY(rcEdit.top);  // Align with Edit
                        win1.MoveWindow(rc1);
                        delta = rc1.bottom;
                    }
                    else {
                        // Normal handling for other items
                        if (item._id0) {
                            CRect rc0;
                            auto win0 = GetDlgItem(item._id0);
                            win0.GetWindowRect(rc0);
                            ScreenToClient(rc0);
                            rc0.MoveToY(offset);
                            win0.MoveWindow(rc0);
                            delta = rc0.bottom;
                        }
                        if (item._id1 != 0) {
                            CRect rc1;
                            auto win1 = GetDlgItem(item._id1);
                            win1.GetWindowRect(rc1);
                            ScreenToClient(rc1);
                            rc1.MoveToY(offset);
                            win1.MoveWindow(rc1);
                            delta = rc1.bottom;
                        }
                    }
                    offset = delta + MocapPanel::kControllerPanelConfig.VSpace;
                }
            });

        auto winSend = GetDlgItem(IDC_SEND_BUTTON);
        CRect rcSend;
        winSend.GetWindowRect(rcSend);
        ScreenToClient(rcSend);
        rcSend.MoveToY(offset);
        winSend.MoveWindow(rcSend, FALSE);
        offset = rcSend.bottom + MocapPanel::kControllerPanelConfig.VSpace;
        offset + MocapPanel::kControllerPanelConfig.BottomSpace;

        
        rcCommandGroup.bottom = offset;
        GetDlgItem(IDC_COMMAND_STATIC)
            .MoveWindow(rcCommandGroup, FALSE);

        CRect rcWin;
        GetWindowRect(rcWin);
        GetParent().ScreenToClient(rcWin);
        rcWin.bottom = rcWin.top + offset;
        MoveWindow(rcWin);
        _mocapPanel.resizeEventPanel();
    }

    struct LAYOUT_ITEM
    {
        UINT _id0;
        UINT _id1;
        UINT _h;
        UINT _w;
    };
    std::vector<LAYOUT_ITEM> _items;

    bool isItemVisible(const LAYOUT_ITEM& item)
    {
        if (item._id0 != 0) {
            if (isVisible(item._id0)) {
                return true;
            }
        }
        if (item._id1 != 0) {
            if (isVisible(item._id1)) {
                return true;
            }
        }
        return false;
    }

    bool isVisible(UINT id)
    {
        return (GetDlgItem(id).GetWindowLong(GWL_STYLE) & WS_VISIBLE) == WS_VISIBLE;
    }

    void SetupStartCaptureUI()
    {
        GetDlgItem(IDC_AVATAR_NAME_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_DEVICE_RADIO_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_RECALCULATE).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_EXPORT_BVH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_BUTTON_BROWSE_BVH_PATH).ShowWindow(SW_HIDE);
    }

    void SetupDeviceRadioAndCharacterNameUI()
    {
        GetDlgItem(IDC_AVATAR_NAME_RADIO).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_DEVICE_RADIO_RADIO).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_RECALCULATE).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_EXPORT_BVH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_BUTTON_BROWSE_BVH_PATH).ShowWindow(SW_HIDE);
        if (CButton(GetDlgItem(IDC_AVATAR_NAME_RADIO)).GetCheck()) {
            GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_SHOW);
            GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_SHOW);
        }
        else {
            GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_HIDE);
            GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_HIDE);
        }
        if (CButton(GetDlgItem(IDC_DEVICE_RADIO_RADIO)).GetCheck()) {
            GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_SHOW);
            GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_SHOW);
        }
        else {
            GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_HIDE);
            GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_HIDE);
        }
    }

    void SetupStopCaptureUI() 
    {
        SetupDeviceRadioAndCharacterNameUI();
        GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_STOP_CAPTURE_EXTRA).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_HIDE);
    }

    void SetupStartRecoredUI()
    {
        GetDlgItem(IDC_AVATAR_NAME_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_DEVICE_RADIO_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_RECORD_TAKE_NAME).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_EDIT_RECORD_TAKE_NAME).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_RECALCULATE).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_EXPORT_BVH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_BUTTON_BROWSE_BVH_PATH).ShowWindow(SW_HIDE);
    }

    void SetupStopRecoredUI()
    {
        GetDlgItem(IDC_AVATAR_NAME_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_DEVICE_RADIO_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_COMBO_STOP_CAPTURE_EXTRA).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_RECORD_TAKE_NAME).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_HIDE);
        GetDlgItem(IDC_CHECK_AUTO_RECALCULATE).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_CHECK_AUTO_EXPORT_BVH).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_STATIC_BVH_EXPORT_PATH).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_BUTTON_BROWSE_BVH_PATH).ShowWindow(SW_SHOW);
    }

    void SetupDeviceCalibrateMotionUI() 
    {
        SetupDeviceRadioAndCharacterNameUI();
        GetDlgItem(IDC_CHECK_MANUAL).ShowWindow(SW_SHOW);
        GetDlgItem(IDC_CHECK_CANCEL).ShowWindow(SW_SHOW);
    }

    using CommandHandleProc = void(CommandPanelT::*)();

    void queuedCommand(MocapApi::MCPCommandHandle_t command, bool disableWindow = true) 
    {
        _mocapPanel.queuedCommand(command);
        _pendingCommand = command;
        if (disableWindow) {
            EnableWindow(false);
        }
    }

    /*void handleResponseMessage() 
    {
        _mocapPanel.appendEvent(L"Mocap-Server received command, will be running.");
    }*/

    //void handleCalibrateMotionProgress(MocapApi::MCPCalibrateMotionProgressHandle_t handle_) 
    //{
    //    auto& caliMoProgress = MocapApiService::Get().calibrateMotionProgress();
    //    std::string pose;
    //    pose.resize(256);
    //    uint32_t step = 0, size = pose.size();
    //    MCP_VERIFY(caliMoProgress.GetCalibrateMotionProgressStepOfCurrentPose(
    //        &step, pose.data(), &size, handle_));
    //    pose.resize(size);
    //    std::wostringstream ostrstrm;
    //    switch (step)
    //    {
    //    case MocapApi::CalibrateMotionProgressStep_Prepare:
    //    {
    //        ostrstrm << L"Prepare " << AToW(pose.data()) << "calibration!";
    //    }   break;
    //    case MocapApi::CalibrateMotionProgressStep_Countdown:
    //    {
    //        uint32_t countdown = 0;
    //        caliMoProgress.GetCalibrateMotionProgressCountdownOfPose(&countdown, pose.data(), handle_);
    //        ostrstrm << L"Calibrate " << AToW(pose.data()) << " Countdown " << countdown << "!";
    //    }  break;
    //    case MocapApi::CalibrateMotionProgressStep_Progress:
    //    {
    //        uint32_t progress = 0;
    //        caliMoProgress.GetCalibrateMotionProgressProgressOfPose(&progress, pose.data(), handle_);
    //        ostrstrm << L"Calibrate " << AToW(pose.data()) << " progress " << progress << "!";
    //    }   break;
    //    default:
    //        // Brian.Wang todo [30/03/2023] 
    //        ATLASSERT(false);
    //        break;
    //    }
    //    _mocapPanel.appendEvent(ostrstrm.str().data());
    //}

    //void handleResultMessage() 
    //{
    //    uint32_t res = 0;
    //    MCP_VERIFY(MocapApiService::Get().commandInterface()
    //        .GetCommandResultCode(&res, _pendingCommand));
    //    const char* msg = nullptr;
    //    MCP_VERIFY(MocapApiService::Get().commandInterface()
    //        .GetCommandResultMessage(&msg, _pendingCommand));
    //    std::wostringstream ostrstrm;
    //    ostrstrm << L"Received result message : " << AToW(msg) << L";" << L"result code : " << res;
    //    _mocapPanel.appendEvent(ostrstrm.str().data());
    //    MCP_VERIFY(MocapApiService::Get()
    //        .commandInterface()
    //        .DestroyCommand(_pendingCommand));
    //    _pendingCommand = 0;
    //    EnableWindow(TRUE);
    //}

private:
    LRESULT OnInitDialog(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {
        std::for_each(_items.begin(), _items.end(), 
            [this](auto & item) {
                CRect rc0, rc1;
                if (item._id0 != 0) {
                    GetDlgItem(item._id0).GetWindowRect(rc0);
                    ScreenToClient(rc0);
                }
                if (item._id1 != 0) {
                    GetDlgItem(item._id1).GetWindowRect(rc1);
                    ScreenToClient(rc1);
                }
                CRect rc;
                rc.UnionRect(rc0, rc1);
                item._h = rc.Height();
                item._w = rc.Width();
            });

        {
            CComboBox(GetDlgItem(IDC_COMMAND_TAG_COMBO)).SetCurSel(0);
            BOOL bHandled = FALSE;
            OnCommandTagComboSelChange(0, 0, NULL, bHandled);
        }

        CButton(GetDlgItem(IDC_DEVICE_RADIO_RADIO)).SetCheck(BST_CHECKED);
        CComboBox(GetDlgItem(IDC_STOP_CAPTURE_EXTRA_COMBO)).SetCurSel(0);

        DoDataExchange(FALSE);
        bHandled = true;
        return 0;
    }

    LRESULT OnSize(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) 
    {

        bHandled = true;
        return 0;
    }
    
    LRESULT OnSendCommand(WORD code, WORD id, HWND hWnd, BOOL& bHandled) 
    {
        static const std::array<CommandHandleProc, 11> kQueuedCommandProcs = {
            & CommandPanelT::startCapture,
            & CommandPanelT::stopCapture,
            & CommandPanelT::zeroPosition,
            & CommandPanelT::calibrateMotion,
            & CommandPanelT::startRecored,
            & CommandPanelT::stopRecored,
            & CommandPanelT::resumeOriginalPosture,
            &CommandPanelT::gpose,
            & CommandPanelT::resumeOriginalHandsPosture,
          &CommandPanelT::enablePilotSimulationDriving,
          &CommandPanelT::disablePilotSimulationDriving,
        };
        if (_mocapPanel._opened) {
            (this->*kQueuedCommandProcs[CComboBox(GetDlgItem(IDC_COMMAND_TAG_COMBO)).GetCurSel()])();
        }
        else {
            MessageBox(L"MocapApi Application is not open!");
        }
        bHandled = TRUE;
        return 0;
    }

    LRESULT OnCommandTagComboSelChange(WORD /*code*/, WORD /*id*/, HWND /*hWnd*/, BOOL& bHandled)
    {
        using CommandHandleProc = void(CommandPanelT::*)();
        static const std::array<CommandHandleProc, 11> kQueuedCommandProcs = {
            & CommandPanelT::SetupStartCaptureUI,
            & CommandPanelT::SetupStopCaptureUI,
            & CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
            & CommandPanelT::SetupDeviceCalibrateMotionUI,
            & CommandPanelT::SetupStartRecoredUI,
            & CommandPanelT::SetupStopRecoredUI,
            & CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
            & CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
            & CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
            &CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
            &CommandPanelT::SetupDeviceRadioAndCharacterNameUI,
        };
        (this->*kQueuedCommandProcs[CComboBox(GetDlgItem(IDC_COMMAND_TAG_COMBO)).GetCurSel()])();
        relayout();
        Invalidate();
        bHandled = TRUE;
        return 1;
    }

    LRESULT OnDeviceOrAvatar(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        DoDataExchange(TRUE, IDC_DEVICE_RADIO_RADIO);
        if (_enableDeviceRadio) {
            GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_SHOW);
            GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_SHOW);
            
            GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_HIDE);
            GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_HIDE);
        }
        else {
            DoDataExchange(TRUE, IDC_AVATAR_NAME_RADIO);
            if (_enableCharacterName) {
                GetDlgItem(IDC_EDIT_DEVICE_RADIO).ShowWindow(SW_HIDE);
                GetDlgItem(IDC_STATIC_DEVICE_RADIO).ShowWindow(SW_HIDE);

                GetDlgItem(IDC_EDIT_CHARACTER_NAME).ShowWindow(SW_SHOW);
                GetDlgItem(IDC_STATIC_CHARACTER_NAME).ShowWindow(SW_SHOW);
            }
            else {
                // error [3/30/2023 Brian.Wang]
                ATLASSERT(false);
            }
        }
        relayout();
        bHandled = TRUE;
        return 0;
    }

    LRESULT OnBrowseBvhPath(WORD code, WORD id, HWND hWnd, BOOL& bHandled)
    {
        BROWSEINFOW bi = {0};
        wchar_t szDisplayName[MAX_PATH] = {0};
        wchar_t szPath[MAX_PATH] = {0};
        
        CEdit editPath(GetDlgItem(IDC_EDIT_BVH_EXPORT_PATH));
        int len = editPath.GetWindowTextLength();
        if (len > 0 && len < MAX_PATH) {
            editPath.GetWindowText(szPath, MAX_PATH);
        }
        
        bi.hwndOwner = m_hWnd;
        bi.pidlRoot = nullptr;
        bi.pszDisplayName = szDisplayName;
        bi.lpszTitle = L"Select folder for BVH export:";
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        bi.lpfn = nullptr;
        bi.lParam = 0;
        bi.iImage = 0;
        
        LPITEMIDLIST pidl = SHBrowseForFolderW(&bi);
        if (pidl != nullptr) {
            if (SHGetPathFromIDListW(pidl, szPath)) {
                editPath.SetWindowText(szPath);
            }
            CoTaskMemFree(pidl);
        }
        bHandled = TRUE;
        return 0;
    }
};