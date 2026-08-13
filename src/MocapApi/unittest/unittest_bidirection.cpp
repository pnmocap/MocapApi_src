#include <MocapApi.h>
#include "unittest/test_with_memory_check.hpp"
#include <thread>
#include <array>
#include "unittest/unitest_common.hpp"

using namespace MocapApi;

namespace {
	class CalibrateMotionObserver
	{
	public:
		explicit CalibrateMotionObserver(MCPCommandHandle_t command) 
			: _command(command)
			, _continute(true)
			, _commandInterface()
			, _calibrateMotionProgress()
			, _calibrateMotionProgressHandle(0)
		{
			init();
		}

		~CalibrateMotionObserver() = default;

		explicit operator bool() const 
		{
			return _continute;
		}

		void operator()(const std::vector<MCPEvent_t>& vEvent)
		{
			std::for_each(vEvent.begin(), vEvent.end(), 
				[this](const MCPEvent_t& ev) {
					if (ev.eventType == MCPEvent_CommandReply) {
						handleEvent(ev);
					}
				});
		}

		CalibrateMotionObserver(const CalibrateMotionObserver& other) = delete;

		CalibrateMotionObserver& operator= (const CalibrateMotionObserver& other) = delete;

		CalibrateMotionObserver(CalibrateMotionObserver&& other) = delete;

		CalibrateMotionObserver& operator= (CalibrateMotionObserver&& other) = delete;

	private:
		const MCPCommandHandle_t _command;
		bool _continute;
		IMCPCommand* _commandInterface;
		IMCPCalibrateMotionProgress* _calibrateMotionProgress;
		MCPCalibrateMotionProgressHandle_t _calibrateMotionProgressHandle;
		
		void handleRunnintEvent() 
		{
			if (_calibrateMotionProgressHandle == 0) {
				auto err = _commandInterface->GetCommandProgress(CommandProgress_CalibrateMotion,
					reinterpret_cast<intptr_t>(&_calibrateMotionProgressHandle), _command);
				ASSERT_EQ(err, Error_None);
				uint32_t countOfSupportPoses = 0;
				err = _calibrateMotionProgress->GetCalibrateMotionProgressCountOfSupportPoses(
					&countOfSupportPoses, _calibrateMotionProgressHandle);
				ASSERT_EQ(err, Error_None);
				std::cout << "Number of supported postures:";
				for (uint32_t i=0; i < countOfSupportPoses; ++i){
					uint32_t lenOfPose = 256;
					std::string pose;
					pose.resize(lenOfPose);
					err = _calibrateMotionProgress->GetCalibrateMotionProgressNameOfSupportPose(
						pose.data(), &lenOfPose, i, _calibrateMotionProgressHandle);
					pose.resize(lenOfPose);
					ASSERT_EQ(err, Error_None);
					std::cout << " " << pose;
				}
				std::cout << std::endl;
			}
			else {
				displayProgress();
			}
		}

		const std::string & stepToString(uint32_t step) 
		{
			static const std::array<std::string, 3> vStringOfStep = {
				"Prepare","Countdown" ,"Progress"
			};
			if (step < vStringOfStep.size()) {
				return vStringOfStep[step];
			}
			else {
				static std::string tmp;
				tmp = "Unknown(" + std::to_string(step) + ")";
				return tmp;
			}

		}

		void displayProgress() 
		{
			uint32_t step = 0;
			uint32_t lenOfPose = 256;
			std::string pose;
			pose.resize(lenOfPose);
			auto err = _calibrateMotionProgress->GetCalibrateMotionProgressStepOfCurrentPose(
				&step, pose.data(), &lenOfPose, _calibrateMotionProgressHandle);
			pose.resize(lenOfPose);
			ASSERT_EQ(err, Error_None);
			switch (step)
			{
			case CalibrateMotionProgressStep_Prepare:
				ASSERT_TRUE(false);
				break;
			case CalibrateMotionProgressStep_Countdown:
			{
				lenOfPose = 256;
				pose.resize(lenOfPose);
				uint32_t countdown = 0;
				err = _calibrateMotionProgress->GetCalibrateMotionProgressCountdownOfCurrentPose(
					&countdown, pose.data(), &lenOfPose, _calibrateMotionProgressHandle);
				pose.resize(lenOfPose);
				ASSERT_EQ(err, Error_None);
				std::cout << pose << "-Countdown:" << countdown << std::endl;
			}break;
			case CalibrateMotionProgressStep_Progress:
			{
                lenOfPose = 256;
                pose.resize(lenOfPose);
				uint32_t progress = 0;
				err = _calibrateMotionProgress->GetCalibrateMotionProgressProgressOfCurrentPose(
					&progress, pose.data(), &lenOfPose, _calibrateMotionProgressHandle);
				ASSERT_EQ(err, Error_None);
				pose.resize(lenOfPose);
				std::cout << pose << "-Progress:" << progress << std::endl;
			} break;
			default:
				ASSERT_TRUE(false);
				break;
			}
		}

		void handleEvent(const MCPEvent_t& ev)
		{
			ASSERT_EQ(ev.eventData.commandRespond._commandHandle, _command);
			switch (ev.eventData.commandRespond._replay)
			{
			case MCPReplay_Response:
				break;
			case MCPReplay_Result:
			{
				const char* msg = nullptr;
				auto err = _commandInterface->GetCommandResultMessage(
					&msg, _command);
				ASSERT_EQ(err, Error_None);
				uint32_t code = 0;
				err = _commandInterface->GetCommandResultCode(&code, _command);
				ASSERT_EQ(err, Error_None);
				std::cout << msg << ":" << code << std::endl;
				_continute = false;
			}	break;
			case MCPReplay_Running:
			{
				handleRunnintEvent();
			}	break;
			default:
				ASSERT_TRUE(false);
				break;
			}
		}

		void init() 
		{
			_commandInterface;
			auto err = MCPGetGenericInterface(IMCPCommand_Version, 
				reinterpret_cast<void**>(&_commandInterface));
			ASSERT_EQ(err, Error_None);
			ASSERT_NE(_commandInterface, nullptr);
			err = MCPGetGenericInterface(IMCPCalibrateMotionProgress_Version, 
				reinterpret_cast<void**>(&_calibrateMotionProgress));
			ASSERT_EQ(err, Error_None);
			ASSERT_NE(_calibrateMotionProgress, nullptr);
		}
	};
}

class bidirection 
	: public MocapApi::TestBase
{
	using Super = MocapApi::TestBase;
public:
	bidirection() 
		: Super()
		, _commandInterface(nullptr)
	{}

protected:
	void SetUp() override 
	{
		Super::SetUp();
		EMCPError err = MCPGetGenericInterface(IMCPCommand_Version, 
			reinterpret_cast<void**>(&_commandInterface));
		ASSERT_EQ(err, Error_None);
		ASSERT_NE(_commandInterface, nullptr);
	}

	void queuedServerCommand(MCPCommandHandle_t cmdHandle) 
	{
		EMCPError err = _applicationInterface->QueuedServerCommand(
			cmdHandle, _application);
		ASSERT_EQ(err, Error_None);
	}

	void waitCommandResult(MCPCommandHandle_t command) 
	{
        for (;;)
        {
            std::vector<MCPEvent_t> vEvents;
            do {
                pollEvents(&vEvents);
            } while (vEvents.empty());
            ASSERT_EQ(vEvents.size(), 1);
            auto iter = std::find_if(vEvents.begin(), vEvents.end(),
                [](MCPEvent_t& ev) {
                    return ev.eventType == MCPEvent_CommandReply;
                });
            if (iter != vEvents.end()) {
                ASSERT_EQ((*iter).eventData.commandRespond._commandHandle, command);
                ASSERT_EQ((*iter).eventData.commandRespond._replay, MCPReplay_Result);

                const char* msg = nullptr;
                auto err = _commandInterface->GetCommandResultMessage(
                    &msg, command);
                ASSERT_EQ(err, Error_None);
                uint32_t code = 0;
                err = _commandInterface->GetCommandResultCode(&code, command);
                ASSERT_EQ(err, Error_None);
                std::cout << msg << ":" << code << std::endl;
                break;
            }
        }
	}

	void startCapture() 
	{
		MCPCommandHandle_t command = 0;
		EMCPError err = _commandInterface->CreateCommand(
			CommandStartCapture, &command);
		_commandInterface->SetCommandExtraLong(
			CommandExtraLong_DeviceRadio, 2471, command);
		ASSERT_EQ(err, Error_None);
		queuedServerCommand(command);
		waitCommandResult(command);
		_commandInterface->DestroyCommand(command);
	}

	void calibrateMotion() 
	{
		MCPCommandHandle_t command = 0;
		EMCPError err = _commandInterface->CreateCommand(
			CommandCalibrateMotion, &command);
		ASSERT_EQ(err, Error_None);
		queuedServerCommand(command);

		CalibrateMotionObserver calibrateMotionObserver(command);
		std::vector<MCPEvent_t> vEvents;
		for (; calibrateMotionObserver;){
			pollEvents(&vEvents);
			if (!vEvents.empty()) {
				calibrateMotionObserver(vEvents);
			}
		}
		_commandInterface->DestroyCommand(command);
	}

	void stopCapture() 
	{
        MCPCommandHandle_t command = 0;
        EMCPError err = _commandInterface->CreateCommand(
            CommandStopCapture, &command);
        ASSERT_EQ(err, Error_None);
        err = _commandInterface->SetCommandExtraFlags(
            StopCatpureExtraFlag_SensorsModulesHibernate, command);
        ASSERT_EQ(err, Error_None);
        queuedServerCommand(command);
        waitCommandResult(command);
        _commandInterface->DestroyCommand(command);
	}

	void zeroPosition() 
	{
        MCPCommandHandle_t command = 0;
        EMCPError err = _commandInterface->CreateCommand(
            CommandZeroPosition, &command);
        ASSERT_EQ(err, Error_None);
        queuedServerCommand(command);
        waitCommandResult(command);
        _commandInterface->DestroyCommand(command);
	}

	void startRecored() 
	{
        MCPCommandHandle_t command = 0;
        EMCPError err = _commandInterface->CreateCommand(
            CommandStartRecored, &command);
        ASSERT_EQ(err, Error_None);
        queuedServerCommand(command);
        waitCommandResult(command);
        _commandInterface->DestroyCommand(command);
	}

	void stopRecored() 
	{
        MCPCommandHandle_t command = 0;
        EMCPError err = _commandInterface->CreateCommand(
            CommandStopRecored, &command);
        ASSERT_EQ(err, Error_None);
        queuedServerCommand(command);
        waitCommandResult(command);
        _commandInterface->DestroyCommand(command);
	}

	void resumeOriginalPosture() 
	{
        MCPCommandHandle_t command = 0;
        EMCPError err = _commandInterface->CreateCommand(
            CommandResumeOriginalPosture, &command);
        ASSERT_EQ(err, Error_None);
        queuedServerCommand(command);
        waitCommandResult(command);
        _commandInterface->DestroyCommand(command);
	}

	void wait(uint32_t seconds) 
	{
		std::cout << std::endl;
		for (int i=0; i < seconds; ++i){
			std::cout << ".";
			std::this_thread::sleep_for(std::chrono::seconds(1));
		}
		std::cout << std::endl;
	}

	IMCPCommand* _commandInterface;
};

TEST_F(bidirection, StartCapture)
{
	startCapture();
}

TEST_F(bidirection, CalibrateMotion)
{
	calibrateMotion();
}

TEST_F(bidirection, StopCapture) 
{
	stopCapture();
}

TEST_F(bidirection, ZeroPosition) 
{
	zeroPosition();
}

TEST_F(bidirection, StartRecored) 
{
	startRecored();
}

TEST_F(bidirection, StopRecored) 
{
	stopRecored();
}

TEST_F(bidirection, ResumeOriginalPosture) 
{
	resumeOriginalPosture();
}

TEST_F(bidirection, all) 
{
	std::cout << "startCapture" << std::endl;
	startCapture();
	wait(20);
	std::cout << "calibrateMotion" << std::endl;
	calibrateMotion();
	wait(20);
	std::cout << "startRecored" << std::endl;
	startRecored();
	wait(60*3);
	std::cout << "stopRecored" << std::endl;
	stopRecored();
	wait(20);
	std::cout << "zeroPosition" << std::endl;
	zeroPosition();
	wait(20);
	std::cout << "resumeOriginalPosture" << std::endl;
	resumeOriginalPosture();
	wait(20);
	std::cout << "stopCapture" << std::endl;
	stopCapture();
}