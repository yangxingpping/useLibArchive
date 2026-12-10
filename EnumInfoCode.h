#pragma once

enum class ErrorDomain : uint16_t
{
	Invalid,
	Common = 1,
	Archive = 2,
};

enum class ErrorCategory : uint16_t
{
	General = 1,
	InputOutput = 2,
};

enum class ErrorDetail : uint32_t
{
	Unknown = 1,
	InvalidArgument = 2,
	NotFound = 3,
};

