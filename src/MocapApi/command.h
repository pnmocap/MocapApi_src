#pragma once

#include <nlohmann/json.hpp>
#include "MocapApi.h"

namespace MocapApi {

	class BaseCommand
	{
	public:

		struct Result;

		virtual ~BaseCommand() = default;

		virtual EMCPError setExtraFlags(uint32_t extraFlags);

		virtual EMCPError setExtraLong(uint32_t extraLongIndex, intptr_t extraLong);

		virtual bool isComplete() const;

		virtual bool canHandle(const nlohmann::json& json_) const = 0;

		virtual const nlohmann::json & json() const = 0;

		virtual void handleJson(const nlohmann::json & json_, 
			EMCPReplay * pReplay) =0;

		virtual std::shared_ptr<const Result> result() = 0;

		virtual EMCPError getProgress(uint32_t progress, intptr_t extra) = 0;

		static double genTimeStamp();

		static uint32_t genIndex();

	protected:

		BaseCommand() = default;
	};
}