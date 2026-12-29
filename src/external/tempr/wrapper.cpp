#include "wrapper.hpp"

#include <stdexcept>
#include <memory>
#include <iostream>

std::string tempr::format(const FormatOptions& options) {
	ResultGuard guard(tempr_format(
		options.source,
		static_cast<std::uint32_t>(options.indentStyle),
		options.indentWidth,
		options.columnWidth,
		options.removeTypes
	));

	const TemprResult& result = guard.get();

	if (result.error) {
		std::cout << result.error;
		throw std::runtime_error(result.error);
	}
	
	return result.output;
}

std::string tempr::minify(const MinifyOptions& options) {
	ResultGuard guard(tempr_minify(
		options.source,
		static_cast<std::uint32_t>(options.renameLocals),
		options.removeTypes
	));

	const TemprResult& result = guard.get();

	if (result.error)
		throw std::runtime_error(result.error);
	
	return result.output; 
}