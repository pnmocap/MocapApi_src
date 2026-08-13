#pragma once
#include "mcp_alice_data.h"
namespace MocapApi {

    class CMCPPWR 
    {
    public:
        class Manager 
        {
        public:
            static alice::PWRDataStore* get();

            Manager() = delete;

            ~Manager() = delete;

            Manager(const Manager & other) = delete;
                    
            Manager& operator= (const Manager & other) = delete;
                    
            Manager(Manager && other) = delete;
                    
            Manager& operator= (Manager && other) = delete;
        };

        CMCPPWR() = delete;

        ~CMCPPWR() = delete;

        CMCPPWR(const CMCPPWR & other) = delete;
                
        CMCPPWR& operator= (const CMCPPWR & other) = delete;
                
        CMCPPWR(CMCPPWR && other) = delete;
                
        CMCPPWR& operator= (CMCPPWR && other) = delete;
    };
}