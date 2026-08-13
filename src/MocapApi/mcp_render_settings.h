#pragma once
#include "MocapApi.h"
#include "handle_manager.hpp"
#include <list>

namespace MocapApi
{
    class CMCPRenderSettings
    {
    public:
        class Manager 
            : public IMCPRenderSettings
            , public base::handle_manager<CMCPRenderSettings, MCPRenderSettingsHandle_t>
        {
        public:

            static Manager * get();

            EMCPError CreateRenderSettings(MCPRenderSettingsHandle_t * pRenderSettings);

            EMCPError GetPreDefRenderSettings(EMCPPreDefinedRenderSettings preDefinedRenderSettings,
                MCPRenderSettingsHandle_t * pRenderSettings);

            EMCPError SetUpVector(EMCPUpVector upVector, int sign,
                MCPRenderSettingsHandle_t renderSettings);
            EMCPError GetUpVector(EMCPUpVector * pUpVector, int * sign,
                MCPRenderSettingsHandle_t renderSettings);

            EMCPError SetFrontVector(EMCPFrontVector frontVector, int sign,
                MCPRenderSettingsHandle_t renderSettings);
            EMCPError GetFrontVector(EMCPFrontVector * pFrontVector, int * sign,
                MCPRenderSettingsHandle_t renderSettings);

            EMCPError SetCoordSystem(EMCPCoordSystem coordSystem,
                MCPRenderSettingsHandle_t renderSettings);
            EMCPError GetCoordSystem(EMCPCoordSystem * pCoordSystem,
                MCPRenderSettingsHandle_t renderSettings);

            EMCPError SetRotatingDirection(EMCPRotatingDirection rotatingDirection,
                MCPRenderSettingsHandle_t renderSettings);
            EMCPError GetRotatingDirection(EMCPRotatingDirection * pRotatingDirection,
                MCPRenderSettingsHandle_t renderSettings);

            EMCPError SetUnit(EMCPUnit mcpUnit,
                MCPRenderSettingsHandle_t renderSettings);
            EMCPError GetUnit(EMCPUnit * mcpUnit,
                MCPRenderSettingsHandle_t renderSettings);

            EMCPError DestroyRenderSettings(MCPRenderSettingsHandle_t renderSettings);

        private:
            std::list<std::shared_ptr<CMCPRenderSettings>> _objects;

        private:

            Manager();

            ~Manager();

            EMCPError destroyObject(std::shared_ptr<CMCPRenderSettings> obj);
        };

        CMCPRenderSettings();

        ~CMCPRenderSettings();

        static std::shared_ptr<CMCPRenderSettings> create_unity3d_Render_Settings();

        static std::shared_ptr<CMCPRenderSettings> create_unreal4_Render_Settings();

    
        EMCPUpVector _upVector;
        int _upVectorSign;
        EMCPFrontVector _frontVector;
        int _frontVectorSign;
        EMCPCoordSystem _coordSystem;
        EMCPRotatingDirection _rotatingDirection;
        EMCPUnit _unit;

        CMCPRenderSettings(const CMCPRenderSettings & other);
                
        CMCPRenderSettings& operator= (const CMCPRenderSettings & other) = delete;
                
        CMCPRenderSettings(CMCPRenderSettings && other) = delete;
                
        CMCPRenderSettings& operator= (CMCPRenderSettings && other) = delete;
    };
}