#pragma once

#include <spdlog/spdlog.h>

namespace debug {

	namespace log {
		std::shared_ptr<spdlog::logger> get();
	}
}