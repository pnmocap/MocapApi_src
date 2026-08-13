#include "mcp_render_settings.h"
#include <cassert>
#include <iterator>

namespace MocapApi {

    std::shared_ptr<CMCPRenderSettings> CMCPRenderSettings::create_unity3d_Render_Settings()
    {
        auto renderSettings = std::make_shared<CMCPRenderSettings>();
        renderSettings->_upVector = EMCPUpVector::UpVector_YAxis;
        renderSettings->_upVectorSign = 1;
        renderSettings->_frontVector = EMCPFrontVector::FrontVector_ParityEven;
        renderSettings->_frontVectorSign = 1;
        renderSettings->_coordSystem = EMCPCoordSystem::CoordSystem_LeftHanded;
        renderSettings->_rotatingDirection = EMCPRotatingDirection::RotatingDirection_Clockwise;
        renderSettings->_unit = EMCPUnit::Uint_Meter;
        return renderSettings;
    }

    std::shared_ptr<CMCPRenderSettings> CMCPRenderSettings::create_unreal4_Render_Settings()
    {
        auto renderSettings = std::make_shared<CMCPRenderSettings>();
        renderSettings->_upVector = EMCPUpVector::UpVector_ZAxis;
        renderSettings->_upVectorSign = 1;
        renderSettings->_frontVector = EMCPFrontVector::FrontVector_ParityEven;
        renderSettings->_frontVectorSign = 1;
        renderSettings->_coordSystem = EMCPCoordSystem::CoordSystem_LeftHanded;
        renderSettings->_rotatingDirection = EMCPRotatingDirection::RotatingDirection_Clockwise;
        renderSettings->_unit = EMCPUnit::Unit_Centimeter;
        return renderSettings;
    }

    CMCPRenderSettings::Manager::Manager() 
        : _objects()
    {
        _objects.push_back(std::make_shared<CMCPRenderSettings>());
        _objects.push_back(create_unreal4_Render_Settings());
        _objects.push_back(create_unity3d_Render_Settings());
    }

    CMCPRenderSettings::Manager::~Manager() 
    {}

    EMCPError CMCPRenderSettings::Manager::CreateRenderSettings(MCPRenderSettingsHandle_t * pRenderSettings) 
    {
        auto renderSettings = std::make_shared<CMCPRenderSettings>();
        _objects.push_back(renderSettings);
        *pRenderSettings = insert(renderSettings);
        return Error_None;
    }

    EMCPError CMCPRenderSettings::Manager::GetPreDefRenderSettings(EMCPPreDefinedRenderSettings preDefinedRenderSettings,
        MCPRenderSettingsHandle_t * pRenderSettings) 
    {
        auto index = static_cast<uint32_t>(preDefinedRenderSettings);
        if (index < PreDefinedRenderSettings_Count) {
            auto iter_obj = _objects.begin();
            std::advance(iter_obj, index);
            *pRenderSettings = (*this)[*iter_obj];
            return Error_None;
        }
        else {
            return Error_InvalidParameter;
        }
    }

    EMCPError CMCPRenderSettings::Manager::SetUpVector(EMCPUpVector upVector, int sign,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            obj->_upVector = upVector;
            obj->_upVectorSign = sign;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::GetUpVector(EMCPUpVector * pUpVector, int * sign,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            *pUpVector = obj->_upVector;
            *sign = obj->_upVectorSign;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::SetFrontVector(EMCPFrontVector frontVector, int sign,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            obj->_frontVector = frontVector;
            obj->_frontVectorSign = sign;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::GetFrontVector(EMCPFrontVector * pFrontVector, int * sign,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            *pFrontVector = obj->_frontVector;
            *sign = obj->_frontVectorSign;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::SetCoordSystem(EMCPCoordSystem coordSystem,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            obj->_coordSystem = coordSystem;
            return Error_None;
        });
    }
    EMCPError CMCPRenderSettings::Manager::GetCoordSystem(EMCPCoordSystem * pCoordSystem,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            *pCoordSystem = obj->_coordSystem;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::SetRotatingDirection(EMCPRotatingDirection rotatingDirection,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            obj->_rotatingDirection = rotatingDirection;
            return Error_None;
        });
    }
    EMCPError CMCPRenderSettings::Manager::GetRotatingDirection(EMCPRotatingDirection * pRotatingDirection,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            *pRotatingDirection = obj->_rotatingDirection;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::SetUnit(EMCPUnit mcpUnit,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            obj->_unit = mcpUnit;
            return Error_None;
        });
    }
    EMCPError CMCPRenderSettings::Manager::GetUnit(EMCPUnit * mcpUnit,
        MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [&](auto obj) {
            *mcpUnit = obj->_unit;
            return Error_None;
        });
    }

    EMCPError CMCPRenderSettings::Manager::DestroyRenderSettings(MCPRenderSettingsHandle_t renderSettings) 
    {
        return run(renderSettings, 
            [this](auto obj) {
            return destroyObject(obj);
        });
    }

    EMCPError CMCPRenderSettings::Manager::destroyObject(std::shared_ptr<CMCPRenderSettings> obj) 
    {
        auto iter = std::find(_objects.begin(), _objects.end(), obj);
        assert(iter != _objects.end());
        _objects.erase(iter);
        return Error_None;
    }

    CMCPRenderSettings::Manager *CMCPRenderSettings::Manager::get() 
    {
        static Manager sManager;

        return &sManager;
    }

    CMCPRenderSettings::CMCPRenderSettings() 
        : _upVector(UpVector_YAxis)
        , _upVectorSign(1)
        , _frontVector(FrontVector_ParityEven)
        , _frontVectorSign(1)
        , _coordSystem(CoordSystem_RightHanded)
        , _rotatingDirection(RotatingDirection_CounterClockwise)
        , _unit(Unit_Centimeter)
    {
    }

    CMCPRenderSettings::CMCPRenderSettings(const CMCPRenderSettings & other) 
        : _upVector(other._upVector)
        , _upVectorSign(other._upVectorSign)
        , _frontVector(other._frontVector)
        , _frontVectorSign(other._frontVectorSign)
        , _coordSystem(other._coordSystem)
        , _rotatingDirection(other._rotatingDirection)
        , _unit(other._unit)
    {}

    CMCPRenderSettings::~CMCPRenderSettings() 
    {}
}