#include <windows.h>
#include "./ui/ui.hpp"

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow) {
	UI ui;
	ui.Run();
}