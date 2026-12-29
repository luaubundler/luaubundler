#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
#include "./guard.hpp"

namespace {
	void GuardEnd(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(node);
		Module& module = analyser.GetModule();

		if (call->args.size != 0) {
			analyser.Error("Macro `LBN_DEBUG_GUARD_END`: Takes 0 arguments.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}

		const std::size_t start = analyser.GetOffset(module.source, call->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, call->location.end);

		auto guard = std::find_if(
			module.guards.rbegin(),
			module.guards.rend(),
			[](const DebugGuard& guard) {
				return !guard.end.has_value();
			}
		);

		if (guard != module.guards.rend()) {
			guard->endStart = start; 
			guard->end = end; 
			//analyser.replacements.push_back({
			//	start,
			//	end - start,
			//	""
			//});
		} else {
			analyser.Error("Macro `LBN_DEBUG_GUARD_END`: Failed to locate matching LBN_DEBUG_GUARD.", call->location);
			analyser.GetModule().state = ModuleState::Failed;
			return;
		}
	}

	const bool registered = Macros::Register(Macro(
		"LBN_DEBUG_GUARD_END",
		MacroTime::Processing,
		MacroType::Directive,
		&GuardEnd
	));
}