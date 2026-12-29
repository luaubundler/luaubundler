#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"

#include <string>
#include <chrono>
namespace {
	void Time(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);
		
		analyser.replacements.push_back({
			start,
			end - start,
			std::to_string(analyser.GetBundler().GetBuildTime())
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_TIME",
		MacroTime::PostComp,
		MacroType::Identifier,
		&Time
	));
}