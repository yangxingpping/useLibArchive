#pragma once

#include <magic_enum/magic_enum.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>

using std::string;

enum class ErrorDomain : uint16_t
{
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

	constexpr ErrorCode(uint16_t domain, uint16_t category, uint32_t detail) noexcept
		: domain_(domain), category_(category), detail_(detail)
	{}

	constexpr uint16_t domain() const noexcept { return domain_; }
	constexpr uint16_t category() const noexcept { return category_; }
	constexpr uint32_t detail() const noexcept { return detail_; }
	constexpr uint64_t value() const noexcept
	{
		uint64_t ret{ 0 };
		ret |= detail_;
		ret |= (static_cast<uint64_t>(domain_) << 48);
		ret |= (static_cast<uint64_t>(category_) << 32);
		return ret;
	}

	std::string toString() const
	{
		return std::to_string(domain_) + "-" + std::to_string(category_) + "-" + std::to_string(detail_);
	}

	static constexpr ErrorCode fromValue(uint64_t value) noexcept
	{
		return ErrorCode(static_cast<uint16_t>(value >> 48),
			static_cast<uint16_t>(value >> 32), static_cast<uint32_t>(value));
	}

	static constexpr ErrorCode success() noexcept { return ErrorCode(0, 0, 0); }

private:
	uint16_t domain_;
	uint16_t category_;
	uint32_t detail_;
};

class AppException : public std::runtime_error
{
public:
	AppException(ErrorCode code, const std::string& message)
		: std::runtime_error(message), code_(code)
	{}

	const ErrorCode& code() const noexcept { return code_; }

private:
	ErrorCode code_;
};
