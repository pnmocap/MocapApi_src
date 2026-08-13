#pragma once

#include "MocapApi.h"
#include "handle_manager.hpp"
#include "calc_package.h"

namespace MocapApi {
    class CMCPBodyPart 
        : public std::enable_shared_from_this<CMCPBodyPart>
    {
    public:

        CMCPBodyPart();

        ~CMCPBodyPart();

        MCPBodyPartHandle_t handle();

        EMCPError getPosition(float * x, float * y, float * z);

        EMCPError getDisplacementSpeed(float * x, float * y, float * z);

        EMCPError getPosture(float * x, float * y, float * z, float * w);

        void update(calc::Package::iterator iterator_,
            std::shared_ptr<const calc::Package> package_);
        
        class Manager 
            : public IMCPBodyPart
            , public base::handle_manager<CMCPBodyPart, MCPBodyPartHandle_t>
        {
        public:

            static Manager * get();

            MCPBodyPartHandle_t reigsterObject(std::weak_ptr<CMCPBodyPart> obj);

            EMCPError GetJointPosition(float * x, float * y, float * z,
                MCPBodyPartHandle_t bodyPartHandle);

            EMCPError GetJointDisplacementSpeed(float * x, float * y, float * z,
                MCPBodyPartHandle_t bodyPartHandle);

            EMCPError GetBodyPartPosture(float * x, float * y, float * z, float * w,
                MCPBodyPartHandle_t bodyPartHandle);

        private:

            Manager();

            ~Manager();
        };

        CMCPBodyPart(const CMCPBodyPart & other) = delete;
                
        CMCPBodyPart& operator= (const CMCPBodyPart & other) = delete;
                
        CMCPBodyPart(CMCPBodyPart && other) = delete;
                
        CMCPBodyPart& operator= (CMCPBodyPart && other) = delete;

    private:
        MCPBodyPartHandle_t _handle;
        std::shared_ptr<const calc::Package> _package;
        calc::Package::iterator _iterator;
    };
}