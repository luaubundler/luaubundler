#ifndef MACROS_HPP 
#define MACROS_HPP 

#include <string>
#include <unordered_map>

#include "Luau/Ast.h"

class Analyser;

enum class MacroTime {
	PreComp, Processing, PostComp 
};

enum class MacroType {
	Identifier, Directive, Function
};

struct Macro {
	const std::string identifier; 
	const MacroTime time; 
	const MacroType type; 
	void (*func)(const Luau::AstNode* node, Analyser& analyser);

	Macro(
		const std::string& identifier,
		MacroTime time,
		MacroType type,
		void (*func)(const Luau::AstNode*, Analyser&)
	) : identifier(identifier), time(time), type(type), func(func) {};
};

class Macros {
public: 
	void PreComp(); 
	void Process(const std::string& name, const Luau::AstNode* node, Analyser& analyser, const std::size_t); 
	void PostComp();
	static [[nodiscard]] bool Register(const Macro& macro); 
	static std::unordered_map<std::string, Macro>& GetMacros();
};

#endif 