#include "timecode_dec.h"
namespace MocapApi { 
EMCPError decode_time_code(uint32_t * hour, uint32_t * minute, uint32_t * second,
  uint32_t * frame, uint32_t * rate, uint32_t time_code) {
  if ( time_code != 0 ) {
  #pragma pack(push, 1)
    struct ltc_timecode_to_pc {
      uint32_t tc_frame_pos : 10;
      uint32_t tc_sec_pos : 6;
      uint32_t tc_min_pos : 6;
      uint32_t tc_hour_pos : 5;
      uint32_t tc_rate_pos : 5;
    };
  #pragma pack(pop)
    auto tc = *reinterpret_cast<ltc_timecode_to_pc *>(&time_code);
    *frame = tc.tc_frame_pos;
    *second = tc.tc_sec_pos;
    *minute = tc.tc_min_pos;
    *hour = tc.tc_hour_pos;
    *rate = tc.tc_rate_pos;
    return Error_None;
  } else {
    return Error_NoneMessage;
  }
}
EMCPError decode_time_code(uint32_t * hour, uint32_t * minute,
  uint32_t * second, uint32_t * millisecond, uint32_t time_code) {
#pragma pack(push, 1)
  struct SYSTEM_TIME {
    uint32_t   _hours : 5;
    uint32_t   _minutes : 7;
    uint32_t   _seconds : 7;
    uint32_t  _millseconds : 13;
  };
#pragma pack(pop)
  auto st = reinterpret_cast<SYSTEM_TIME *>(&time_code);
  *hour = st->_hours;
  *minute = st->_minutes;
  *second = st->_seconds;
  *millisecond = st->_millseconds;
  return Error_None;
}
}