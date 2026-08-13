#pragma once
#include <nlohmann/json.hpp>

namespace MocapApi {
    struct JSON_MESSAGE 
    {
        JSON_MESSAGE() 
            : _json()
        {}

        explicit JSON_MESSAGE(std::shared_ptr<const nlohmann::json> json_) : _json(json_){}

        ~JSON_MESSAGE() 
        {}


        JSON_MESSAGE(const JSON_MESSAGE & other) = delete;
                
        JSON_MESSAGE& operator= (const JSON_MESSAGE & other) = delete;
                
        JSON_MESSAGE(JSON_MESSAGE && other) = delete;
                
        JSON_MESSAGE& operator= (JSON_MESSAGE && other) = delete;

        std::shared_ptr<const nlohmann::json> _json;
    };

    class AbstractJsonHandler 
    {
    public:
        virtual void operator()(JSON_MESSAGE & json_message) = 0;

    protected:

        AbstractJsonHandler(const AbstractJsonHandler & other) = delete;
                
        AbstractJsonHandler& operator= (const AbstractJsonHandler & other) = delete;
                
        AbstractJsonHandler(AbstractJsonHandler && other) = delete;
                
        AbstractJsonHandler& operator= (AbstractJsonHandler && other) = delete;

        AbstractJsonHandler() = default;

        virtual ~AbstractJsonHandler() = default;
    };
}