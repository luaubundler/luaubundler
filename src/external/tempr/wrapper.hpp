#ifndef WRAPPER_HPP
#define WRAPPER_HPP 

#include "./tempr.h"

#include <cstdint>
#include <string>

enum class IndentStyle : std::uint32_t {
	Spaces, Tabs
};

struct FormatOptions {
	const char* source; 
	IndentStyle indentStyle = IndentStyle::Spaces;
	std::uint32_t indentWidth = 2; 
	std::uint32_t columnWidth = 80; 
	bool removeTypes = false;

	FormatOptions() = delete; 
	FormatOptions(const char* source) : source(source) {};
};

enum class RenameMode : std::uint32_t {
	None, Shortest, Unique
};

struct MinifyOptions {
	const char* source; 
	RenameMode renameLocals = RenameMode::None; 
	bool removeTypes  = false; 

	MinifyOptions() = delete;
	MinifyOptions(const char* source) : source(source) {};
};

class ResultGuard {
private: 
	TemprResult result; 

public: 
	ResultGuard() = delete; 
	ResultGuard(TemprResult res) : result(res) {};
	~ResultGuard() {
		tempr_result_free(result);
	}

	const TemprResult& get() const {
		return result; 
	}
};

namespace tempr {
	std::string format(const FormatOptions&);
	std::string minify(const MinifyOptions&);
}


#endif  