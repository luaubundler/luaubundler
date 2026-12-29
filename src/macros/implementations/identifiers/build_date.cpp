#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"

#include "../../../utils/string.hpp"
#include "../../../ast/analyser.hpp"
namespace {
	void Build(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);

		analyser.replacements.push_back({
			start,
			end - start,
			utils::string::escape(analyser.GetBundler().GetBuild())
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_BUILD_DATE",
		MacroTime::Processing,
		MacroType::Identifier,
		&Build
	));
}