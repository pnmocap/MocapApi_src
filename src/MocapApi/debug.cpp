#include "debug.h"
#ifdef WIN32
#include <spdlog/sinks/msvc_sink.h>
#define platform_sink_st	msvc_sink_st
#elif defined __ANDROID__
#include <spdlog/sinks/android_sink.h>
#define platform_sink_st	android_sink_st
#else
#include <spdlog/sinks/stdout_color_sinks.h>
#define platform_sink_st stdout_color_sink_st
#endif

namespace debug {
	namespace log {
		std::shared_ptr<spdlog::logger> get() 
		{
			auto logger_ = spdlog::get("MocapApi");
			if (logger_) {
				return logger_;
			}
			else {
				logger_ = spdlog::create<spdlog::sinks::platform_sink_st>("MocapApi");
				logger_->set_level(spdlog::level::trace);
				return logger_;
			}
		}
	}
}