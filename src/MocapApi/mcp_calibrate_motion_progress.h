#pragma once
#include "MocapApi.h"
#include "handle_manager.hpp"
#include <nlohmann/json.hpp>
#include <atomic>
#include <mutex>
#include <vector>

namespace MocapApi {
	class CMCPCalibrateMotionProgress 
		: public std::enable_shared_from_this<CMCPCalibrateMotionProgress>
	{
	public:
		CMCPCalibrateMotionProgress();

		~CMCPCalibrateMotionProgress();

		MCPCalibrateMotionProgressHandle_t handle();

		void update(const nlohmann::json& json_);

		EMCPError getCountOfSupportPoses(uint32_t* pCount);

		EMCPError getNameOfSupportPose(char* name, uint32_t* pLenOfName, uint32_t index);

		EMCPError getStepOfPose(uint32_t * pStep, const char* name);

		EMCPError getCountdownOfPose(uint32_t * pCountdown, const char* name);

		EMCPError getProgressOfPose(uint32_t* pProgress, const char* name);

		EMCPError getStepOfCurrentPose(uint32_t* pStep, char* name, uint32_t* pLenOfName);

		EMCPError getCountdownOfCurrentPose(uint32_t* pCountdown, char* name, uint32_t* pLenOfName);

		EMCPError getProgressOfCurrentPose(uint32_t* pProgress, char* name, uint32_t* pLenOfName);

		class Manager 
			: public IMCPCalibrateMotionProgress
			, public base::handle_manager<CMCPCalibrateMotionProgress, MCPCalibrateMotionProgressHandle_t>
		{
		public:
			Manager();

			~Manager();

			static Manager* get();

			EMCPError GetCalibrateMotionProgressCountOfSupportPoses(uint32_t* pCount, 
				MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressNameOfSupportPose(char* name, uint32_t* pLenOfName, 
				uint32_t index, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressStepOfPose(uint32_t* pStep, 
				const char * name, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressCountdownOfPose(uint32_t* pCountdown, 
				const char* name, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressProgressOfPose(uint32_t* pCountdown, 
				const char* name, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressStepOfCurrentPose(uint32_t* pStep, 
				char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressCountdownOfCurrentPose(uint32_t* pCountdown, 
				char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_) override final;

			EMCPError GetCalibrateMotionProgressProgressOfCurrentPose(uint32_t* pCountdown, 
				char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_) override final;

			MCPCalibrateMotionProgressHandle_t registerCalibrateMotionProgress(std::weak_ptr<CMCPCalibrateMotionProgress> avatar);

			Manager(const Manager & other) = delete;
			        
			Manager& operator= (const Manager & other) = delete;
			        
			Manager(Manager && other) = delete;
			        
			Manager& operator= (Manager && other) = delete;

		};

		CMCPCalibrateMotionProgress(const CMCPCalibrateMotionProgress & other) = delete;
		        
		CMCPCalibrateMotionProgress& operator= (const CMCPCalibrateMotionProgress & other) = delete;
		        
		CMCPCalibrateMotionProgress(CMCPCalibrateMotionProgress && other) = delete;
		        
		CMCPCalibrateMotionProgress& operator= (CMCPCalibrateMotionProgress && other) = delete;

		MCPCalibrateMotionProgressHandle_t _handle;

		void onPreparePosesMessage(const nlohmann::json& json_);
		void onPreparePoseMessage(const nlohmann::json& json_);
		void onPoseCollectMessage(const nlohmann::json& json_);

		class CalibratingProgress
		{
		public:
			CalibratingProgress() 
				: _step(CalibrateMotionProgressStep_Prepare)
				, _countdonw(-1)
				, _progress(-1)
			{}

			std::atomic<int> _step;
			std::atomic<int> _countdonw;
			std::atomic<int> _progress;
			
		};

		std::mutex _mutexPoses;
		std::vector<std::string> _vPose;
		std::vector<std::shared_ptr<CalibratingProgress>> _vCalibratingProgress;

		std::atomic<int> _current;

		EMCPError getPose(char* name, uint32_t* pLenOfName, int current);
		EMCPError getStep(uint32_t* pStep, int current);
		EMCPError getCountdown(uint32_t* pCountdown, int current);
		EMCPError getProgress(uint32_t* pProgress, int current);

		template<typename Fn>
		EMCPError getInfoOfCurrentPose(Fn fn, char* name, uint32_t* pLenOfName) 
		{
			auto current_ = _current.load();
			if (current_ >= 0) {
				std::lock_guard<std::mutex> lockPoses(_mutexPoses);
				assert(_vPose.size() == _vCalibratingProgress.size());
				if (_vPose.size() > current_) {
					auto er0 = getPose(name, pLenOfName, current_);
					auto er1 = fn(current_);
					return std::max(er0, er1);
				}
				else {
					return Error_NoneMessage;
				}
			}
			else {
				return Error_NoneMessage;
			}
		}

		
	};
}