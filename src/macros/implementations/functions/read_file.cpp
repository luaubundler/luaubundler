#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
#include "../../../module/path.hpp"

namespace {
	void ReadFile(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		const Module& module = analyser.GetModule();
		
		if (call->args.size != 1) {
			analyser.Error("Macro `LBN_READ_FILE`: Takes one argument: path (type: string) i.e LBN_READ_FILE('somefile.txt')", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}

		const Luau::AstExpr* argument = *(call->args.begin());
		const std::optional<std::string> res = analyser.ResolveString(argument);

		if (res) {
			const std::size_t start = analyser.GetOffset(module.source, call->location.begin);
			const std::size_t end   = analyser.GetOffset(module.source, call->location.end);

			const std::optional<result> data = analyser.GetUtil().Resolve(*res, false);

			if (data) {
				const PathUtil path(data->path, data->path);
				const std::optional<std::string> contents = path.ReadFile();

				if (contents) {
					analyser.replacements.push_back({
						start,
						end - start,
						utils::string::escape(*contents)
					});
				}
				else {
					analyser.Error("Macro `LBN_READ_FILE`: Failed to read the contents of the file!", call->location);
					analyser.GetModule().state = ModuleState::Failed;
				}
			} else {
				analyser.Error("Macro `LBN_READ_FILE`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
				analyser.GetModule().state = ModuleState::Failed;
			}
			
		}
		else {
			analyser.Error("Macro `LBN_READ_FILE`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_READ_FILE",
		MacroTime::Processing,
		MacroType::Function,
		&ReadFile
	));
}