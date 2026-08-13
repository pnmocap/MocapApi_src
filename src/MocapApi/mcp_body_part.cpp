#include "mcp_body_part.h"
#include "mcp_sensor_module.h"

namespace MocapApi {

    CMCPBodyPart::Manager::Manager() 
    {}

    CMCPBodyPart::Manager::~Manager() 
    {}

    CMCPBodyPart::Manager * CMCPBodyPart::Manager::get() 
    {
        static Manager sInstance;
        return &sInstance;
    }

    MCPBodyPartHandle_t CMCPBodyPart::Manager::reigsterObject(std::weak_ptr<CMCPBodyPart> obj) 
    {
        return insert(obj);
    }

    EMCPError CMCPBodyPart::Manager::GetJointPosition(float * x, float * y, float * z,
        MCPBodyPartHandle_t bodyPartHandle) 
    {
        return run(bodyPartHandle, 
            [&](auto obj) {
            return obj->getPosition(x, y, z);
        });
    }

    EMCPError CMCPBodyPart::Manager::GetJointDisplacementSpeed(float * x, float * y, float * z,
        MCPBodyPartHandle_t bodyPartHandle) 
    {
        return run(bodyPartHandle, 
            [&](auto obj) {
            return obj->getDisplacementSpeed(x, y, z);
        });
    }

    EMCPError CMCPBodyPart::Manager::GetBodyPartPosture(float * x, float * y, float * z, float * w,
        MCPBodyPartHandle_t bodyPartHandle) 
    {
        return run(bodyPartHandle, 
            [&](auto obj) {
            return obj->getPosture(x, y, z, w);
        });
    }

    CMCPBodyPart::CMCPBodyPart() 
        : _handle(0)
        , _package()
        , _iterator()
    {}

    CMCPBodyPart::~CMCPBodyPart() 
    {}

    MCPBodyPartHandle_t CMCPBodyPart::handle() 
    {
        if (0 == _handle) {
            _handle = Manager::get()->reigsterObject(weak_from_this());
        }
        return _handle;
    }

    EMCPError CMCPBodyPart::getPosition(float * x, float * y, float * z) 
    {
        if (_package) {
            if (_package->test(calc::Package::kBodyPartPosition)) {
                _iterator.getBodyPartPosition(x, y, z);
                return Error_None;
            }
            else {
                return Error_NoneMessage;
            }
        }
        else{
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPBodyPart::getDisplacementSpeed(float * x, float * y, float * z) 
    {
        if (_package) {
            if (_package->test(calc::Package::kBodyPartDisplacementSpeed)) {
                _iterator.getBodyPartDisplacementSpeed(x, y, z);
                return Error_None;
            }
            else {
                return Error_NoneMessage;
            }
        }
        else {
            return Error_NoneMessage;
        }
    }

    EMCPError CMCPBodyPart::getPosture(float * x, float * y, float * z, float * w) 
    {
        if (_package) {
            if (_package->test(calc::Package::kBodyPartPosture)) {
                _iterator.getBodyPartPosture(x, y, z, w);
                return Error_None;
            }
            else{
                return Error_NoneMessage;
            }
        }
        else {
            return Error_NoneMessage;
        }
    }

    void CMCPBodyPart::update(calc::Package::iterator iterator_,
        std::shared_ptr<const calc::Package> package_) 
    {
        _iterator = iterator_;
        _package = package_;
    }
}