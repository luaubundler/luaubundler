#include "../../macros.hpp"
#include "../../../bundler/bundler.hpp"
#include "../../../utils/string.hpp"

#include "../../../ast/analyser.hpp"
#include <algorithm>
namespace {
	void Source(const Luau::AstNode* node, Analyser& analyser) {
		const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(node);
		const Module& module = analyser.GetModule();

		const std::size_t start = analyser.GetOffset(module.source, global->location.begin);
		const std::size_t end = analyser.GetOffset(module.source, global->location.end);

		std::string source = utils::string::escape(module.path.lexically_normal().string());
		std::replace(source.begin(), source.end(), '\\', '/'); 
		analyser.replacements.push_back({
			start,
			end - start,
			source
		});
	}

	const bool registered = Macros::Register(Macro(
		"LBN_SOURCE",
		MacroTime::Processing,
		MacroType::Identifier,
		&Source
	));
}