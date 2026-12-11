#include <SDL3/SDL.h>
#include <windows.h>
#include <thread>
#include <chrono>

class Desktop {
public:
	Desktop();
	~Desktop();

	bool init();
	void tick();

	std::chrono::steady_clock::time_point next;
	SDL_Window* window = nullptr;
	HWND hwnd = nullptr;
};
