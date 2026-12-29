#ifndef PATH_HPP 
#define PATH_HPP 

#include <filesystem>
#include <optional>
#include <string>

struct result {
	const std::filesystem::path path;
	const std::string name;
	const bool directory;

	result() = delete;
	result(const std::filesystem::path& path, const std::string& name, bool directory = false) : path(std::filesystem::absolute(path)), name(name), directory(directory) {};
};

class PathUtil {
private: 
	const std::filesystem::path Path;
	const std::filesystem::path Root; 
public: 
	PathUtil() = delete; 
	PathUtil(const std::filesystem::path& Path, const std::filesystem::path& Root) : Path(std::filesystem::absolute(Path)), Root(std::filesystem::absolute(Root)) {};

	std::optional<result> Resolve(std::string, const bool) const;
	std::optional<std::string> ReadFile() const;
};

#endif 