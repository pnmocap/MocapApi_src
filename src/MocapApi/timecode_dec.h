#pragma once
#include "MocapApi.h"
namespace MocapApi {
EMCPError decode_time_code(uint32_t * hour, uint32_t * minute, uint32_t * second,
  uint32_t * frame, uint32_t * rate, uint32_t time_code);
EMCPError decode_time_code(uint32_t * hour, uint32_t * minute,
  uint32_t * second, uint32_t * millisecond, uint32_t time_code);
}