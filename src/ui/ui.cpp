#include "./ui.hpp"

#include <iostream>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <objbase.h>
#include <ShObjIdl.h>

#include <algorithm>
#include <filesystem>
#include <optional>
#include <cctype>
#include <stdlib.h>
#include <string.h>
#include <chrono>
#include <thread>

#include "misc/cpp/imgui_stdlib.h"
#include "../bundler/bundler.hpp"

#define NL '\n'

static constexpr COMDLG_FILTERSPEC filters[] = {
	{ L"Luau and Lua files", L"*.luau;*.lua" },
	{ L"Luau files", L"*.luau" },
	{ L"Lua files", L"*.lua" }
};  
static constexpr auto deleter = [](PWSTR file) {
	CoTaskMemFree(file);
};

void UI::SetBuildStatus(BuildStatus status) {
	this->status = status;
}

const BuildStatus& UI::GetBuildStatus() const {
	return this->status; 
}

const std::string UI::str() const {
	switch (status) {
		case BuildStatus::Idle: 
			return "Idle";
		case BuildStatus::Bundling:
			return "Bundling..";
		case BuildStatus::Success:
			return "Success";
		case BuildStatus::Failed:
			return "Failed";
	}

	return "Unknown";
}

void UI::AddLog(const std::string& message, LogType type) {
	std::lock_guard<std::mutex> lock(logMutex);
	logs.emplace_back(message, type); 
}

void UI::ClearLogs() {
	std::lock_guard<std::mutex> lock(logMutex);
	logs.clear();
}

std::string UI::GetLogPrefix(LogType type) const {
	switch (type) {
		case LogType::Error:
			return "[Error]";
		case LogType::Warning:
			return "[Warning]";
		case LogType::Success:
			return "[Success]";
		case LogType::Info:
			return "[Info]";
	}


	return "[Uknown]";
}

ImVec4 UI::GetLogColour(LogType type) const {
	switch (type) {
		case LogType::Error:
			return { 0.94f, 0.32f, 0.32f, 1.0f };
		case LogType::Warning:
			return { 0.91f, 0.71f, 0.35f, 1.0f };
		case LogType::Success:
			return { 0.35f, 0.78f, 0.52f, 1.0f };
		case LogType::Info:
			return { 0.40f, 0.65f, 0.91f, 1.0f };
	}

	return { 0.0f, 0.0f, 0.0f, 0.0f };
}

ImVec4 UI::GetBuildStatusColour(BuildStatus type) const {
	switch (type) {
		case BuildStatus::Failed:
			return { 0.94f, 0.32f, 0.32f, 1.0f };
		case BuildStatus::Idle:
			return { 0.91f, 0.71f, 0.35f, 1.0f };
		case BuildStatus::Success:
			return { 0.35f, 0.78f, 0.52f, 1.0f };
		case BuildStatus::Bundling:
			return { 0.40f, 0.65f, 0.91f, 1.0f };
	}

	return { 0.0f, 0.0f, 0.0f, 0.0f };
}

std::vector<Log> UI::GetLogs() {
	std::lock_guard<std::mutex> lock(logMutex);
	return logs; 
}


BundlerOutput& UI::GetBundlerOutput() {
	return bundlerOutput; 
}

std::optional<std::filesystem::path> UI::SaveFileSelector() {
	Microsoft::WRL::ComPtr<IFileSaveDialog> dialog = nullptr;
	HRESULT result = CoCreateInstance(
		CLSID_FileSaveDialog,
		nullptr,
		CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(dialog.GetAddressOf())
	);

	if (FAILED(result)) {
		std::cout << "Failed to create file save dialog\n";
		return std::nullopt;
	}


	result = dialog->SetDefaultExtension(L"luau");
	if (FAILED(result)) {
		std::cout << "Failed to set default extension\n";
		return std::nullopt;
	}

	result = dialog->SetFileName(L"output.luau");
	if (FAILED(result)) {
		std::cout << "Failed to set default name\n";
		return std::nullopt;
	}

	result = dialog->SetOptions(FOS_OVERWRITEPROMPT);

	if (FAILED(result)) {
		std::cout << "Failed to set overwrite warning\n";
		return std::nullopt;
	}

	COMDLG_FILTERSPEC filter[1];
	filter[0].pszName = L"All files";
	filter[0].pszSpec = L"*.*";

	dialog->SetFileTypes(1, filter);

	result = dialog->Show(nullptr);
	if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
		std::cout << "User cancelled\n";
		return std::nullopt;
	}
	else if (FAILED(result)) {
		std::cout << "Failed to show dialog\n";
		return std::nullopt;
	}

	Microsoft::WRL::ComPtr<IShellItem> item = nullptr;
	result = dialog->GetResult(item.GetAddressOf());

	if (FAILED(result)) {
		std::cout << "Failed to receive selected item\n";
		return std::nullopt;
	}

	PWSTR temp; 
	std::unique_ptr<wchar_t, decltype(deleter)> file(nullptr, deleter);
	result = item->GetDisplayName(SIGDN_FILESYSPATH, &temp);

	if (FAILED(result)) {
		std::cout << "Failed to retrieve file path\n";
		return std::nullopt;
	}

	file.reset(temp);

	std::filesystem::path path(file.get());

	return path; 
}

std::optional<std::filesystem::path> UI::OpenFileSelector(bool folder=false, bool fileFilters = false) {
	if (folder && fileFilters) {
		std::cout << "Folders and file filters cannot both be true at the same time." << NL;
		return std::nullopt; 
	}

	Microsoft::WRL::ComPtr<IFileOpenDialog> dialog = nullptr; 
	HRESULT result = CoCreateInstance(
		CLSID_FileOpenDialog,
		nullptr,
		CLSCTX_INPROC_SERVER,
		IID_PPV_ARGS(dialog.GetAddressOf())
	);

	if (FAILED(result)) {
		std::cout << "Failed to create file dialog\n";
		return std::nullopt;
	}

	FILEOPENDIALOGOPTIONS options; 

	if (FAILED(dialog->GetOptions(&options))) {
		std::cout << "Failed to get dialog options\n";
		return std::nullopt;
	}


	if (fileFilters && FAILED(dialog->SetFileTypes(ARRAYSIZE(filters), filters))) {
		std::cout << "Failed to set file dialog types\n";
		return std::nullopt;
	}

	if (FAILED(dialog->SetOptions(options | (folder ? FOS_PICKFOLDERS : 0) | FOS_FORCEFILESYSTEM))) {
		std::cout << "Failed to set dialog options\n";
		return std::nullopt;
	}

	result = dialog->Show(nullptr);
	if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
		std::cout << "User cancelled\n";
		return std::nullopt;
	} else if (FAILED(result)) {
		std::cout << "Failed to show dialog\n";
		return std::nullopt;
	}

	Microsoft::WRL::ComPtr<IShellItem> item = nullptr;
	result = dialog->GetResult(item.GetAddressOf());

	if (FAILED(result)) {
		std::cout << "Failed to receive selected item\n";
		return std::nullopt;
	}

	PWSTR temp = nullptr; 
	std::unique_ptr<wchar_t, decltype(deleter)> file(nullptr, deleter);
	result = item->GetDisplayName(SIGDN_FILESYSPATH, &temp);

	if (FAILED(result)) {
		std::cout << "Failed to retrieve file path\n";
		return std::nullopt;
	}

	file.reset(temp);
	

	std::filesystem::path path(file.get());
	
	try {
		if (folder && !std::filesystem::is_directory(path)) {
			std::cout << "Incorrectly selected\n";
			return std::nullopt;
		}

		std::string extension = path.extension().string();
		std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) { return std::tolower(c); });
		if (fileFilters && !(extension == ".luau" || extension == ".lua")) {
			std::cout << "Incorrectly selected\n";
			return std::nullopt;
		}
	} catch (const std::filesystem::filesystem_error& exception) {
		std::cout << "There was an error when verifying the selected item\n" << exception.what() << NL; 
		return std::nullopt;
	}

	return path;
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
	HWND hwnd,
	UINT msg,
	WPARAM wParam,
	LPARAM lParam
);

LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
	if (ImGui_ImplWin32_WndProcHandler(hwnd, message, wParam, lParam))
		return true;

	switch (message) {
		case WM_DESTROY: 
			PostQuitMessage(0);
			break; 
	}

	return DefWindowProcW(hwnd, message, wParam, lParam);
}
enum class Page : std::uint8_t { Project, Modules, Settings };
void UI::Run() {
	HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	if (FAILED(result)) {
		std::cout << "Failed to initialise COM\n";
		return; 
	}

	WNDCLASSEXW wc = {}; 

	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.style  = CS_CLASSDC; 
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandleW(nullptr);
	wc.lpszClassName = L"Luaubundler";

	if (!RegisterClassExW(&wc)) {
		std::cout << "Failed to register class" << NL;
		return;
	}

	HWND hwnd = CreateWindowW(
		wc.lpszClassName,
		L"Luaubundler",
		WS_OVERLAPPEDWINDOW,
		100,
		100,
		0,
		0,
		nullptr,
		nullptr,
		wc.hInstance,
		nullptr
	);

	if (!hwnd) {
		std::cout << "Failed to create the window" << NL;
		UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return;
	}

	DXGI_SWAP_CHAIN_DESC swapchain = {}; 
	swapchain.BufferCount = 2; 
	swapchain.BufferDesc.Width = 0; 
	swapchain.BufferDesc.Height = 0; 
	swapchain.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapchain.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapchain.BufferDesc.RefreshRate.Numerator = 60;
	swapchain.BufferDesc.RefreshRate.Denominator = 1;
	swapchain.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapchain.OutputWindow = hwnd;
	swapchain.SampleDesc.Count = 1;
	swapchain.Windowed = TRUE;
	swapchain.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	ID3D11Device* device = nullptr;
	ID3D11DeviceContext* deviceContext = nullptr;
	IDXGISwapChain* swapChain = nullptr;

	D3D_FEATURE_LEVEL featureLevel;

	const D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_11_0,
		D3D_FEATURE_LEVEL_10_0
	};

	HRESULT hr = D3D11CreateDeviceAndSwapChain(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		0,
		featureLevels,
		ARRAYSIZE(featureLevels),
		D3D11_SDK_VERSION,
		&swapchain,
		&swapChain,
		&device,
		&featureLevel,
		&deviceContext
	);

	if (FAILED(hr)) {
		std::cout << "Failed to create Direct3D device" << NL;

		if (swapChain) swapChain->Release();
		if (deviceContext) deviceContext->Release();
		if (device) device->Release();

		DestroyWindow(hwnd);
		UnregisterClassW(wc.lpszClassName, wc.hInstance);
		return;
	}

	ID3D11Texture2D* backBuffer = nullptr;
	ID3D11RenderTargetView* renderTargetView = nullptr;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();

	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	ImGuiStyle& style = ImGui::GetStyle();

	if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
		style.WindowRounding = 0.0f;
		style.Colors[ImGuiCol_WindowBg].w = 1.0f;
	}

	if (!ImGui_ImplWin32_Init(hwnd)) {
		std::cout << "Failed to initialise ImGui Win32 backend" << NL;
		return;
	}

	if (!ImGui_ImplDX11_Init(device, deviceContext)) {
		std::cout << "Failed to initialise ImGui DirectX 11 backend" << NL;
		return;
	}

	hr = swapChain->GetBuffer(0,IID_PPV_ARGS(&backBuffer));

	if (FAILED(hr)) {
		std::cout << "Failed to retrieve back buffer" << NL;
		return;
	}

	hr = device->CreateRenderTargetView(backBuffer, nullptr,&renderTargetView);

	backBuffer->Release();

	if (FAILED(hr)) {
		std::cout << "Failed to create render target view" << NL;
		return;
	}

	UpdateWindow(hwnd);

	MSG msg = {};
	bool done = false;

	Page page = Page::Project;

	std::string projectPath = "";
	std::string inputFile = "";
	std::string outputFile = "";

	BuildConfig config = {
		false, // debug 
		{ "" },
		{ "" }
	};
	BuildStats stats = {};

	const char* optimisationStyles[] = { "None", "Beautify", "Minify" };
	const char* indentStyles[] = { "Spaces", "Tabs" };
	const char* renameModes[] = { "None", "Shortest", "Unique" };

	const std::uint32_t minIndent = 1;
	const std::uint32_t maxIndent = 8;

	const std::uint32_t minColumn = 40;
	const std::uint32_t maxColumn = 200;

	bool open = true; 

	HICON icon = static_cast<HICON>(LoadImageW(
		GetModuleHandleW(nullptr),
		MAKEINTRESOURCEW(101),
		IMAGE_ICON,
		0,
		0,
		LR_DEFAULTSIZE
	));

	while (!done && open) {
		while (PeekMessageW(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
			TranslateMessage(&msg);
			DispatchMessageW(&msg);

			if (msg.message == WM_QUIT)
				done = true;
		}

		if (done)
			break;

		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();


		ImGui::SetNextWindowSize(ImVec2(1000.0f, 650.0f), ImGuiCond_FirstUseEver);
		ImGui::Begin("Luaubundler", &open,  ImGuiWindowFlags_NoDocking);

		static bool iconAssigned = false;

		if (!iconAssigned && icon) {
			ImGuiViewport* viewport = ImGui::GetWindowViewport();

			if (viewport && viewport->PlatformHandleRaw) {
				HWND viewportHwnd = static_cast<HWND>(viewport->PlatformHandleRaw);

				SendMessageW(viewportHwnd, WM_SETICON, ICON_BIG,
					reinterpret_cast<LPARAM>(icon));

				SendMessageW(viewportHwnd, WM_SETICON, ICON_SMALL,
					reinterpret_cast<LPARAM>(icon));

				iconAssigned = true;
			}
		}

		ImGui::BeginChild("Sidebar", ImVec2(200.0f, 0.0f));
		ImGui::Text("Navigation");
		ImGui::Separator();

		if (ImGui::Button("Project"))
			page = Page::Project;

		if (ImGui::Button("Settings"))
			page = Page::Settings;

		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::BeginChild("Content", ImVec2(0.0f, 0.0f));

		switch (page) {
		case Page::Project: {
			ImGui::SeparatorText("Project Configuration");

			std::string str = UI::str();
			std::string total = "Status: " + str;

			//float remaining = ImGui::GetContentRegionAvail().x;
			//float size = ImGui::CalcTextSize(total.c_str()).x + ImGui::CalcTextSize("Status: ").x - 25.0f;

			// ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (remaining - size));

			ImGui::TextUnformatted("Status: ");
			ImGui::SameLine();

			ImVec2 pos = ImGui::GetCursorScreenPos();
			ImGui::GetWindowDrawList()->AddCircleFilled(
				ImVec2(pos.x, pos.y + ImGui::GetTextLineHeight() / 2.0f),
				4.0f,
				ImGui::ColorConvertFloat4ToU32(GetBuildStatusColour(status))
			);
			ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 15.0f);
			ImGui::TextColored(GetBuildStatusColour(status), "%s", str.c_str());

			ImGui::InputText("Directory", &projectPath, ImGuiInputTextFlags_ReadOnly);
			ImGui::SameLine();
			if (ImGui::Button("Select Dir")) {
				auto directory = UI::OpenFileSelector(true);

				if (directory) {
					projectPath = directory->string();
				}
			}

			ImGui::InputText("Input File", &inputFile, ImGuiInputTextFlags_ReadOnly);
			ImGui::SameLine();
			if (ImGui::Button("Select Input")) {
				auto input = UI::OpenFileSelector(false, true);

				if (input) {
					inputFile = input->string();
				}
			}

			ImGui::InputText("Output File", &outputFile, ImGuiInputTextFlags_ReadOnly);
			ImGui::SameLine();
			if (ImGui::Button("Select Output")) {
				auto output = UI::SaveFileSelector();

				if (output) {
					outputFile = output->string();
				}
			}

			ImGui::Separator();
			ImGui::BeginDisabled(status == BuildStatus::Bundling);
			if (ImGui::Button("Bundle")) {
				if (projectPath.empty()) {
					UI::AddLog("Select a valid directory path.", LogType::Error);
				}
				else if (inputFile.empty()) {
					UI::AddLog("Select a valid input file.", LogType::Error);
				}
				else if (outputFile.empty()) {
					UI::AddLog("Select a valid output path.", LogType::Error);
				}
				else {
					const std::filesystem::path proj(projectPath);
					const std::filesystem::path inp(inputFile);
					const std::filesystem::path out(outputFile);

					bool except = false;
					try {
						if (!std::filesystem::is_directory(proj)) {
							UI::AddLog("The supplied directory path is not a directory.", LogType::Error);
							except = true;
						}
						else if (!std::filesystem::is_regular_file(inp)) {
							UI::AddLog("The supplied input file is not a valid regular file.", LogType::Error);
							except = true;
						}
						else if (!out.parent_path().empty() && !std::filesystem::is_directory(out.parent_path())) {
							UI::AddLog("The supplied output path must have a parent path.", LogType::Error);
							except = true;
						}
						else {
							std::filesystem::path relative = std::filesystem::relative(inp, proj).lexically_normal();

							if (relative.empty() || *relative.begin() == "..") {
								UI::AddLog("The supplied input file must be within the project root.", LogType::Error);
								except = true;
							}
						}
					}
					catch (const std::filesystem::filesystem_error& exception) {
						except = true;
						UI::AddLog(exception.what(), LogType::Error);
					}

					if (!except) {
						UI::ClearLogs();
						UI::AddLog("Beginning Bundling..", LogType::Info);

						buildFinished = false;
						UI::SetBuildStatus(BuildStatus::Bundling);

						buildThread = std::thread([this, inp, proj, out, config, &stats]() {
							Bundler bundler(inp, proj, out, config, [this](const std::string& message) {
								this->AddLog(message, LogType::Info);
								});
							BundlerResult result = bundler.Run();

							this->bundlerOutput.result = result;

							if (result.status == BundlerStatus::Success) {
								this->bundlerOutput.output = out.lexically_normal().string();
								this->bundlerOutput.time = bundler.GetBuildTime();
								this->bundlerOutput.modules = bundler.GetModules().size();
							}

							buildFinished = true;
							});
					}
				}
			}
			ImGui::EndDisabled();

			if (buildFinished && buildThread.joinable()) {
				buildThread.join();

				if (bundlerOutput.result.status == BundlerStatus::Success) {
					UI::AddLog(bundlerOutput.result.message, LogType::Success);
					UI::SetBuildStatus(BuildStatus::Success);

					stats.output = bundlerOutput.output;
					stats.modules = bundlerOutput.modules;
					stats.time = bundlerOutput.time;
				}
				else {
					UI::AddLog(bundlerOutput.result.message, LogType::Error);
					UI::SetBuildStatus(BuildStatus::Failed);
				}
			}

			ImGui::SeparatorText("Console");
			ImGui::BeginChild("Console", ImVec2(0, 200), true);
			{
				for (const Log& log : UI::GetLogs()) {
					ImGui::TextColored(GetLogColour(log.type), "%s", GetLogPrefix(log.type).c_str());
					ImGui::SameLine();
					ImGui::PushTextWrapPos(0.0f);
					ImGui::TextUnformatted(log.message.c_str());
					ImGui::PopTextWrapPos();
				}
			}

			if (status == BuildStatus::Success && !stats.output.empty() && stats.time && stats.modules) {
				std::ostringstream time;
				time << "Time taken: " << stats.time << "ms";

				std::ostringstream mods;
				mods << "Processed modules: " << stats.modules;

				ImGui::SeparatorText("Build Statistics");
				ImGui::TextUnformatted(std::string("Output: " + stats.output).c_str());
				ImGui::TextUnformatted(time.str().c_str());
				ImGui::TextUnformatted(mods.str().c_str());
			}

			if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
				ImGui::SetScrollHereY(1.0f);
			ImGui::EndChild();
			break;
		}

		case Page::Settings: {
			ImGui::Text("Settings");

			float width = ImGui::GetContentRegionAvail().x;

			ImGui::BeginChild("MainSettingsSection", ImVec2(width / 3, 0));
			ImGui::SeparatorText("Main");
			ImGui::Checkbox("Debug Mode", &config.debug);

			ImGui::TextWrapped("Optimisation Style");
			int selectedStyle = static_cast<int>(config.optimisationStyle);
			if (ImGui::Combo("##Optimisation Style", &selectedStyle, optimisationStyles, IM_ARRAYSIZE(optimisationStyles)))
				config.optimisationStyle = static_cast<OptimisationStyle>(selectedStyle);

			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild("FormatSection", ImVec2(width / 3, 0));
			ImGui::SeparatorText("Format Settings");

			ImGui::TextWrapped("Indent Style");

			int indentStyle = static_cast<int>(config.formatOptions.indentStyle);
			if (ImGui::Combo("##Indent Style", &indentStyle, indentStyles, IM_ARRAYSIZE(indentStyles)))
				config.formatOptions.indentStyle = static_cast<IndentStyle>(indentStyle);

			ImGui::TextWrapped("Indent Width");
			ImGui::SliderScalar("##Indent Width", ImGuiDataType_U32, &config.formatOptions.indentWidth, &minIndent, &maxIndent);

			ImGui::TextWrapped("Column Width");
			ImGui::SliderScalar("##Column Width", ImGuiDataType_U32, &config.formatOptions.columnWidth, &minColumn, &maxColumn);

			ImGui::Checkbox("Remove Types##Format", &config.formatOptions.removeTypes);
			ImGui::EndChild();

			ImGui::SameLine();

			ImGui::BeginChild("MinifySection", ImVec2(0, 0));
			ImGui::SeparatorText("Minify Settings");

			ImGui::Checkbox("Remove Types##Minify", &config.minifyOptions.removeTypes);
			ImGui::TextWrapped("Rename Locals");

			int renameMode = static_cast<int>(config.minifyOptions.renameLocals);
			if (ImGui::Combo("##Rename Locals", &renameMode, renameModes, IM_ARRAYSIZE(renameModes)))
				config.minifyOptions.renameLocals = static_cast<RenameMode>(renameMode);

			ImGui::EndChild();
			break;
		}
		}

		ImGui::EndChild();

		ImGui::End();

		ImGui::Render();

		const float clearColor[4] = {
			0.10f, 0.10f, 0.10f, 1.00f
		};

		deviceContext->OMSetRenderTargets(1, &renderTargetView, nullptr);

		deviceContext->ClearRenderTargetView(
			renderTargetView,
			clearColor
		);

		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();

		swapChain->Present(1, 0);
	}


	if (buildThread.joinable())
		buildThread.join();

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	renderTargetView->Release();
	swapChain->Release();
	deviceContext->Release();
	device->Release();

	DestroyWindow(hwnd);
	UnregisterClassW(wc.lpszClassName, wc.hInstance);

	CoUninitialize();
}