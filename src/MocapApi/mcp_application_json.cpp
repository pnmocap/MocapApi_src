#include "mcp_application.h"
#include "bidirection.h"
#include <cassert>
#include "json_message.hpp"
#include "DataDefine.h"
#include "debug.h"

namespace MocapApi {

    bool parseJson(const bidirection::Message & msg, JSON_MESSAGE & json_message) 
    {
        std::string_view bytes(reinterpret_cast<const char*>(msg._contents), msg._contentsSize);
        try {
          json_message._json = std::make_shared<nlohmann::json>(nlohmann::json::parse(bytes));
        }
        catch (const nlohmann::json::exception& /*jsonException*/) {
            return false;
        }
        return true;
    }

    ssize_t CMCPApplication::handleBidirectionMessage(const bidirection::Message & msg) 
    {
        JSON_MESSAGE json_message;
        if (parseJson(msg, json_message)) {
            auto iterF = json_message._json->find("Type");
            if (iterF != json_message._json->end()) {
                if (iterF.value().type() == nlohmann::detail::value_t::string) {
                    const auto & type_ = iterF.value().get<std::string>();
                    auto iterH = _jsonHandlers.find(type_);
                    if (iterH != _jsonHandlers.end()) {
                        (*iterH->second)(json_message);
                    }
                    else {
                        debug::log::get()->error("None message handler with \"{}\" Type.!", type_);
                    }
                }
                else {
                    debug::log::get()->error("The Type field of bidirection message is not a string type.!");
                }
            }
            else {
                _configApplication->parse(json_message);
                _recvConfig = true;
            }
            return msg.size();
        }
        else {
            debug::log::get()->error("BidirectionMessage parse json error.");
            return 1;
        }
    }

    ssize_t CMCPApplication::handleBidirectionMessage(const Buffer& buf)
    {
        ssize_t sizeHandled = 1;
        auto & msg = static_cast<const bidirection::Message&>(buf[0]);
        if (msg._subTag == bidirection::kJsonTag) {
            if (msg.size() <= buf.size()) {
                if (msg.checkTail()) {
                    sizeHandled = handleBidirectionMessage(msg);
                }
            }
            else {
                sizeHandled = 0;
            }
        }
        return sizeHandled;
    }
}