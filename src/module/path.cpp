#include "path.hpp"

#include <iostream>
#include <filesystem>
#include <optional> 
#include <array>
#include <algorithm>
#include <fstream>

std::optional<result> PathUtil::Resolve(std::string pPath, const bool pDirectory) const {
	try {
		if (pPath.empty())
			return std::nullopt;

		std::filesystem::path resolved = {};

		if (pPath.starts_with('.')) {
			resolved = (this->Path.parent_path() / pPath).lexically_normal();
		}

		if (pPath.starts_with('@')) {
			if (pPath.starts_with("@self/"))
				resolved = (this->Path.parent_path() / pPath.substr(pPath.find('/') + 1)).lexically_normal();
			else if (pPath == "@self")
				return std::nullopt;
			else
				pPath = pPath.substr(1, pPath.length() - 1);
		}

		if (resolved.empty())
			resolved = (this->Root / pPath).lexically_normal();

		if (pDirectory)
			if (std::filesystem::is_directory(resolved)) {
				const std::filesystem::path canonRes  = std::filesystem::canonical(resolved); 
				const std::filesystem::path canonRoot = std::filesystem::canonical(this->Root);
				const std::filesystem::path relative  = std::filesystem::relative(canonRes, canonRoot);

				std::string name = relative.string(); 
				std::replace(name.begin(), name.end(), '\\', '/');

				if (relative.begin() != relative.end() && *(relative.begin()) == "..")
					return std::nullopt;

				return result(canonRes, name, true);
			}
			else
				return std::nullopt;

		const std::array<const std::filesystem::path, 5> entries = {
			resolved,
			resolved.string() + ".lua",
			resolved.string() + ".luau",
			resolved.string() + "/init.luau",
			resolved.string() + "/init.lua"
		};

		for (const std::filesystem::path& path : entries) {
			if (std::filesystem::is_regular_file(path)) {
				const std::filesystem::path canonRes = std::filesystem::canonical(path);
				const std::filesystem::path canonRoot = std::filesystem::canonical(this->Root);
				const std::filesystem::path relative = std::filesystem::relative(canonRes, canonRoot).replace_extension();

				std::string name = relative.string();
				std::replace(name.begin(), name.end(), '\\', '/');

				if (relative.begin() != relative.end() && *(relative.begin()) == "..")
					return std::nullopt;

				return result(canonRes, name, false);
			}
		}

		return std::nullopt;
	} catch (const std::filesystem::filesystem_error& exception) {
		// std::cout << exception.what() << "\n";
		return std::nullopt;
	}
}

std::optional<std::string> PathUtil::ReadFile() const {
	std::ifstream source(Path); 

	if (source) 
		return std::string(std::istreambuf_iterator<char>(source), std::istreambuf_iterator<char>());
	else 
		return std::nullopt; 
}