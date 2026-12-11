#include "desktop.hpp"

Desktop::Desktop() {
	bool init = SDL_Init(SDL_INIT_VIDEO);
	if (!init) {
		MessageBoxW(nullptr, L"Failed to initialize SDL.", L"error", MB_OK);
		exit(EXIT_FAILURE);
	}
	this->next = std::chrono::steady_clock::now() + std::chrono::microseconds(16667);
}

Desktop::~Desktop() {
	if (this->window != nullptr) SDL_DestroyWindow(this->window);
	SDL_Quit();
}

bool Desktop::init() {
	const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
	this->window = SDL_CreateWindow("Mandelbrot", mode->w, mode->h, SDL_WINDOW_BORDERLESS | SDL_WINDOW_MAXIMIZED);
	if (this->window == nullptr) {
		MessageBoxW(nullptr, L"Failed to create SDL Window.", L"error", MB_OK);
		return false;
	}
	this->hwnd = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(this->window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
	if (this->hwnd == nullptr) {
		MessageBoxW(nullptr, L"Failed to get SDL Window.", L"error", MB_OK);
		return false;
	}
	return true;
}

void Desktop::tick() {
	if (this->next > std::chrono::steady_clock::now())std::this_thread::sleep_until(this->next);
	this->next = std::chrono::steady_clock::now() + std::chrono::microseconds(16667);
}
