#ifndef BUNDLER_HPP
#define BUNDLER_HPP 

#include <unordered_map>
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <functional>

#include "../module/module.hpp"
#include "../config/config.hpp"
#include "../config/version.hpp"
#include "../macros/macros.hpp"

#include "Luau/Ast.h"
#include "Luau/Allocator.h"
#include "Luau/Parser.h"
#include "Luau/ParseResult.h"




enum class BundlerStatus {
	Failed, 
	Success
};

struct BundlerResult {
	std::string message;
	BundlerStatus status;
};

struct BundlerOutput {
	BundlerResult result; 
	double time = 0.0; 
	size_t modules = 0; 
	std::string output; 

	BundlerOutput() : result() {};
};

class Bundler {
private: 
	std::unordered_map<std::string, Module> modules; 

	const std::filesystem::path Path;
	const std::filesystem::path Root;

	std::string output; 
	std::string entry; 

	std::filesystem::path outputFile; 

	BuildConfig config; 

	bool Process(Module& module);
	Macros macros;

	std::string build; 

	std::chrono::steady_clock::time_point start; 
	double time = 0.0; 
public: 
	std::function<void(const std::string&)> Log;

	Bundler() = delete; 
	Bundler(const std::filesystem::path& Path, const std::filesystem::path& Root, const std::filesystem::path& outputFile, BuildConfig config, std::function<void(const std::string&)> Log) :
		Path(std::filesystem::absolute(Path)),
		Root(std::filesystem::absolute(Root)),
		config(config),
		outputFile(outputFile),
		Log(Log),
		macros()
	{};

	Module* Add(const Module&); 
	Module* Get(const std::string&);

	bool Update(const std::string&, const ModuleState);
	bool Find(const std::string&) const; 

	BundlerResult Run(); 

	bool [[nodiscard]] Generate();
	void GenerateBuildDate();
	void GenerateRuntime(); 
	void GenerateModules();

	double& GetBuildTime();

	bool PostComp(Module& module); 

	const BuildConfig& GetConfig() const; 
	const std::string& GetBuild() const; 
	Macros& GetMacros();
	const Module* GetModule(const std::string&) const;
	const std::unordered_map<std::string, Module>& GetModules() const;

	std::size_t GetProcessedModules() const; 
};
#endif 