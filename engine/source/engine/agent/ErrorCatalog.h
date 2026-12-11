#pragma once

#include <string>

#include <json/json.h>

namespace longmarch
{
	/**
	 * Stable agent error codes (AF-100).
	 *
	 * Every failure returned by the agent API carries a code from this table,
	 * a human message, a next-step hint and a documentation anchor.
	 */
	struct ErrorCatalog
	{
		static const char* Hint(const std::string& code);
		static Json::Value Make(const std::string& code, const std::string& message,
		                        const std::string& hint);
		static Json::Value All();
	};
}
