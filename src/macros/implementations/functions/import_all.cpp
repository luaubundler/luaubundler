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
	void ImportAll(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		const Module& module = analyser.GetModule();

		if (call->args.size < 1 || call->args.size > 2) {
			analyser.Error("Macro `LBN_IMPORT_ALL`: Takes up to two arguments: path (type: string), includeSubdir (optional, type: boolean) i.e LBN_IMPORT_ALL('somedir', true)", call->location);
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
					bool includeSubdir = false;

					if (call->args.size > 1) {
						const Luau::AstExpr* argument = *(call->args.begin() + 1);
						if (argument->classIndex != Luau::AstRtti<Luau::AstExprConstantBool>::value) {
							analyser.Error("Macro `LBN_IMPORT_ALL`: Second optional argument includeSubdir must be a boolean (true/false)", call->location);
							analyser.GetModule().state = ModuleState::Failed;
							return;
						}

						includeSubdir = static_cast<const Luau::AstExprConstantBool*>(argument)->value;
					}

					for (auto iterator = std::filesystem::recursive_directory_iterator(data->path); iterator != std::filesystem::recursive_directory_iterator(); ++iterator) {
						const auto& entry = *iterator;

						if (!includeSubdir && entry.is_directory())
							iterator.disable_recursion_pending();

						if (entry.is_directory() || !entry.is_regular_file()) 
							continue; 

						const std::optional<result> resolvedEntry = analyser.GetUtil().Resolve(entry.path().string(), entry.is_directory());

						if (resolvedEntry) {
							std::string extension = entry.path().extension().string();
							if (extension != ".lua" && extension != ".luau")
								continue;

							Module dependency(resolvedEntry->name, resolvedEntry->path, ModuleState::Discovered, {});
							analyser.GetBundler().Add(dependency);

							if (std::find(module.dependencies.begin(), module.dependencies.end(), resolvedEntry->name) == module.dependencies.end())
								analyser.GetModule().dependencies.push_back(resolvedEntry->name);

							entries.emplace_back(resolvedEntry->name, std::filesystem::relative(resolvedEntry->path, data->path));
						}
						else {
							std::ostringstream err;

							err << "Macro `LBN_IMPORT_ALL`: Failed to resolve file/dir: ";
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

						out << "LBN_REQUIRE(";
						out << utils::string::escape(entry.name);
						out << ")"; 
					}
					out << " }";

					analyser.replacements.push_back({
						start,
						end - start,
						out.str()
					});
				}
				catch (const std::filesystem::filesystem_error& exception) {
					analyser.Error("Macro `LBN_IMPORT_ALL`: " + std::string(exception.what()), call->location);
					analyser.GetModule().state = ModuleState::Failed;
					return;
				}
			}
			else {
				analyser.Error("Macro `LBN_IMPORT_ALL`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
				analyser.GetModule().state = ModuleState::Failed;
			}
		}
		else {
			analyser.Error("Macro `LBN_IMPORT_ALL`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_IMPORT_ALL",
		MacroTime::Processing,
		MacroType::Function,
		&ImportAll
	));
}