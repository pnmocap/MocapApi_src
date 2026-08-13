#include "mcp_alice_hub.h"

namespace MocapApi {
    alice::AliceDataBus* CMCPAliceHub::Manager::get() 
    {
        return MocapApi::alice::Manager::get()->getAliceDataBus();
    }
}