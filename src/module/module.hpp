#ifndef MODULE_HPP
#define MODULE_HPP 

#include <string>
#include <filesystem>
#include <vector>
#include <cstdint>
#include <utility>

#include "../macros/implementations/directives/guard.hpp"

enum class ModuleState : std::uint8_t {
	Discovered, Processing, Processed, Failed
};

struct Module {
public: 
	const std::string name; 
	const std::filesystem::path path; 

	ModuleState state; 
	std::vector<std::string> dependencies;
	
	mutable std::string source; 
	std::vector<DebugGuard> guards; 

	std::string error; 
	Module() = delete; 
	Module(const std::string& name, const std::filesystem::path& path, const ModuleState state, std::vector<std::string> dependencies) : name(name), path(path), state(state), dependencies(std::move(dependencies)) {};
};

#endif 