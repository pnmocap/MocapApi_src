#include "tracker_application.h"
#include <cassert>
#include <algorithm>
#include <src/libdu/libdu.h>
#include "json_message.hpp"

std::string TrackerDataSettings::trackerDataAddress = "";

namespace MocapApi {

    namespace tracker {

        namespace 
        {
            //双向通信
            const uint16_t kMessageBeginTag = 0xD4DF;
            const uint16_t kMessageEndTag = 0xE4DF;

            //以json为消息基础协议的subTag消息标记
            const uint32_t kMessageSubBeginTag = 0x004A;
            const uint32_t kkMessageSubEndTag = 0x004A;
        }
       

        TrackerBase::TrackerBase()
            : _size(0)
        {
        }

        TrackerBase::~TrackerBase()
        {
        }

        TrackerPackage::TrackerPackage()
        {
        }

        TrackerPackage::~TrackerPackage()
        {
        }

        bool TrackerPackage::init(const void* data, std::size_t size)
        {
            const TRACKER_PIPE_DATA_FRAME& tracker_ = *reinterpret_cast<const TRACKER_PIPE_DATA_FRAME*>(data);
            _size = tracker_.DataCount * sizeof(TrackerData) + sizeof(TRACKER_PIPE_DATA_FRAME);
            if (_size <= size) {
                _data = initWithPackage(tracker_);
                return true;
            }
            else {
                _size = 0;
                return false;
            }
        }

        const std::map< int, TrackerData>& TrackerPackage::getTrackerDatas() const
        {
            return trackerDatas();
        }

        TrackerPackageParser::TrackerPackageParser(PackageArrivedCallback callback)
            : _callback(callback)
        {
        }


        TrackerPackageParser::~TrackerPackageParser()
        {
        }


        namespace {
            auto create_package(const TRACKER_PIPE_DATA_FRAME& hdr)
            {
                std::shared_ptr<TrackerBase> frm = nullptr;
                frm = std::make_shared<TrackerPackage>();
                return frm;
            }
        }

        int TrackerPackageParser::parse(const libdu::Buffer& buffer)
        {
            int offset_ = 0;
            if ((buffer.size()) > sizeof(TRACKER_PIPE_DATA_FRAME)){
                auto & hdr = static_cast<const TRACKER_PIPE_DATA_FRAME&>(buffer);
                if (kTracker1Tag == hdr.TrackerHeaderToken1
                    && kTracker2Tag == hdr.TrackerHeaderToken2){
                    std::shared_ptr<TrackerBase> frm = create_package(hdr);
                    if (frm->init(buffer.data(buffer.size()), buffer.size())){
                        offset_ += frm->size();
                        _callback(frm);
                    }
                }
                else {
                    // error data
                    ++offset_;
                }
            }
            return offset_;
        }

        ConfigPackageParser::ConfigPackageParser(std::function<void(std::shared_ptr<MessagePackage>)> callback)
            : _callback(std::move(callback))
        {
        }


        ConfigPackageParser::~ConfigPackageParser()
        {
        }

        void ConfigPackageParser::parse(JSON_MESSAGE& json_message)
        {
            auto jsonMessage = std::make_shared<JSON_MESSAGE>();
            jsonMessage->_json = std::move(json_message._json);
            std::shared_ptr<MessagePackage> frm = std::make_shared<MessagePackage>(jsonMessage);
            _callback(frm);
        }

        const JSON_MESSAGE& MessagePackage::message(void) const
        {
            assert(nullptr != _jsonMessage);

            return *_jsonMessage;
        }
}
}