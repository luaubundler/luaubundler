#ifndef ANALYSER_HPP 
#define ANALYSER_HPP 

#include <optional>
#include <string>
#include <unordered_map>
#include <filesystem>

#include "Luau/Ast.h"
#include "../module/path.hpp"
#include "../module/module.hpp"
#include "../config/config.hpp"
#include "../macros/macros.hpp"

struct replacement {
	std::size_t start, end;
	std::string replacement;
};

enum class AnalysisMode {
	Processing, DependecyDiscovery
};

class Bundler;

class Analyser {
private:
	std::unordered_map<const Luau::AstLocal*, std::optional<std::string>> locals;
	Module& module;

	const std::filesystem::path root;

	const PathUtil util; 
	
	Bundler& bundler; 

	MacroTime phase = MacroTime::Processing; 
	AnalysisMode mode; 
public:
	std::vector<replacement> replacements;

	std::optional<std::string> ResolveString(const Luau::AstExpr* node);

	Analyser() = delete;
	Analyser(Module& module, const std::filesystem::path& root, Bundler& bundler, AnalysisMode mode) :
		module(module), 
		root(std::filesystem::absolute(root)),
		bundler(bundler),
		mode(mode), 
		util(this->module.path, this->root)
	{};

	void Evaluate(const Luau::AstNode* item);
	void RestoreScope(const decltype(locals)& original); 
	void Error(const std::string& str, const Luau::Location& location);
	void SetPhase(MacroTime phase); 

	MacroTime GetPhase() const;

	std::size_t GetOffset(const std::string&, const Luau::Position&);

	Module& GetModule() const;
	Bundler& GetBundler() const;
	const PathUtil& GetUtil() const;
	const std::filesystem::path& GetRoot() const; 

	const bool WithinGuard(const std::size_t) const;
};

#endif 