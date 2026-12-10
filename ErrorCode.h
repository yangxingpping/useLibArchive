#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

// 三段分别使用枚举定义，底层数值仍按 8/8/16 位编码。
enum class ErrorDomain : std::uint8_t
{
	Common = 1,
	Archive = 2,
};

enum class ErrorCategory : std::uint8_t
{
	General = 1,
	InputOutput = 2,
};

enum class ErrorDetail : std::uint16_t
{
	Unknown = 1,
	InvalidArgument = 2,
	NotFound = 3,
};

// 三段式错误码：业务域(8位)-错误类型(8位)-具体错误(16位)。
class ErrorCode
{
public:
	template <typename Detail>
	constexpr ErrorCode(ErrorDomain domain, ErrorCategory category, Detail detail) noexcept
		: ErrorCode(static_cast<std::uint8_t>(domain), static_cast<std::uint8_t>(category), static_cast<std::uint16_t>(detail))
	{
		static_assert(
			std::is_same_v<Detail, ErrorDetail>,
			"detail must be ErrorDetail");
	}

	constexpr ErrorCode(std::uint8_t domain, std::uint8_t category, std::uint16_t detail) noexcept
		: domain_(domain), category_(category), detail_(detail)
	{}

	constexpr std::uint8_t domain() const noexcept { return domain_; }
	constexpr std::uint8_t category() const noexcept { return category_; }
	constexpr std::uint16_t detail() const noexcept { return detail_; }
	constexpr std::uint32_t value() const noexcept
	{
		return (static_cast<std::uint32_t>(domain_) << 24) |
			(static_cast<std::uint32_t>(category_) << 16) | detail_;
	}

	std::string toString() const
	{
		return std::to_string(domain_) + "-" + std::to_string(category_) + "-" + std::to_string(detail_);
	}

	static constexpr ErrorCode fromValue(std::uint32_t value) noexcept
	{
		return ErrorCode(static_cast<std::uint8_t>(value >> 24),
			static_cast<std::uint8_t>(value >> 16), static_cast<std::uint16_t>(value));
	}

	static constexpr ErrorCode success() noexcept { return ErrorCode(0, 0, 0); }

private:
	std::uint8_t domain_;
	std::uint8_t category_;
	std::uint16_t detail_;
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
