#ifndef TEMPER_H
#define TEMPER_H

#include <cstdint>

struct TemprResult {
	char* output;
	char* error; 
};

extern "C" {
	TemprResult tempr_format(const char* source, std::uint32_t indentStyle, std::uint32_t indentWidth, std::uint32_t columnWidth, bool removeTypes);
	TemprResult tempr_minify(const char* source, std::uint32_t renameLocals, bool removeTypes);
	void tempr_result_free(TemprResult result);
}

#endif 