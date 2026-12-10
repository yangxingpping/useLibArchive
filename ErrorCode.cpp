#pragma once

#include <magic_enum/magic_enum.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>

#include "ErrorCode.h"


constexpr ErrorCode::ErrorCode(uint16_t domain, uint16_t category, uint32_t detail) noexcept
	: domain_(domain), category_(category), detail_(detail)
{}

constexpr uint16_t ErrorCode::domain() const noexcept { return domain_; }
constexpr uint16_t ErrorCode::category() const noexcept { return category_; }
constexpr uint32_t ErrorCode::detail() const noexcept { return detail_; }
constexpr uint64_t ErrorCode::value() const noexcept
{
	uint64_t ret{ 0 };
	ret |= detail_;
	ret |= (static_cast<uint64_t>(domain_) << 48);
	ret |= (static_cast<uint64_t>(category_) << 32);
	return ret;
}

std::string ErrorCode::toString() const
{
	return std::to_string(domain_) + "-" + std::to_string(category_) + "-" + std::to_string(detail_);
}

constexpr ErrorCode ErrorCode::fromValue(uint64_t value) noexcept
{
	return ErrorCode(static_cast<uint16_t>(value >> 48),
		static_cast<uint16_t>(value >> 32), static_cast<uint32_t>(value));
}

constexpr ErrorCode ErrorCode::success() noexcept
{
	return ErrorCode(0, 0, 0);
}


AppException::AppException(ErrorCode code, const std::string& message)
	: std::runtime_error(message), code_(code)
{}

const ErrorCode& AppException::code() const noexcept { return code_; }

