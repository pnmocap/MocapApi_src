#include "mcp_calibrate_motion_progress.h"
#include <cassert>

namespace MocapApi {

    CMCPCalibrateMotionProgress::Manager::Manager()
        : IMCPCalibrateMotionProgress()
        , base::handle_manager<CMCPCalibrateMotionProgress, MCPCalibrateMotionProgressHandle_t>()
    {}

    CMCPCalibrateMotionProgress::Manager::~Manager()
    {}

    CMCPCalibrateMotionProgress::Manager* CMCPCalibrateMotionProgress::Manager::get()
    {
        static Manager instance;
        return &instance;
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressCountOfSupportPoses(uint32_t* pCount, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pCount](auto obj) {
                return obj->getCountOfSupportPoses(pCount);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressNameOfSupportPose(char* name, uint32_t* pLenOfName,
        uint32_t index, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [name, pLenOfName, index](auto obj) {
                return obj->getNameOfSupportPose(name, pLenOfName, index);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressStepOfPose(uint32_t* pStep,
        const char* name, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pStep, name](auto obj) {
                return obj->getStepOfPose(pStep, name);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressCountdownOfPose(uint32_t* pCountdown,
        const char* name, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pCountdown, name](auto obj) {
                return obj->getCountdownOfPose(pCountdown, name);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressProgressOfPose(uint32_t* pProgress,
        const char* name, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pProgress, name](auto obj) {
                return obj->getProgressOfPose(pProgress, name);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressStepOfCurrentPose(uint32_t* pStep,
        char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pStep, name, pLenOfName](auto obj) {
                return obj->getStepOfCurrentPose(pStep, name, pLenOfName);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressCountdownOfCurrentPose(uint32_t* pCountdown,
        char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pCountdown, name, pLenOfName](auto obj) {
                return obj->getCountdownOfCurrentPose(pCountdown, name, pLenOfName);
            });
    }

    EMCPError CMCPCalibrateMotionProgress::Manager::GetCalibrateMotionProgressProgressOfCurrentPose(uint32_t* pProgress,
        char* name, uint32_t* pLenOfName, MCPCalibrateMotionProgressHandle_t handle_)
    {
        return run(handle_,
            [pProgress, name, pLenOfName](auto obj) {
                return obj->getProgressOfCurrentPose(pProgress, name, pLenOfName);
            });
    }

    MCPCalibrateMotionProgressHandle_t CMCPCalibrateMotionProgress::Manager::registerCalibrateMotionProgress(std::weak_ptr<CMCPCalibrateMotionProgress> calibrateMotionProgress)
    {
        return insert(calibrateMotionProgress);
    }

    CMCPCalibrateMotionProgress::CMCPCalibrateMotionProgress()
        : _handle(0)
    {}

    CMCPCalibrateMotionProgress::~CMCPCalibrateMotionProgress()
    {}

    MCPCalibrateMotionProgressHandle_t CMCPCalibrateMotionProgress::handle()
    {
        if (_handle == 0) {
            _handle = Manager::get()->registerCalibrateMotionProgress(shared_from_this());
        }
        return _handle;
    }

    void CMCPCalibrateMotionProgress::onPreparePosesMessage(const nlohmann::json& json_)
    {
        auto iter = json_.find("Poses");
        if (iter != json_.end()) {
            const auto& poses_ = iter.value();
            decltype(_vPose) vPose;
            decltype(_vCalibratingProgress) vCalibratingProgress;
            vPose.reserve(poses_.size());
            vCalibratingProgress.reserve(poses_.size());
            for (const auto& pose : poses_) {
                vPose.push_back(pose.get<std::string>());
                vCalibratingProgress.push_back(std::make_shared<CalibratingProgress>());
            }
            std::lock_guard<std::mutex> lockPoses(_mutexPoses);
            _vPose.swap(vPose);
            _vCalibratingProgress.swap(vCalibratingProgress);
        }
        else {
            throw std::runtime_error("");
        }
    }

    void CMCPCalibrateMotionProgress::onPreparePoseMessage(const nlohmann::json& json_)
    {
        auto iterp = json_.find("Pose");
        if (iterp != json_.end()) {
            auto iterc = json_.find("Countdown");
            if (iterc != json_.end()) {
                std::lock_guard<std::mutex> lockPoses(_mutexPoses);
                auto iter = std::find(_vPose.begin(), _vPose.end(),
                    iterp.value().get<std::string>());
                if (iter != _vPose.end()) {
                    auto index = std::distance(_vPose.begin(), iter);
                    _vCalibratingProgress[index]->_countdonw = iterc.value().get<int>();
                    _vCalibratingProgress[index]->_step = CalibrateMotionProgressStep_Countdown;
                    _current.store(index);
                }
                else {
                    throw std::runtime_error("");
                }
            }
            else {
                throw std::runtime_error("");
            }
        }
        else {
            throw std::runtime_error("");
        }
    }

    void CMCPCalibrateMotionProgress::onPoseCollectMessage(const nlohmann::json& json_)
    {
        auto iterp = json_.find("Pose");
        if (iterp != json_.end()) {
            auto iterc = json_.find("Progress");
            if (iterc != json_.end()) {
                std::lock_guard<std::mutex> lockPoses(_mutexPoses);
                auto iter = std::find(_vPose.begin(), _vPose.end(),
                    iterp.value().get<std::string>());
                if (iter != _vPose.end()) {
                    auto index = std::distance(_vPose.begin(), iter);
                    _vCalibratingProgress[index]->_progress = iterc.value().get<int>();
                    _vCalibratingProgress[index]->_step = CalibrateMotionProgressStep_Progress;
                    _current.store(index);
                }
                else {
                    throw std::runtime_error("");
                }
            }
            else {
                throw std::runtime_error("");
            }
        }
        else {
            throw std::runtime_error("");
        }
    }

    void CMCPCalibrateMotionProgress::update(const nlohmann::json& json_)
    {
        auto iter = json_.find("ExtraType");
        if (iter != json_.end()) {
            using ProgressHandle = void(CMCPCalibrateMotionProgress::*)(const nlohmann::json&);
            const static std::map<std::string, ProgressHandle> mapProgressHandles = {
                {"PreparePoses", &CMCPCalibrateMotionProgress::onPreparePosesMessage},
                {"PreparePose", &CMCPCalibrateMotionProgress::onPreparePoseMessage},
                {"PoseCollect", &CMCPCalibrateMotionProgress::onPoseCollectMessage},
            };
            auto iterm = mapProgressHandles.find(iter->get<std::string>());
            if (iterm != mapProgressHandles.end()) {
                (this->*iterm->second)(json_);
            }
            else {
                throw std::runtime_error("");
            }
        }
        else {
            throw std::runtime_error("");
        }

    }

    EMCPError CMCPCalibrateMotionProgress::getCountOfSupportPoses(uint32_t* pCount)
    {
        if (nullptr != pCount) {
            std::lock_guard<std::mutex> lock(_mutexPoses);
            *pCount = _vPose.size();
            return Error_None;
        }
        else {
            return Error_InvalidParameter;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getNameOfSupportPose(char* name, uint32_t* pLenOfName, uint32_t index)
    {
        if (nullptr != name && nullptr != pLenOfName && *pLenOfName > 0) {
            std::lock_guard<std::mutex> lock(_mutexPoses);
            if (index >= 0 && index < _vPose.size()) {
                const auto& pose = _vPose[index];
                if (*pLenOfName >= pose.size()) {
                    *pLenOfName = pose.size();
                    ::memcpy(name, pose.data(), pose.size());
                    return Error_None;
                }
                else {

                    return Error_InvalidParameter;
                }
            }
            else {
                return Error_InvalidParameter;
            }
        }
        else if (nullptr == name && nullptr != pLenOfName && *pLenOfName == 0) {
            std::lock_guard<std::mutex> lock(_mutexPoses);
            if (index >= 0 && index < _vPose.size()) {
                *pLenOfName = _vPose[index].size();
                return Error_None;
            }
            else {
                return Error_InvalidParameter;
            }
        }
        else {
            return Error_InvalidParameter;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getStepOfPose(uint32_t* pStep, const char* name)
    {
        std::lock_guard<std::mutex> lock(_mutexPoses);
        auto iter = std::find(_vPose.begin(), _vPose.end(), name);
        if (iter != _vPose.end()) {
            return getStep(pStep, std::distance(_vPose.begin(), iter));
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getCountdownOfPose(uint32_t* pCountdown, const char* name)
    {
        std::lock_guard<std::mutex> lock(_mutexPoses);
        auto iter = std::find(_vPose.begin(), _vPose.end(), name);
        if (iter != _vPose.end()) {
            return getCountdown(pCountdown, std::distance(_vPose.begin(), iter));
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getProgressOfPose(uint32_t* pProgress, const char* name)
    {
        std::lock_guard<std::mutex> lock(_mutexPoses);
        auto iter = std::find(_vPose.begin(), _vPose.end(), name);
        if (iter != _vPose.end()) {
            return getProgress(pProgress, std::distance(_vPose.begin(), iter));
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getPose(char* name, uint32_t* pLenOfName, int current)
    {
        if (nullptr != name && nullptr != pLenOfName && *pLenOfName > 0) {
            const auto& pose = _vPose[current];
            if (*pLenOfName >= pose.size()) {
                ::memcpy(name, pose.data(), pose.size());
                return Error_None;
            }
            else {
                *pLenOfName = pose.size();
                return Error_InvalidParameter;
            }
        }
        else if (nullptr == name && nullptr != pLenOfName && *pLenOfName == 0) {
            *pLenOfName = _vPose[current].size();
            return Error_None;
        }
        else {
            return Error_InvalidParameter;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getStep(uint32_t* pStep, int current)
    {
        if (nullptr != pStep) {
            auto step = _vCalibratingProgress[current]->_step.load();
            if (step >= 0) {
                *pStep = step;
                return Error_None;
            }
            else {
                return Error_NoneMessage;
            }
        }
        else {
            return Error_None;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getCountdown(uint32_t* pCountdown, int current)
    {
        if (nullptr != pCountdown) {
            auto countdown = _vCalibratingProgress[current]->_countdonw.load();
            if (countdown >= 0) {
                *pCountdown = countdown;
                return Error_None;
            }
            else {
                return Error_NoneMessage;
            }
        }
        else {
            return Error_None;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getProgress(uint32_t* pProgress, int current)
    {
        if (nullptr != pProgress) {
            auto progress = _vCalibratingProgress[current]->_progress.load();
            if (progress >= 0) {
                *pProgress = progress;
                return Error_None;
            }
            else {
                return Error_NoneMessage;
            }
        }
        else {
            return Error_None;
        }
    }

    EMCPError CMCPCalibrateMotionProgress::getStepOfCurrentPose(uint32_t* pStep, char* name, uint32_t* pLenOfName)
    {
        return getInfoOfCurrentPose([this, pStep](int current_) {
            return getStep(pStep, current_);
            }, name, pLenOfName);
    }

    EMCPError CMCPCalibrateMotionProgress::getCountdownOfCurrentPose(uint32_t* pCountdown, char* name, uint32_t* pLenOfName)
    {
        return getInfoOfCurrentPose([this, pCountdown](int current_) {
            return getCountdown(pCountdown, current_);
            }, name, pLenOfName);
    }

    EMCPError CMCPCalibrateMotionProgress::getProgressOfCurrentPose(uint32_t* pProgress, char* name, uint32_t* pLenOfName)
    {
        return getInfoOfCurrentPose([this, pProgress](int current_) {
            return getProgress(pProgress, current_);
            }, name, pLenOfName);
    }
}