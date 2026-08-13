#include "mcp_pwr.h"
namespace MocapApi {
    alice::PWRDataStore* CMCPPWR::Manager::get() 
    {
        return MocapApi::alice::Manager::get()->getPWRStore();
    }
}