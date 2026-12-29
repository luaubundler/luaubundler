#include <unordered_map>
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <sstream>
#include <chrono>

#include "bundler.hpp"
#include "../ast/analyser.hpp"
#include "../runtime/runtime.hpp"
#include "../utils/time.hpp"
#include "../external/tempr/wrapper.hpp"

bool Bundler::Find(const std::string& name) const {
	if (modules.contains(name))
		return true;
	else
		return false; 
}

bool Bundler::Update(const std::string& name, const ModuleState state) {
	Module* module = Bundler::Get(name); 

	if (module) {
		module->state = state; 

		return true; 
	} else
		return false; 
};

Module* Bundler::Get(const std::string& name) {
	if (auto module = modules.find(name); module != modules.end())
		return &module->second;
	else
		return nullptr; 
}

Module* Bundler::Add(const Module& module) {
	auto [i, added] = modules.try_emplace(module.name, module); 

	return &i->second; 
}

std::ostream& operator<<(std::ostream& stream, const Luau::ParseError& error) {
	stream << "Error at line: " << error.getLocation().begin.line << ":" << error.getLocation().begin.column << std::endl;

	return stream;
}

std::ostream& operator<<(std::ostream& stream, const Luau::AstArray<Luau::AstLocal*>& array) {
	std::string res;


	for (const Luau::AstLocal* local : array) {
		// stream << "Local names: " << local->name.value << std::endl; 
		if (!res.empty())
			res += ", ";

		res += local->name.value;
	}

	stream << "Local Name(s): " << res << std::endl;

	return stream;
}


BundlerResult Bundler::Run() {
	start = std::chrono::steady_clock::now(); 
	GenerateBuildDate(); 

	std::ifstream source(Path);

	if (!source)
		return { "Failed to open input file.", BundlerStatus::Failed };

	const std::filesystem::path relative = std::filesystem::relative(Path, Root).replace_extension();
	std::string name = relative.string();
	std::replace(name.begin(), name.end(), '\\', '/');

	Module module(name, Path, ModuleState::Discovered, {});
	Bundler::Add(module);
	entry = name; 

	while (true) {
		auto found = std::find_if(
			modules.begin(),
			modules.end(),
			[](const auto& mod) { return mod.second.state == ModuleState::Discovered;
		});

		if (found == modules.end())
			break;

		bool res = Bundler::Process(found->second);
		if (!res)
			break;
	}

	time = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(); 
	if (auto found = std::find_if(modules.begin(), modules.end(), [](const auto& mod) { return mod.second.state == ModuleState::Failed;}); found == modules.end()) {
		for (auto& [name, module] : this->modules) {
			bool res = Bundler::PostComp(module);
			if (!res)
				break;
			Log("Successfully processed: " + name);
		}
	}

	auto found = std::find_if(modules.begin(), modules.end(), [](const auto& mod) { return mod.second.state == ModuleState::Failed;});
	if (found != modules.end()) {
		std::ostringstream stream;
		stream << "Error from: " << found->second.name << " (" << found->second.path << "): " << found->second.error;
		return { stream.str(), BundlerStatus::Failed };
	} else {
		if (Generate()) {
			std::ostringstream stream; 
			stream << "Successfully bundled";
			return {stream.str(), BundlerStatus::Success};
		}

		return { "There was an error generating the output file!",  BundlerStatus::Failed };
	}
}

void ApplyReplacements(std::string& source, std::vector<replacement>& replacements) {
	std::sort(replacements.begin(),
		replacements.end(),
		[](const replacement& a, const replacement& b) {
			return a.start > b.start;
		}
	);

	for (const auto& repl : replacements) {
		source.replace(repl.start, repl.end, repl.replacement);
	}

	replacements.clear();
}

bool Bundler::Process(Module& module) {
	if (module.state != ModuleState::Discovered)
		return false; 

	std::ifstream source(module.path);

	if (source) {
		module.state = ModuleState::Processing;

		Log("Processing: " + module.name);

		std::string contents = std::string(std::istreambuf_iterator<char>(source), std::istreambuf_iterator<char>());

		module.source = std::move(contents); 

		Luau::Allocator allocator;
		Luau::AstNameTable table(allocator);


		Luau::ParseResult parsed = Luau::Parser::parse(module.source.c_str(), module.source.size(), table, allocator);


		if (parsed.errors.empty()) {
			Analyser analyser(module, Root, *this, AnalysisMode::Processing);
			analyser.Evaluate(parsed.root);

			if (module.state == ModuleState::Failed)
				return false; 

			for (const DebugGuard& guard : module.guards) {
				if (!guard.end.has_value()) {
					analyser.Error("Macro `LBN_DEBUG_GUARD`: Failed to locate matching LBN_DEBUG_GUARD_END.", guard.location);
					module.state = ModuleState::Failed; 
					return false; 
				}

				if (config.debug) {
					analyser.replacements.push_back({
						guard.start,
						guard.startEnd - guard.start,
						""
					});

					analyser.replacements.push_back({
						*guard.endStart,
						*guard.end - *guard.endStart,
						""
					});
				} else {
					bool contained = false; 

					for (const DebugGuard& other : module.guards) {
						if (&guard == &other)
							continue; 

						if (other.start < guard.start && *other.end > *guard.end) {
							contained = true;
							break;
						}
					}

					if (!contained)
						analyser.replacements.push_back({
							guard.start,
							*guard.end - guard.start,
							""
						});
				}
			}

			ApplyReplacements(module.source, analyser.replacements);

			module.state = ModuleState::Processed;
			return true;
		} else {
			std::ostringstream fullError; 
			for (const Luau::ParseError& error : parsed.errors) {
				fullError << error << '\n';
			}

			module.error = fullError.str();
			module.state = ModuleState::Failed;
			return false;
		}
	}
	else {
		std::ostringstream stream; 
		stream << "Failed to read content of " << module.name << "(" << module.path.string() << ")\n";

		module.error = stream.str();
		module.state = ModuleState::Failed;
		return false;
	}
}

void Bundler::GenerateRuntime() {
	output += RuntimeCode(); 
}

void Bundler::GenerateModules() {
	for (auto& [name, module] : modules) {
		std::ostringstream stream; 

		stream << "LBN_MODULES[\"" << name << "\"] = function()\n" << module.source << "\nend\n";
		output += stream.str(); 

		Log("Generated module code for: " + name);
	}
}

bool [[nodiscard]] Bundler::Generate() {
	output.clear();

	GenerateRuntime(); 
	GenerateModules(); 

	output += "LBN_REQUIRE(\"" + entry + "\")\n";

	std::ofstream file(outputFile); 

	if (!file)
		return false; 

	switch (config.optimisationStyle) {
		case OptimisationStyle::None:
			break; 

		case OptimisationStyle::Beautify: {
			try {
				config.formatOptions.source = output.c_str();
				output = tempr::format(config.formatOptions);
			}
			catch (const std::runtime_error& exception) {
				Log(exception.what());
				return false;
			}
			break;
		}
		
		case OptimisationStyle::Minify: {
			try {
				config.minifyOptions.source = output.c_str();
				output = tempr::minify(config.minifyOptions);
			}
			catch (const std::runtime_error& exception) {
				Log(exception.what());
				return false;
			}
			break;
		}
	}

	std::ostringstream watermark;
	watermark << "--[[\n\tThis file was generated using Luaubundler v" << _bundler_version << (config.optimisationStyle == OptimisationStyle::None ? "" : " & Optimised using Tempr (https://github.com/luauminati/Tempr)") << '\n';
	watermark << "\tGithub: " << _github_repo << '\n';
	watermark << "\tDiscord: " << _discord_link << '\n';
	watermark << "\tBuild Date: " << build << '\n';
	watermark << "\tTime Taken: " << time << "ms\n";
	watermark << "\tOptimisation Mode: " << (config.optimisationStyle == OptimisationStyle::None ? "None" : config.optimisationStyle == OptimisationStyle::Beautify ? "Beautified" : "Minified");
	watermark << "\n--]]\n";
	
	output = watermark.str() + output; 

	file << output;
	return file.good(); 
}

const BuildConfig& Bundler::GetConfig() const {
	return config; 
}

Macros& Bundler::GetMacros() {
	return macros;
}

const std::string& Bundler::GetBuild() const {
	return build;	
}

void Bundler::GenerateBuildDate() {
	build = utils::time::format(std::chrono::system_clock::now());
}

std::size_t Bundler::GetProcessedModules() const {
	std::size_t count = 0; 

	for (auto& [name, module] : modules)
		if (module.state == ModuleState::Processed)
			++count; 

	return count; 
};

bool Bundler::PostComp(Module& module) {
	if (module.state != ModuleState::Processed)
		return false;


	Analyser analyser(module, Root, *this, AnalysisMode::Processing);

	analyser.SetPhase(MacroTime::PostComp);

	Luau::Allocator PostAllocator;
	Luau::AstNameTable PostTable(PostAllocator);

	Luau::ParseResult PostParsed = Luau::Parser::parse(module.source.c_str(), module.source.size(), PostTable, PostAllocator);

	if (PostParsed.errors.empty()) {
		analyser.Evaluate(PostParsed.root);

		if (module.state == ModuleState::Failed)
			return false;

		ApplyReplacements(module.source, analyser.replacements);

		return true; 
	}
	else {
		std::ostringstream fullError;
		for (const Luau::ParseError& error : PostParsed.errors) {
			fullError << error << '\n';
		}

		module.error = fullError.str(); 
		module.state = ModuleState::Failed;
		return false;
	}
}

double& Bundler::GetBuildTime() {
	return time; 
}

const Module* Bundler::GetModule(const std::string& name) const {
	const auto element = modules.find(name); 

	if (element != modules.end())
		return &(element->second); 

	return nullptr; 
}

const std::unordered_map<std::string, Module>& Bundler::GetModules() const {
	return modules; 
}