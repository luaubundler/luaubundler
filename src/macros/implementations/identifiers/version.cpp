#include "../../macros.hpp"
#include "../../../utils/string.hpp"
#include "../../../config/version.hpp"

#include "../../../ast/analyser.hpp"
namespace {
	void Version(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);

		std::string source = utils::string::escape(_bundler_version);
		analyser.replacements.push_back({
			start,
			end - start,
			source
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_VERSION",
		MacroTime::Processing,
		MacroType::Identifier,
		&Version
	));
}