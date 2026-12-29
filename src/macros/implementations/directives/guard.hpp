#ifndef GUARD_HPP 
#define GUARD_HPP 

#include <cstdint>
#include <cstddef>
#include <optional>

#include "Luau/Ast.h"

struct DebugGuard {
	std::size_t start; 
	std::size_t startEnd; 

	std::optional<std::size_t> endStart;
	std::optional<std::size_t> end; 

	Luau::Location location; 

	DebugGuard() = delete; 
	DebugGuard(const std::size_t& start, const std::size_t& startEnd, const Luau::Location location) : start(start), startEnd(startEnd), location(location) {};

	bool operator==(const DebugGuard& other) const = default; 
};

#endif 