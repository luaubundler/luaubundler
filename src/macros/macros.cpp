#include "macros.hpp"
#include "../ast/analyser.hpp"
#include "../bundler/bundler.hpp"

std::unordered_map<std::string, Macro>& Macros::GetMacros() {
	static std::unordered_map<std::string, Macro> macros; 
	return macros; 
};


[[nodiscard]] bool Macros::Register(const Macro& macro) {
	auto [item, inserted] = Macros::GetMacros().try_emplace(macro.identifier, macro); 
	return inserted; 
}

void Macros::Process(const std::string& name, const Luau::AstNode* node, Analyser& analyser, const std::size_t offset) {
	auto& registry = GetMacros(); 
	auto  item	   = registry.find(name);

	if (item == registry.end() || item->second.time != analyser.GetPhase())
		return; 

	if (analyser.WithinGuard(offset) && (item->second.identifier != "LBN_DEBUG_GUARD" && item->second.identifier != "LBN_DEBUG_GUARD_END"))
		return; 

	if (
		((item->second.type == MacroType::Function || item->second.type == MacroType::Directive) && node->classIndex == Luau::AstRtti<Luau::AstExprCall>::value)
		||
		((item->second.type == MacroType::Identifier) && node->classIndex == Luau::AstRtti<Luau::AstExprGlobal>::value)
	) {
		item->second.func(node, analyser);

		if (analyser.GetModule().state != ModuleState::Failed)
			analyser.GetBundler().Log("Module: " + analyser.GetModule().name + " successfully processed macro " + item->second.identifier);
	}
}