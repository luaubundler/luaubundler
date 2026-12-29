#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
#include "../../../module/path.hpp"

#include <string>
#include <vector>
#include <algorithm>
namespace {
	struct Entry {
		std::string name; 
		std::filesystem::path path;
	};

	void ListDir(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		const Module& module = analyser.GetModule();

		if (call->args.size < 1 || call->args.size > 3) {
			analyser.Error("Macro `LBN_LSDIR`: Takes up to three arguments: path (type: string), includeSubdir (optional, type: boolean), includeExtension (optional, type: boolean) i.e LBN_LSDIR('somedir', true, true)", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}

		const Luau::AstExpr* argument = *(call->args.begin());
		const std::optional<std::string> res = analyser.ResolveString(argument);

		if (res) {
			const std::size_t start = analyser.GetOffset(module.source, call->location.begin);
			const std::size_t end = analyser.GetOffset(module.source, call->location.end);

			const std::optional<result> data = analyser.GetUtil().Resolve(*res, true);

			if (data) {
				std::vector<Entry> entries; 
				bool first = 1; 

				try {
					bool includeSubdir	  = false;
					bool includeExtension = false; 

					if (call->args.size > 1) {
						const Luau::AstExpr* argument = *(call->args.begin() + 1); 
						if (argument->classIndex != Luau::AstRtti<Luau::AstExprConstantBool>::value) {
							analyser.Error("Macro `LBN_LSDIR`: Second optional argument includeSubdir must be a boolean (true/false)", call->location);
							analyser.GetModule().state = ModuleState::Failed;
							return; 
						} 

						includeSubdir = static_cast<const Luau::AstExprConstantBool*>(argument)->value;
					} 

					if (call->args.size > 2) {
						const Luau::AstExpr* argument = *(call->args.begin() + 2);
						if (argument->classIndex != Luau::AstRtti<Luau::AstExprConstantBool>::value) {
							analyser.Error("Macro `LBN_LSDIR`: Third optional argument includeExtension must be a boolean (true/false)", call->location);
							analyser.GetModule().state = ModuleState::Failed;
							return;
						}

						includeExtension = static_cast<const Luau::AstExprConstantBool*>(argument)->value;
					}


					for (auto iterator = std::filesystem::recursive_directory_iterator(data->path); iterator != std::filesystem::recursive_directory_iterator(); ++iterator) {
						const auto& entry = *iterator; 

						if (!includeSubdir && entry.is_directory())
							iterator.disable_recursion_pending(); 

						const std::optional<result> resolvedEntry = analyser.GetUtil().Resolve(entry.path().string(), entry.is_directory());

						if (resolvedEntry) {
							std::string extension = entry.path().extension().string();
							if (entry.is_regular_file() && extension != ".lua" && extension != ".luau")
								continue; 

							//if (first)
							//	first = false;
							//else
							//	out << ", ";

							std::string name = resolvedEntry->name; 
							if (includeExtension && entry.is_regular_file())
								name += extension;

							entries.push_back({ name, std::filesystem::relative(entry.path(), data->path)});
						} else {
							std::ostringstream err;

							err << "Macro `LBN_LSDIR`: Failed to resolve file/dir: ";
							err << entry.path().string();

							analyser.Error(err.str(), call->location);
							analyser.GetModule().state = ModuleState::Failed;

							return;
						}
					}

					std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
						return a.path < b.path;
					}); 

					std::ostringstream out; 
					out << "{ "; 
					for (const Entry& entry : entries) {
						if (first)
							first = false;
						else
							out << ", "; 

						out << utils::string::escape(entry.name); 
					}
					out << " }"; 

					analyser.replacements.push_back({
						start,
						end - start,
						out.str()
					});
				} catch (const std::filesystem::filesystem_error& exception) {
					analyser.Error("Macro `LBN_LSDIR`: " + std::string(exception.what()), call->location);
					analyser.GetModule().state = ModuleState::Failed;
					return; 
				}
			}
			else {
				analyser.Error("Macro `LBN_LSDIR`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
				analyser.GetModule().state = ModuleState::Failed;
			}
		}
		else {
			analyser.Error("Macro `LBN_LSDIR`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_LSDIR",
		MacroTime::Processing,
		MacroType::Function,
		&ListDir
	));
}