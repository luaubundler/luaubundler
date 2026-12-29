#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../utils/json.hpp"
#include "../../../ast/analyser.hpp"
#include "../../../module/path.hpp"

#include <nlohmann/json.hpp>
#include <string>
namespace {
	void LoadJSON(const Luau::AstNode* node, Analyser& analyser) {
		using json = nlohmann::json; 
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		const Module& module = analyser.GetModule();

		if (call->args.size != 1) {
			analyser.Error("Macro `LBN_LOAD_JSON`: Takes one argument: path (type: string) i.e LBN_LOAD_JSON('somejson.json')", call->location);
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
				const PathUtil path(data->path, data->path);
				const std::optional<std::string> contents = path.ReadFile();

				if (contents) {
					try {
						const json data = json::parse(*contents);
						const std::optional<std::string> result = utils::json::ProcessJSON(data); 

						if (result) {
							analyser.replacements.push_back({
								start,
								end - start,
								std::string(*result)
							});
						} else {
							analyser.Error("Macro `LBN_LOAD_JSON`: Failed to convert JSON object to Luau table.", call->location);
							analyser.GetModule().state = ModuleState::Failed;
							return;
						}
					}
					catch (const json::parse_error& exception) {
						std::cout << exception.what() << std::endl; 
						analyser.Error(
							std::string("Macro `LBN_LOAD_JSON`: Failed to parse the JSON file: " + std::string(exception.what())).c_str(),
						call->location);
						analyser.GetModule().state = ModuleState::Failed;
					}
				}
				else {
					analyser.Error("Macro `LBN_LOAD_JSON`: Failed to read the contents of the JSON file!", call->location);
					analyser.GetModule().state = ModuleState::Failed;
				}
			}
			else {
				analyser.Error("Macro `LBN_LOAD_JSON`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
				analyser.GetModule().state = ModuleState::Failed;
			}

		}
		else {
			analyser.Error("Macro `LBN_LOAD_JSON`: Failed to resolve the path argument. Refer to the documentation for the use case.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_LOAD_JSON",
		MacroTime::Processing,
		MacroType::Function,
		&LoadJSON
	));
}