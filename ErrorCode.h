#pragma once

#include <magic_enum/magic_enum.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "EnumInfoCode.h"

using std::string;
using std::runtime_error;

class ErrorCode
{
public:
	template <typename Detail>
	constexpr ErrorCode(ErrorDomain domain, ErrorCategory category, Detail detail) noexcept
		: ErrorCode(static_cast<uint16_t>(domain), static_cast<uint16_t>(category), static_cast<uint16_t>(detail))
	{
		static_assert(
			std::is_same_v<Detail, ErrorDetail>,
			"detail must be ErrorDetail");
	}

	constexpr ErrorCode(uint16_t domain, uint16_t category, uint32_t detail) noexcept;

	constexpr uint16_t domain() const noexcept;
	constexpr uint16_t category() const noexcept;
	constexpr uint32_t detail() const noexcept;
	constexpr uint64_t value() const noexcept;

	string toString() const;

	static constexpr ErrorCode fromValue(uint64_t value) noexcept;

	static constexpr ErrorCode success() noexcept;

private:
	uint16_t domain_;
	uint16_t category_;
	uint32_t detail_;
};

class AppException : public runtime_error
{
public:
	AppException(ErrorCode code, const string& message);

	const ErrorCode& code() const noexcept;

private:
	ErrorCode code_;
};
