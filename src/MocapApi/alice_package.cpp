#include "alice_package.h"
using namespace MocapApi::alice;
using namespace alice;
using namespace libdu;

// 解析旧格式 RigidBodyDataItem_V1，转为 V2 写入 record，以兼容旧数据
void Parser::recv_buf_deal_rigidbody_v1(ADLayoutHeader* descrip, int& offset, const uint64_t& timestamp, RigidBodyDataCallback& callback)
{
    char* start = (char*)descrip + sizeof(ADLayoutHeader);
    if (callback)
    {
        auto loader = std::make_shared<RigidbodyPackage>();
        loader->_timestamp = timestamp;
        for (int i = 0; i < descrip->count; ++i)
        {
            auto* v1 = reinterpret_cast<RigidBodyDataItem_V1*>(start);
            RigidBodyDataItem_V2& record = loader->_record[v1->id];
            record.id = v1->id;
            record.pos = v1->pos;
            record.axisAngle = v1->axisAngle;
            memcpy(record.quat, v1->quat, sizeof(v1->quat));
            record.type = RigidBodyType_FromV1;  // 来自 V1，无 type/name，接口返回 NoneMessage
            memset(record.name, 0, sizeof(record.name));
            start += sizeof(RigidBodyDataItem_V1);
        }
        loader->_count = static_cast<size_t>(loader->_record.size());
        callback(loader);
    }
    offset += descrip->count * sizeof(RigidBodyDataItem_V1) + sizeof(ADLayoutHeader);
}

int Parser::unpack(const Buffer& buffer)
{
    if (buffer.size() > sizeof(ADTransHeader))
    {
        auto& hdr = static_cast<const ADTransHeader&>(buffer);

        if (isAliceFrame((void*)&hdr))
        {
            const char* data = (const char*)buffer.data(buffer.size());
            size_t len = buffer.size();
            auto header = reinterpret_cast<const ADTransHeader*>(data);
            if (len >= header->data_size + sizeof(ADTransHeader))
            {
                static int offset = 0;
                offset = sizeof(ADTransHeader);
                while (len > offset)
                {
                    ADLayoutHeader* descrip = reinterpret_cast<ADLayoutHeader*>((char*)data + offset);

                    if (descrip->type == PD_IMU && descrip->check == MocapSubCheckout)
                    {
                        recv_buf_deal<ImuPackage, IMUDataItem_V1>(descrip, offset, header->timestamp, _imuCallback);
                    }
                    else if (descrip->type == PD_RIGID_BODY && descrip->check == MocapSubCheckout)
                    {
                        // ADTransHeader::version={1,0,0,0} 时解析为 RigidBodyDataItem_V2
                        if (header->version.major == 1 && header->version.minor == 0)
                        {
                            recv_buf_deal<RigidbodyPackage, RigidBodyDataItem_V2>(descrip, offset, header->timestamp, _rigidbodyCallback);
                        }
                        else
                        {
                            // 保留 RigidBodyDataItem_V1 解析，兼容旧数据（按 V1 格式读入后转为 V2 存储）
                            recv_buf_deal_rigidbody_v1(descrip, offset, header->timestamp, _rigidbodyCallback);
                        }
                    }
                    else if (descrip->type == PD_TRACKER_BODY && descrip->check == MocapSubCheckout)
                    {
                        if (descrip->version.major == 1 && descrip->version.minor == 2)
                        {
                            recv_buf_deal<TrackerPackage, TrackerDataItem_V2>(descrip, offset, header->timestamp, _trackerCallback);
                        }
                        else
                        {
                            recv_buf_deal<TrackerPackage, TrackerDataItem_V1>(descrip, offset, header->timestamp, _trackerCallback);
                        }
                    }
                    else if (descrip->type == PD_MARKER_BODY && descrip->check == MocapSubCheckout)
                    {
                        recv_buf_deal<MarkerPackage, MarkerDataItem_V1>(descrip, offset, header->timestamp, _markerCallback);
                    }
                    else
                        break;
                }

                return offset;
            }
            else {
                return 0;
            }
        }
        else
            return 1;
    }
    return 0;
}
