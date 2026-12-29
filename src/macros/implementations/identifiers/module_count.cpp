#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"

#include <string>
namespace {
	void ModuleCount(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);
		const size_t count = analyser.GetBundler().GetProcessedModules(); 
		analyser.replacements.push_back({
			start,
			end - start,
			std::to_string(count)
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_MODULE_COUNT",
		MacroTime::PostComp,
		MacroType::Identifier,
		&ModuleCount
	));
}