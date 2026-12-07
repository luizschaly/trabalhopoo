#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include "node.h"

class ParseError : public std::runtime_error
{
	std::size_t where;
public:
	ParseError(const std::string& message, std::size_t position)
		: std::runtime_error(message), where(position) {
	}
	std::size_t position() const { return where; }
};

NodePtr parse(std::string_view expression);
