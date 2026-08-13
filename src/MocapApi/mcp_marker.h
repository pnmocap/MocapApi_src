#pragma once
#include "mcp_alice_data.h"
namespace MocapApi {
    class CMCPMarker 
    {
    public:
        class Manager
        {
        public:
            static alice::MarkerDataStore* get();

            Manager() = delete;

            ~Manager() = delete;

            Manager(const Manager & other) = delete;
                    
            Manager& operator= (const Manager & other) = delete;
                    
            Manager(Manager && other) = delete;
                    
            Manager& operator= (Manager && other) = delete;
        };

        CMCPMarker() = delete;

        ~CMCPMarker() = delete;

        CMCPMarker(const CMCPMarker & other) = delete;
                
        CMCPMarker& operator= (const CMCPMarker & other) = delete;
                
        CMCPMarker(CMCPMarker && other) = delete;
                
        CMCPMarker& operator= (CMCPMarker && other) = delete;
    };
}