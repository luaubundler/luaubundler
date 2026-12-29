#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
namespace {
	void ModuleName(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);

		analyser.replacements.push_back({
			start,
			end - start,
			utils::string::escape(module.name)
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_MODULE_NAME",
		MacroTime::Processing,
		MacroType::Identifier,
		&ModuleName
	));
}