#include "mcp_marker.h"

namespace MocapApi {
    alice::MarkerDataStore* CMCPMarker::Manager::get() 
    {
        return alice::Manager::get()->getMarkerStore();
    }
}