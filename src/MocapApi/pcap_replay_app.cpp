#include "pcap_replay_app.h"

#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "alice_protocal.h"
#include "bidirection.h"
#include "bvh_application.h"
#include "calc_package.h"
#include "timecode_dec.h"
#include "tracker_application.h"

namespace MocapApi {

PcapReplayApp::PcapReplayApp()
    : PcapReplayApp("bvh_replay_log.csv") {}

PcapReplayApp::PcapReplayApp(const std::string& logPath) {
    _logFile = fopen(logPath.c_str(), "w");
    if (_logFile) {
        fprintf(_logFile, "LocalTime,PacketTimestamp_us,Version,AvatarIndex,AvatarName,FrameIndex,TimecodeType,Timecode\n");
        fflush(_logFile);
    }
}

PcapReplayApp::~PcapReplayApp() {
    if (_logFile) {
        fclose(_logFile);
        _logFile = nullptr;
    }
}

bool PcapReplayApp::replay(const std::string& filePath) {
    FILE* fp = fopen(filePath.c_str(), "rb");
    if (!fp) {
        return false;
    }

    while (true) {
        uint64_t timestampUs = 0;
        uint32_t payloadLen  = 0;

        if (fread(&timestampUs, sizeof(timestampUs), 1, fp) != 1) break;
        if (fread(&payloadLen,  sizeof(payloadLen),  1, fp) != 1) break;

        std::vector<uint8_t> payload(payloadLen);
        if (fread(payload.data(), 1, payloadLen, fp) != payloadLen) break;

        dispatchPayload(timestampUs, payload);
    }

    fclose(fp);
    return true;
}

void PcapReplayApp::dispatchPayload(uint64_t timestampUs,
                                    const std::vector<uint8_t>& payload) {
    if (payload.size() < sizeof(uint16_t)) {
        return;
    }

    uint16_t beginTag = 0;
    memcpy(&beginTag, payload.data(), sizeof(uint16_t));

    switch (beginTag) {
        case bvh::kBvh1Tag:
            handleBvhPacket(timestampUs, payload);
            break;
        case tracker::kTracker1Tag:
            handleTrackerPacket(timestampUs, payload);
            break;
        case bidirection::kBeginTag:
            handleBidirectionPacket(timestampUs, payload);
            break;
        case alice::MocapBeginTag:
            handleAlicePacket(timestampUs, payload);
            break;
        case calc::kCalcBeginTag:
            handleCalcPacket(timestampUs, payload);
            break;
        default:
            handleUnknownPacket(timestampUs, beginTag, payload);
            break;
    }
}

// kV2_1_0_3: version threshold at which TimecodeSubframe flags are valid
// (mirrors the local constant in mcp_avatar.cpp)
static const DataVersion kV2_1_0_3_local(2, 1, 0, 3);

void PcapReplayApp::handleBvhPacket(uint64_t timestampUs,
                                     const std::vector<uint8_t>& payload) {
    if (payload.size() < sizeof(bvh::BVH_PIPE_DATA_FRAME)) {
        return;
    }

    // Convert Unix timestamp (µs) to local wall-clock time string
    time_t secs = static_cast<time_t>(timestampUs / 1000000u);
    uint32_t usec = static_cast<uint32_t>(timestampUs % 1000000u);
    char timeBuf[32] = {};
    struct tm* lt = localtime(&secs);
    if (lt) {
        snprintf(timeBuf, sizeof(timeBuf), "%04d-%02d-%02d %02d:%02d:%02d.%06u",
                 lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
                 lt->tm_hour, lt->tm_min, lt->tm_sec, usec);
    } else {
        snprintf(timeBuf, sizeof(timeBuf), "%" PRIu64, timestampUs);
    }

    // DataVersion sits at the same offset in every frame type
    const auto* base = reinterpret_cast<const bvh::BVH_PIPE_DATA_FRAME*>(payload.data());
    const DataVersion& ver = base->DataVersion;

    char verBuf[16] = {};
    snprintf(verBuf, sizeof(verBuf), "%u.%u.%u.%u",
             ver._version._major, ver._version._minor,
             ver._version._revision, ver._version._build);

    uint32_t avatarIndex = base->AvatarIndex;
    char avatarName[33] = {};
    memcpy(avatarName, base->AvatarName, 32);

    uint32_t frameIndex = 0;
    char tcTypeBuf[8] = "NONE";  // timecode type label
    char tcBuf[64]    = "N/A";   // decoded timecode value

    if (ver._version._major == 3) {
        // ── V3 (BVH_PIPE_DATA_FRAME_V_3) ──────────────────────────────────
        // TimecodeType field explicitly identifies the type.
        if (payload.size() < sizeof(bvh::BVH_PIPE_DATA_FRAME_V_3)) {
            return;
        }
        const auto* hdr = reinterpret_cast<const bvh::BVH_PIPE_DATA_FRAME_V_3*>(payload.data());
        frameIndex = hdr->FrameIndex;

        if (hdr->WithTimecode) {
            switch (hdr->TimecodeType) {
                case 0: {  // SMPTE — getPostureTimeCode (5-param decode_time_code)
                    snprintf(tcTypeBuf, sizeof(tcTypeBuf), "SMPTE");
                    uint32_t h, m, s, f, r;
                    if (decode_time_code(&h, &m, &s, &f, &r,
                                        static_cast<uint32_t>(hdr->Timecode)) == Error_None) {
                        snprintf(tcBuf, sizeof(tcBuf), "%02u:%02u:%02u:%02u @%u", h, m, s, f, r);
                    }
                    break;
                }
                case 1: {  // System time — getAvatarPostureTime (4-param decode_time_code)
                    snprintf(tcTypeBuf, sizeof(tcTypeBuf), "SYS");
                    uint32_t h, m, s, ms;
                    if (decode_time_code(&h, &m, &s, &ms,
                                        static_cast<uint32_t>(hdr->Timecode)) == Error_None) {
                        snprintf(tcBuf, sizeof(tcBuf), "%02u:%02u:%02u.%03u", h, m, s, ms);
                    }
                    break;
                }
                case 2: {  // PTP — getAvatarPosturePtpTime: lo32=seconds, hi32=nanoseconds
                    snprintf(tcTypeBuf, sizeof(tcTypeBuf), "PTP");
                    const uint32_t* p = reinterpret_cast<const uint32_t*>(&hdr->Timecode);
                    snprintf(tcBuf, sizeof(tcBuf), "%u.%09u", p[0], p[1]);
                    break;
                }
                default:
                    snprintf(tcTypeBuf, sizeof(tcTypeBuf), "UNK");
                    snprintf(tcBuf, sizeof(tcBuf), "%" PRIu64, hdr->Timecode);
                    break;
            }
        }

    } else if (ver >= bvh::kV1_1_0_0) {
        // ── V2 / V2-EX (BVH_PIPE_DATA_FRAME_EX) ───────────────────────────
        // TimecodeSubframe bit31 is the type flag (available from kV2_1_0_3):
        //   bit31 = 1 → Timecode field holds system time  (getAvatarPostureTime)
        //   bit31 = 0 → Timecode field holds SMPTE        (getPostureTimeCode)
        if (payload.size() < sizeof(bvh::BVH_PIPE_DATA_FRAME_EX)) {
            return;
        }
        const auto* hdr = reinterpret_cast<const bvh::BVH_PIPE_DATA_FRAME_EX*>(payload.data());
        frameIndex = hdr->FrameIndex;

        const bool isSysTime = (ver >= kV2_1_0_3_local) &&
                               (hdr->TimecodeSubframe & 0x80000000u);
        if (isSysTime) {
            // System time: decode_time_code(4-param) → H:M:S.ms
            snprintf(tcTypeBuf, sizeof(tcTypeBuf), "SYS");
            uint32_t h, m, s, ms;
            if (decode_time_code(&h, &m, &s, &ms, hdr->Timecode) == Error_None) {
                snprintf(tcBuf, sizeof(tcBuf), "%02u:%02u:%02u.%03u", h, m, s, ms);
            }
        } else {
            // SMPTE: decode_time_code(5-param) → H:M:S:F @rate
            // Returns Error_NoneMessage when Timecode == 0 (no timecode)
            snprintf(tcTypeBuf, sizeof(tcTypeBuf), "SMPTE");
            uint32_t h, m, s, f, r;
            if (decode_time_code(&h, &m, &s, &f, &r, hdr->Timecode) == Error_None) {
                snprintf(tcBuf, sizeof(tcBuf), "%02u:%02u:%02u:%02u @%u", h, m, s, f, r);
            } else {
                snprintf(tcBuf, sizeof(tcBuf), "N/A");
            }
        }

    }
    // ── V1 (< kV1_1_0_0): no FrameIndex or Timecode fields ──

    printf("[BVH] localTime=%-26s ver=%-9s avatar=[%u]%-32s frameIndex=%-6u tc_type=%-5s tc=%s\n",
           timeBuf, verBuf, avatarIndex, avatarName, frameIndex, tcTypeBuf, tcBuf);

    // CSV: LocalTime, PacketTimestamp_us, Version, AvatarIndex, AvatarName,
    //      FrameIndex, TimecodeType, Timecode
    if (_logFile) {
        fprintf(_logFile, "%s,%" PRIu64 ",%s,%u,%s,%u,%s,%s\n",
                timeBuf, timestampUs, verBuf,
                avatarIndex, avatarName,
                frameIndex, tcTypeBuf, tcBuf);
        fflush(_logFile);
    }
}

void PcapReplayApp::handleTrackerPacket(uint64_t /*timestampUs*/,
                                         const std::vector<uint8_t>& /*payload*/) {
    // TODO: handle tracker packet (tag 0xAAFF)
}

void PcapReplayApp::handleBidirectionPacket(uint64_t /*timestampUs*/,
                                             const std::vector<uint8_t>& /*payload*/) {
    // TODO: handle bidirection command/response packet (tag 0xD4DF)
}

void PcapReplayApp::handleAlicePacket(uint64_t /*timestampUs*/,
                                       const std::vector<uint8_t>& /*payload*/) {
    // TODO: handle Alice/ADTrans packet (tag 0xDCDF)
}

void PcapReplayApp::handleCalcPacket(uint64_t /*timestampUs*/,
                                      const std::vector<uint8_t>& /*payload*/) {
    // TODO: handle calc package packet (tag 0xDCCF)
}

void PcapReplayApp::handleUnknownPacket(uint64_t /*timestampUs*/, uint16_t /*tag*/,
                                         const std::vector<uint8_t>& /*payload*/) {
    // TODO: handle unrecognised begin-tag
}

}  // namespace MocapApi
