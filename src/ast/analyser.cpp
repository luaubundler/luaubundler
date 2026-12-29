#include "analyser.hpp"
#include "../module/module.hpp"
#include "../bundler/bundler.hpp"; 
#include "../module/path.hpp"

#include <iostream>
#include <cstring>
#include <vector>
#include <filesystem>

std::optional<std::string> Analyser::ResolveString(const Luau::AstExpr* node) {
	if (!node)
		return std::nullopt;

	if (node->classIndex == Luau::AstRtti<Luau::AstExprConstantString>::value)
		return static_cast<const Luau::AstExprConstantString*>(node)->value.data;

	if (node->classIndex == Luau::AstRtti<Luau::AstExprGroup>::value)
		return ResolveString(static_cast<const Luau::AstExprGroup*>(node)->expr);

	if (node->classIndex == Luau::AstRtti<Luau::AstExprBinary>::value) {
		const Luau::AstExprBinary* binary = static_cast<const Luau::AstExprBinary*>(node);

		if (binary->op == Luau::AstExprBinary::Op::Concat) {
			const std::optional<std::string> left = ResolveString(binary->left);
			const std::optional<std::string> right = ResolveString(binary->right);

			if (left && right)
				return *left + *right;
		}
	}

	if (node->classIndex == Luau::AstRtti<Luau::AstExprLocal>::value) {
		const Luau::AstExprLocal* expression = static_cast<const Luau::AstExprLocal*>(node);

		if (auto local = locals.find(expression->local); local != locals.end())
			return local->second;
	}

	return std::nullopt;
}

struct AssignUpd {
	const Luau::AstLocal* variable;
	std::optional<std::string> value;
};

void Analyser::Error(const std::string& message, const Luau::Location& location) {
	std::ostringstream stream; 
	stream << "Warning: " << std::filesystem::relative(module.path, root) << ":" << location.begin.line << ":" << location.begin.column << " " << message;
	module.error = stream.str();
}

void Analyser::Evaluate(const Luau::AstNode* item) {
	if (item) {
		// Statements
		if (item->classIndex == Luau::AstRtti<Luau::AstStatBlock>::value) {
			for (Luau::AstStat* stat : static_cast<const Luau::AstStatBlock*>(item)->body) {
				Evaluate(stat);
			}
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatIf>::value) {
			const Luau::AstStatIf* statement = static_cast<const Luau::AstStatIf*>(item);

			Evaluate(statement->condition);
			const auto before = locals; 

			Evaluate(statement->thenbody);
			const auto tLocals = locals; 

			locals = before;

			if (statement->elsebody)
				Evaluate(statement->elsebody); 
			
			const auto eLocals = locals; 

			RestoreScope(before); 
			for (const auto& [name, value] : before) {
				const auto tValue = tLocals.find(name); 
				const auto eValue = eLocals.find(name); 

				if (tValue == tLocals.end() || eValue == eLocals.end() || tValue->second != eValue->second)
					locals[name] = std::nullopt;
				else
					locals[name] = tValue->second; 
			}
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatWhile>::value) {
			const Luau::AstStatWhile* statement = static_cast<const Luau::AstStatWhile*>(item);

			Evaluate(statement->condition);
			Evaluate(statement->body);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatRepeat>::value) {
			const Luau::AstStatRepeat* statement = static_cast<const Luau::AstStatRepeat*>(item);

			Evaluate(statement->condition);
			Evaluate(statement->body);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatReturn>::value) {
			const Luau::AstStatReturn* statement = static_cast<const Luau::AstStatReturn*>(item);

			for (const Luau::AstExpr* expression : statement->list)
				Evaluate(expression);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatExpr>::value) {
			const Luau::AstStatExpr* statement = static_cast<const Luau::AstStatExpr*>(item);

			Evaluate(statement->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatLocal>::value) {
			const Luau::AstStatLocal* statement = static_cast<const Luau::AstStatLocal*>(item);

			//for (const Luau::AstExpr* expression : statement->values) {
			//	Evaluate(expression);

			//	locals.insert({ })
			//}

			std::vector<AssignUpd> updates;
			updates.reserve(statement->vars.size);

			for (size_t i = 0; i < statement->vars.size; ++i) {
				const Luau::AstLocal* local = statement->vars.begin()[i];
				const Luau::AstExpr* value = i < statement->values.size ? statement->values.begin()[i] : nullptr;

				if (value)
					Evaluate(value);

				const auto result = ResolveString(value);
				updates.emplace_back(local, result);
			}

			for (const AssignUpd& update : updates) {
				if (update.value)
					locals.insert_or_assign(update.variable, update.value);
				else
					locals.erase(update.variable);
			}
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatFor>::value) {
			const Luau::AstStatFor* statement = static_cast<const Luau::AstStatFor*>(item);

			Evaluate(statement->from);
			Evaluate(statement->to);
			Evaluate(statement->step);
			Evaluate(statement->body);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatForIn>::value) {
			const Luau::AstStatForIn* statement = static_cast<const Luau::AstStatForIn*>(item);

			Evaluate(statement->body);
			for (const Luau::AstExpr* expression : statement->values) {
				Evaluate(expression);
			}
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatAssign>::value) {
			const Luau::AstStatAssign* statement = static_cast<const Luau::AstStatAssign*>(item);


			for (const Luau::AstExpr* expression : statement->vars) {
				Evaluate(expression);
			}

			for (const Luau::AstExpr* expression : statement->values) {
				Evaluate(expression);
			}

			std::vector<AssignUpd> updates;
			updates.reserve(statement->vars.size);

			for (size_t i = 0; i < statement->vars.size; ++i) {
				const Luau::AstExpr* local = statement->vars.begin()[i];
				const Luau::AstExpr* value = i < statement->values.size ? statement->values.begin()[i] : nullptr;

				if (local->classIndex == Luau::AstRtti<Luau::AstExprLocal>::value) {
					const Luau::AstExprLocal* LocalExpression = static_cast<const Luau::AstExprLocal*>(local);
					const Luau::AstLocal* variable = LocalExpression->local;

					auto result = ResolveString(value);

					updates.emplace_back(variable, result);
				}
			}

			for (const AssignUpd& update : updates) {
				if (update.value)
					locals.insert_or_assign(update.variable, update.value);
				else
					locals.erase(update.variable);
			}

		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatCompoundAssign>::value) {
			const Luau::AstStatCompoundAssign* statement = static_cast<const Luau::AstStatCompoundAssign*>(item);

			Evaluate(statement->var);
			Evaluate(statement->value);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatFunction>::value) {
			const Luau::AstStatFunction* statement = static_cast<const Luau::AstStatFunction*>(item);

			Evaluate(statement->name);
			Evaluate(statement->func);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatLocalFunction>::value) {
			const Luau::AstStatLocalFunction* statement = static_cast<const Luau::AstStatLocalFunction*>(item);

			locals.insert_or_assign(statement->name, std::nullopt);
			Evaluate(statement->func);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstStatClass>::value) {
			const Luau::AstStatClass* statement = static_cast<const Luau::AstStatClass*>(item);

			if (statement->declModifier == Luau::AstStatClass::DeclModifier::None)
				Evaluate(statement->exprName);

			Evaluate(statement->super);

			for (const Luau::AstClassMember& member : statement->members) {
				const Luau::AstClassMethod* method = member.get_if<Luau::AstClassMethod>();
				if (method)
					Evaluate(method->function);
			}
		}

		// Expressions 
		if (item->classIndex == Luau::AstRtti<Luau::AstExprGroup>::value) {
			const Luau::AstExprGroup* expression = static_cast<const Luau::AstExprGroup*>(item);

			Evaluate(expression->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprCall>::value) {
			const Luau::AstExprCall* call = static_cast<const Luau::AstExprCall*>(item);
			if (call->func) {
				Evaluate(call->func);
				if (call->func->classIndex == Luau::AstRtti<Luau::AstExprGlobal>::value) {
					const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(call->func);
					const std::string name = std::string(global->name.value);
					const std::size_t offset = GetOffset(module.source, global->location.begin);

					if (WithinGuard(offset) && name != "LBN_DEBUG_GUARD" && name != "LBN_DEBUG_GUARD_END")
						return; 

					if (strcmp(global->name.value, "require") == 0 && call->args.size > 0) {
						const Luau::AstExpr* argument	     = *(call->args.begin());
						const std::optional<std::string> res = ResolveString(argument);

						if (res) {
							const std::optional<result> data = this->util.Resolve(*res, false);

							if (data) {
								if (mode == AnalysisMode::Processing) {
									Module dependency(data->name, data->path, ModuleState::Discovered, {});
									bundler.Add(dependency);
									replacements.push_back({ GetOffset(module.source, call->location.begin), GetOffset(module.source, call->location.end) - GetOffset(module.source, call->location.begin), "LBN_REQUIRE(\"" + data->name + "\")" });
								}

								if (std::find(module.dependencies.begin(), module.dependencies.end(), data->name) == module.dependencies.end())
									module.dependencies.push_back(data->name); 
							}
							else {
								Analyser::Error("Failed to resolve require() call", call->location);
								module.state = ModuleState::Failed;
							}
						} else {
							Analyser::Error("Failed to resolve require() call", call->location);
							module.state = ModuleState::Failed;
						}
					}
					else if (name.starts_with("LBN_")) {
						if (mode == AnalysisMode::Processing || name == "LBN_DEBUG_GUARD" || name == "LBN_DEBUG_GUARD_END")
							bundler.GetMacros().Process(name, call, *this, offset);
					}
				}
			}

			for (const Luau::AstExpr* argument : call->args)
				Evaluate(argument);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprIndexName>::value) {
			const Luau::AstExprIndexName* expression = static_cast<const Luau::AstExprIndexName*>(item);

			Evaluate(expression->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprIndexExpr>::value) {
			const Luau::AstExprIndexExpr* expression = static_cast<const Luau::AstExprIndexExpr*>(item);

			Evaluate(expression->expr);
			Evaluate(expression->index);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprFunction>::value) {
			const Luau::AstExprFunction* expression = static_cast<const Luau::AstExprFunction*>(item);

			Evaluate(expression->body);
			for (const Luau::AstAttr* data : expression->attributes)
				for (const Luau::AstExpr* argument : data->args)
					Evaluate(argument);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprTable>::value) {
			const Luau::AstExprTable* expression = static_cast<const Luau::AstExprTable*>(item);

			for (const Luau::AstExprTable::Item& item : expression->items) {
				Evaluate(item.key);
				Evaluate(item.value);
			}
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprUnary>::value) {
			const Luau::AstExprUnary* expression = static_cast<const Luau::AstExprUnary*>(item);

			Evaluate(expression->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprBinary>::value) {
			const Luau::AstExprBinary* expression = static_cast<const Luau::AstExprBinary*>(item);

			Evaluate(expression->left);
			Evaluate(expression->right);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprTypeAssertion>::value) {
			const Luau::AstExprTypeAssertion* expression = static_cast<const Luau::AstExprTypeAssertion*>(item);

			Evaluate(expression->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprIfElse>::value) {
			const Luau::AstExprIfElse* expression = static_cast<const Luau::AstExprIfElse*>(item);

			Evaluate(expression->condition);
			Evaluate(expression->trueExpr);
			Evaluate(expression->falseExpr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprInterpString>::value) {
			const Luau::AstExprInterpString* expression = static_cast<const Luau::AstExprInterpString*>(item);

			for (const Luau::AstExpr* expr : expression->expressions)
				Evaluate(expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprInstantiate>::value) {
			const Luau::AstExprInstantiate* expression = static_cast<const Luau::AstExprInstantiate*>(item);

			Evaluate(expression->expr);
		}

		if (item->classIndex == Luau::AstRtti<Luau::AstExprGlobal>::value) {
			const Luau::AstExprGlobal* global = static_cast<const Luau::AstExprGlobal*>(item); 
			const std::string name = std::string(global->name.value);
			if (name.starts_with("LBN_")) {
				if (mode == AnalysisMode::Processing)
					bundler.GetMacros().Process(name, global, *this, GetOffset(module.source, global->location.begin));
			}
		}
	}
}

void Analyser::RestoreScope(const decltype(locals)& original) {
	for (auto i = locals.begin(); i != locals.end();)
		if (!original.contains(i->first))
			i = locals.erase(i);
		else
			++i; 
}

std::size_t Analyser::GetOffset(const std::string& source, const Luau::Position& position) {
	std::size_t offset  = 0; 
	unsigned int line   = 0; 
	unsigned int column = 0; 

	while (offset < source.size()) {
		if (line == position.line && column == position.column)
			return offset;

		if (source[offset] == '\n') {
			++line; 
			column = 0;
		} else 
			++column; 

		++offset;
	}

	return offset; 
}

Module& Analyser::GetModule() const {
	return module;
}

Bundler& Analyser::GetBundler() const {
	return bundler; 
};

void Analyser::SetPhase(MacroTime phase) {
	this->phase = phase; 

	if (phase == MacroTime::PostComp)
		locals.clear();
}

MacroTime Analyser::GetPhase() const {
	return this->phase;
}

const PathUtil& Analyser::GetUtil() const {
	return util; 
};

const std::filesystem::path& Analyser::GetRoot() const {
	return root; 
}

const bool Analyser::WithinGuard(const std::size_t offset) const {
	if (bundler.GetConfig().debug)
		return false; 

	for (const DebugGuard& guard : module.guards) {
		if (!guard.end.has_value() && guard.start < offset)
			return true; 

		if (guard.start < offset && *guard.end > offset)
			return true; 
	}

	return false; 
}