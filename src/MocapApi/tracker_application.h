#pragma once

#include <mutex>
#include <list>
#include <functional>
#include <map>
#include <iostream>
#include "MocapApi.h"
#include "DataDefine.h"
#include <src/libdu/base/uv_wrapper.h>
#include <src/MocapApi/render_system.h>
#include "MocapApi.h"

class TrackerDataSettings
{
public:
    static std::string trackerDataAddress;
    static MocapApi::EMCPUnit trackerDataUnit;
};

namespace MocapApi {

    struct JSON_MESSAGE;

    namespace tracker {

        enum {
			kTracker1Tag = 0xAAFF,
		    kTracker2Tag = 0xBBFF,
        };

        class TrackerBase
        {
        public:
            explicit TrackerBase();

            virtual ~TrackerBase();

            std::size_t size(void) const
            {
                return _size;
            }

            std::string getIPAddress()
            {
                return TrackerDataSettings::trackerDataAddress;
            }

            std::size_t messageSize(void) const
            {
                return _messageSize;
            }

            virtual bool init(const void* data, std::size_t size) = 0;

            virtual uint32_t trackerNum(void) const = 0;

            virtual const std::map< int, TrackerData> trackerDatas(void) const = 0;

            virtual const double timeCode(void) const = 0;

            MESSAGE* initWithPackage(const MESSAGE& frm)  const
            {
                auto frm_ = reinterpret_cast<MESSAGE*>(operator new (_messageSize));
                ::memcpy(frm_, &frm, _messageSize);

                return frm_;
            }

            TRACKER_PIPE_DATA_FRAME* initWithPackage(const TRACKER_PIPE_DATA_FRAME& frm)  const
            {
                auto frm_ = reinterpret_cast<TRACKER_PIPE_DATA_FRAME*>(operator new (_size));
                ::memcpy(frm_, &frm, _size);
                return frm_;
            }

            uint32_t avatarIndex(void) const
            {
                return 0xeeeeeeee;
            }

            std::size_t numberOfEntites() const
            {
                return trackerNum();
            }

        protected:
            std::size_t _size;
            std::size_t _messageSize;
        };

        class TrackerPackageT
        : public TrackerBase
        {
        public:
            explicit TrackerPackageT()
                : TrackerBase()
                , _data()
            {
            }

            ~TrackerPackageT()
            {
                if (nullptr != _data) {
                    operator delete(_data);
                }
            }

            bool init(const void* data, std::size_t size)
            {
                _size = calcSize(*reinterpret_cast<const TRACKER_PIPE_DATA_FRAME*>(data));
                if (_size <= size) {
                    _data = initWithPackage(*reinterpret_cast<const TRACKER_PIPE_DATA_FRAME*>(data));
                    return true;
                }
                else {
                    return false;
                }
            }

            bool initMessage(const void* data, std::size_t size)
            {
                return false;
            }

            uint32_t trackerNum(void) const
            {
                return _data->DataCount;
            }

            uint32_t rotation(void) const
            {
                return _data->Rotation;
            }

            const double timeCode(void) const
            {
                if (_data != nullptr)
                {
                    return _data->Timecode;
                }
                return 0.0;
            }

            const std::map< int, TrackerData> trackerDatas(void) const
            {
                std::map< int, TrackerData> trackerData_;
                int dataSize = sizeof(TrackerData);
                if (_data == nullptr)
                {
                    return trackerData_;
                }
                for (int i = 0; i < _data->DataCount; i++)
                {
                    TrackerData tmpData;

                    memcpy(&tmpData, _data->_data + i, dataSize);
                    trackerData_[tmpData._id] = tmpData;
                }
                return trackerData_;
            }

            const char* configMessage(void) const
            {
                return "";
            }

            int configLength(void) const
            {
                return 0;
            }

            static std::size_t calcSize(const MESSAGE& frame)
            {
                return 0;
            }

            static std::size_t calcSize(const TRACKER_PIPE_DATA_FRAME& frame)
            {
                return sizeof(TRACKER_PIPE_DATA_FRAME) + frame.DataCount * sizeof(TrackerData);
            }

        protected:
            TRACKER_PIPE_DATA_FRAME* _data;
        };

        class MessagePackage
            : public TrackerBase
        {
        public:
            explicit MessagePackage(std::shared_ptr<const JSON_MESSAGE> jsonMessage)
                : TrackerBase()
                , _jsonMessage(jsonMessage)
            {
            }

            ~MessagePackage()
            {
            }

            bool init(const void* data, std::size_t size)
            {
                return false;
            }

            uint32_t trackerNum(void) const
            {
                return 0;
            }

            uint32_t rotation(void) const
            {
                return 0;
            }

            const double timeCode(void) const
            {
                return 0.0;
            }

            const std::map< int, TrackerData> trackerDatas(void) const
            {
                std::map< int, TrackerData> trackerData_;
                return trackerData_;
            }

            const JSON_MESSAGE& message(void) const;

        protected:
            std::shared_ptr<const JSON_MESSAGE> _jsonMessage;
            std::string _messageData;
        };

        class TrackerPackage
            : public TrackerPackageT
        {
        public:

            TrackerPackage();

            ~TrackerPackage();

            bool init(const void* data, std::size_t size);

            const std::map< int, TrackerData>& getTrackerDatas() const;

        };


        using PackageArrivedCallback = std::function<void(std::shared_ptr<TrackerBase> package)>;

        class TrackerPackageParser
        {
        public:
            TrackerPackageParser(PackageArrivedCallback callback);

            ~TrackerPackageParser();

            int parse(const libdu::Buffer& buffer);

            void setAddressIP(std::string ip)
            {
                TrackerDataSettings::trackerDataAddress = ip;
            }

            std::string getAddress()
            {
                return TrackerDataSettings::trackerDataAddress;
            }

        private:
            PackageArrivedCallback _callback;
        };

        class ConfigPackageParser
        {
        public:

            explicit ConfigPackageParser(std::function<void(std::shared_ptr<MessagePackage>)> callback);

            ~ConfigPackageParser();

            void parse(JSON_MESSAGE & json_message);

        private:
            std::function<void(std::shared_ptr<MessagePackage>)> _callback;
        };
    }
}
