#ifndef CONFIG_HPP 
#define CONFIG_HPP 

#include "../external/tempr/wrapper.hpp"
enum class OptimisationStyle : uint8_t {
	None, Beautify, Minify
};

struct BuildConfig {
	bool debug = false; 
	FormatOptions formatOptions;
	MinifyOptions minifyOptions; 
	OptimisationStyle optimisationStyle = OptimisationStyle::Beautify;
};

#endif 