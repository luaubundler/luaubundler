#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
#include "./guard.hpp"

namespace {
	void Guard(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		Module& module = analyser.GetModule();

		if (call->args.size != 0) {
			analyser.Error("Macro `LBN_DEBUG_GUARD_END`: Takes 0 arguments.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}

		const std::size_t start = analyser.GetOffset(module.source, call->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, call->location.end);

		module.guards.emplace_back(start, end, call->location);
		//analyser.replacements.push_back({
		//	start,
		//	end - start,
		//	""
		//});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_DEBUG_GUARD",
		MacroTime::Processing,
		MacroType::Directive,
		&Guard
	));
}