#include "command.h"
#include <random>
#include <ctime>


namespace MocapApi {
	namespace {
		const time_t tv_base_sec = 0x00000000620243d0;

		uint32_t gen_rand()
		{
			std::srand(std::time(nullptr));
			return std::rand();
		}
	}


	EMCPError BaseCommand::setExtraFlags(uint32_t extraFlags)
	{
		// Brian.Wang todo [07/01/2022] 
		assert(false);
		return Error_NotSupported;
	}

	EMCPError BaseCommand::setExtraLong(uint32_t extraLongIndex, intptr_t extraLong)
	{
		// error [1/10/2022 Brian.Wang]
		assert(false);
		return Error_NotSupported;
	}

	bool BaseCommand::isComplete() const
	{
		return true;
	}

	double BaseCommand::genTimeStamp() 
	{
#if WIN32
		::timespec ts = { 0 };
		::timespec_get(&ts, TIME_UTC);
#else
		::timespec ts = {0};
        ::clock_gettime(CLOCK_MONOTONIC, &ts);
#endif

		return ts.tv_sec - tv_base_sec + ts.tv_nsec / 1000000000.0;
	}

	uint32_t BaseCommand::genIndex() 
	{
		static uint32_t index = gen_rand();
		return index++;
	}
}