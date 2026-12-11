#include "render.hpp" 
#include "desktop.hpp"
#include <windows.h>

int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nShowCmd
) {
	Desktop desktop;
	desktop.init();
	Render render;
	render.init(desktop.hwnd);
	Render::Shader shader = render.compile_shader_from_file(L"source.hlsl", L"source.hlsl");
	render.set_shader(&shader);
	bool running = true;
	SDL_Event event;

	while (running) {
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
				break;
			}
		}
		render.fill();
		render.flip();
		desktop.tick();
	}
	return 0;
}
