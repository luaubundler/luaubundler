#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../utils/time.hpp"
#include "../../../ast/analyser.hpp"
#include "../../../module/path.hpp"

namespace {
	void Metadata(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		Module& module = analyser.GetModule();

		if (call->args.size != 1) {
			analyser.Error("Macro `LBN_METADATA`: Takes one argument: path (type: string) i.e LBN_METADATA('somefile.txt')", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}

		const Luau::AstExpr* argument = *(call->args.begin());
		const std::optional<std::string> res = analyser.ResolveString(argument);

		if (res) {
			const std::size_t start = analyser.GetOffset(module.source, call->location.begin);
			const std::size_t end = analyser.GetOffset(module.source, call->location.end);

			const std::optional<result> data = analyser.GetUtil().Resolve(*res, false);

			if (data) {
				const std::string abs    = utils::string::escape(data->path.string());
				const std::string rel    = utils::string::escape(std::filesystem::relative(data->path, analyser.GetRoot()).lexically_normal().string());
				const std::string ext    = utils::string::escape(data->path.extension().string());
				const std::string name   = utils::string::escape(data->path.filename().string());
				const auto size          = std::filesystem::file_size(data->path); 
				const auto modified      = utils::string::escape(utils::time::format(std::chrono::clock_cast<std::chrono::system_clock>(std::filesystem::last_write_time(data->path))));
				const Module* mod        = analyser.GetBundler().GetModule(data->name);

				std::ostringstream dependenciesString;
				if (mod) {
					bool first = true;
					for (const std::string& dependency : mod->dependencies) {
						if (!first)
							dependenciesString << ", ";

						first = false;
						dependenciesString << utils::string::escape(dependency);
					}
				} else {
					if (data->path.extension() == ".lua" || data->path.extension() == ".luau") {
						Module tempModule{ data->name, data->path, ModuleState::Discovered,{} };
						Analyser tempAnalyser{ tempModule, analyser.GetRoot(), analyser.GetBundler(), AnalysisMode::DependecyDiscovery };

						try {
							std::ifstream source(data->path);

							if (!source) {
								analyser.Error("Macro `LBN_METADATA`: Failed to read the file.", call->location);
								analyser.GetModule().state = ModuleState::Failed;
								return;
							}

							std::string contents = std::string(std::istreambuf_iterator<char>(source), std::istreambuf_iterator<char>());

							tempModule.source = std::move(contents);

							Luau::Allocator tempAllocator;
							Luau::AstNameTable tempTable(tempAllocator);

							Luau::ParseResult tempParsed = Luau::Parser::parse(tempModule.source.c_str(), tempModule.source.size(), tempTable, tempAllocator);

							if (tempParsed.errors.empty()) {
								tempAnalyser.Evaluate(tempParsed.root);

								if (tempModule.state == ModuleState::Failed) {
									module.state = ModuleState::Failed;
									return;
								}

								for (const DebugGuard& guard : tempModule.guards) {
									if (!guard.end.has_value()) {
										tempAnalyser.Error("Macro `LBN_DEBUG_GUARD`: Failed to locate matching LBN_DEBUG_GUARD_END.", guard.location);
										module.state = ModuleState::Failed;
										return;
									}
								}

								bool first = true;
								for (const std::string& dependency : tempModule.dependencies) {
									if (!first)
										dependenciesString << ", ";

									first = false;
									dependenciesString << utils::string::escape(dependency);
								}
							}
							else {
								std::cout << "Parsing failed for module: " << module.name << " " << tempParsed.errors.size() << " error(s)\n";
								for (const Luau::ParseError& error : tempParsed.errors) {
									analyser.Error(error.what(), error.getLocation());
								}

								analyser.GetModule().state = ModuleState::Failed;
								return;
							}
						}
						catch (std::filesystem::filesystem_error& exception) {
							std::cout << exception.what() << std::endl;
							analyser.Error(
								std::string("Macro `LBN_METADATA`: Failed to parse the file: " + std::string(exception.what())).c_str(),
								call->location);
							analyser.GetModule().state = ModuleState::Failed;
						}
						std::ifstream source(data->path);
					} else {
						dependenciesString << "";
					}
				}

				std::ostringstream out; 
				out << "{ "; 
				out << "['AbsolutePath'] = " + abs; 
				out << ", ['RelativePath'] = " + rel; 
				out << ", ['FileName'] = " + name;
				out << ", ['Extension'] = " + ext;
				out << ", ['Size'] = " << size;
				out << ", ['LastModified'] = " + modified;
				out << ", ['Dependencies'] = { ";
				out << dependenciesString.str();
				out << " }}";

				analyser.replacements.push_back({
					start,
					end - start,
					out.str()
				});
			}
			else {
				analyser.Error("Macro `LBN_METADATA`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
				analyser.GetModule().state = ModuleState::Failed;
				return;
			}

		}
		else {
			analyser.Error("Macro `LBN_METADATA`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_METADATA",
		MacroTime::PostComp,
		MacroType::Function,
		&Metadata
	));
}