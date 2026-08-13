#pragma once
#include "mcp_alice_data.h"

namespace MocapApi {
    class CMCPAliceHub 
    {
    public:
        class Manager 
        {
        public:
            static alice::AliceDataBus* get();

            Manager() = delete;

            ~Manager() = delete;

            Manager(const Manager & other) = delete;
                    
            Manager& operator= (const Manager & other) = delete;
                    
            Manager(Manager && other) = delete;
                    
            Manager& operator= (Manager && other) = delete;
        };

        CMCPAliceHub() = delete;

        ~CMCPAliceHub() = delete;
        
        CMCPAliceHub(const CMCPAliceHub & other) = delete;
                
        CMCPAliceHub& operator= (const CMCPAliceHub & other) = delete;
                
        CMCPAliceHub(CMCPAliceHub && other) = delete;
                
        CMCPAliceHub& operator= (CMCPAliceHub && other) = delete;
    };
}