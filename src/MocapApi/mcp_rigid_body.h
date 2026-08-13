#pragma once

#include "MocapApi.h"
#include "bvh_application.h"
#include "handle_manager.hpp"

namespace MocapApi {

    class CoordinateSystem;

    class CMCPRigidBody 
        : public std::enable_shared_from_this<CMCPRigidBody>
    {
    public:
        explicit CMCPRigidBody(int id_);

        ~CMCPRigidBody();

        void update(std::size_t index, std::shared_ptr<const bvh::Package_V2> package_);

        MCPRigidBodyHandle_t handle();

        class Manager 
            : public IMCPRigidBody
            , public base::handle_manager<CMCPRigidBody, MCPRigidBodyHandle_t>
        {
        public:

            static Manager * get();

            EMCPError GetRigidBodyRotation(float * x, float * y, float * z, float * w,
                MCPRigidBodyHandle_t ulRigidBodyHandle);
            
            EMCPError GetRigidBodyPosition(float * x, float * y, float * z,
                MCPRigidBodyHandle_t ulRigidBodyHandle);

            EMCPError GetRigidBodyStatus(int * status,
                MCPRigidBodyHandle_t ulRigidBodyHandle);

            EMCPError GetRigidBodyId(int * id,
                MCPRigidBodyHandle_t ulRigidBodyHandle);

            EMCPError GetRigidBodyJointTag(EMCPJointTag * jointTag_,
                MCPRigidBodyHandle_t ulRigidBodyHandle);

            EMCPError GetRigidBodyAxisAngle(float* x, float* y, float* z, float* angle,
                MCPRigidBodyHandle_t ulRigidBodyHandle) override;

            EMCPError GetRigidBodyType(uint32_t* type,
                MCPRigidBodyHandle_t ulRigidBodyHandle) override;

            EMCPError GetRigidBodyName(const char** name,
                MCPRigidBodyHandle_t ulRigidBodyHandle) override;

        private:
            Manager();

            ~Manager();

        };

        EMCPError getRigidBodyRotation(float * x, float * y, float * z, float * w) const;

        EMCPError getRigidBodyTransformation(float * x, float * y, float * z) const;

        EMCPError getRigidBodieStatus(int * status);

        EMCPError getRigidBodyId(int * id_);

        EMCPError getRigidBodyJointTag(EMCPJointTag * jointTag_);

        EMCPError getRigidBodyType(uint32_t* type) const;
        EMCPError getRigidBodyName(const char** name) const;

        void setCoordinateSystem(std::shared_ptr<CoordinateSystem> coordinateSystem) 
        {
            _coordinateSystem = coordinateSystem;
        }

        CMCPRigidBody(const CMCPRigidBody & other) = delete;
                
        CMCPRigidBody& operator= (const CMCPRigidBody & other) = delete;
                
        CMCPRigidBody(CMCPRigidBody && other) = delete;
                
        CMCPRigidBody& operator= (CMCPRigidBody && other) = delete;

    private:
        const int _id;
        std::size_t _index;
        std::shared_ptr<const bvh::Package_V2> _package;
        MCPRigidBodyHandle_t _handle;
        std::shared_ptr<CoordinateSystem> _coordinateSystem;
    };
}