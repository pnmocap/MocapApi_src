#pragma once

#include <cstdint>
#include <unordered_map>
#include <string>

namespace MocapApi{

    struct C_INTERFACE_ITEM
    {
        template<typename _Ty>
        C_INTERFACE_ITEM(uint32_t major, uint32_t minor, const _Ty & val)
            : _minor(minor)
            , _major(major)
            , _obj(reinterpret_cast<const void* >(&val))
        {}
        const uint32_t _minor;
        const uint32_t _major;
        const void * _obj;
    };

    struct CPP_INTERFACE_ITEM 
    {
        using GetInterface = void* (*)();

        template<typename Fn>
        CPP_INTERFACE_ITEM(uint32_t major, uint32_t minor, Fn fn)
            : _minor(minor)
            , _major(major)
            , _pfGetInterface(reinterpret_cast<GetInterface>(fn))
        {}

        const uint32_t _minor;
        const uint32_t _major;
        const GetInterface _pfGetInterface;
    };
    
    extern const std::unordered_map<std::string, C_INTERFACE_ITEM> kCInterfaceMap;
    extern const std::unordered_map<std::string, CPP_INTERFACE_ITEM> kCPPInterfaceMap;

}