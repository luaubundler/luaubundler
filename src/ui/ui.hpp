#ifndef UI_HPP 
#define UI_HPP 

#include <windows.h>
#include <objbase.h>
#include <ShObjIdl.h>
#include <imgui.h>

#include <filesystem>
#include <vector>
#include <string>
#include <mutex>
#include <thread>
#include <atomic>

#include "../bundler/bundler.hpp"

enum class BuildStatus : uint8_t {
	Idle, Bundling, Success, Failed
};

enum class LogType : uint8_t {
	Error, Warning, Success, Info
};

struct Log {
	const std::string message; 
	LogType type; 
};

struct BuildStats {
	std::string output; 
	double time = 0.0;
	std::size_t modules = 0;
};

class UI {
	private: 
		BuildStatus status = BuildStatus::Idle; 

		std::mutex logMutex; 
		std::vector<Log> logs; 

		std::thread buildThread; 
		std::atomic<bool> buildFinished = false; 

		BundlerOutput bundlerOutput;
	public: 
		void Run(); 
		std::optional<std::filesystem::path> OpenFileSelector(bool, bool);
		std::optional<std::filesystem::path> SaveFileSelector();

		const BuildStatus& GetBuildStatus() const; 
		void SetBuildStatus(BuildStatus); 
		const std::string str() const; 

		void AddLog(const std::string&, LogType);
		std::vector<Log> GetLogs();
		void ClearLogs();

		ImVec4 GetLogColour(LogType type) const;
		ImVec4 GetBuildStatusColour(BuildStatus type) const;
		std::string GetLogPrefix(LogType type) const; 
		BundlerOutput& GetBundlerOutput(); 
};

#endif 