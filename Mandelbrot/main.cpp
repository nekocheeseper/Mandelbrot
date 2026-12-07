#include <comdef.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <dxgidebug.h>
#include <fstream>
#include <SDL3/SDL.h>
#include <sstream>
#include <string>
#include <cstring>
#include <windows.h>
#include <wrl/client.h>
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")

SDL_Window* window;

Microsoft::WRL::ComPtr<IDXGIFactory2> dxgiFactory;
Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice;
Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3dContext;
Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain;
Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget;
Microsoft::WRL::ComPtr<ID3D11Buffer> constantBuffer;
Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;
Microsoft::WRL::ComPtr<ID3DBlob> vsBlob;
Microsoft::WRL::ComPtr<ID3DBlob> psBlob;
Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizerState;

struct alignas(16) Mandelbrot_Params {
	DirectX::XMFLOAT2 center = { 0.0f, 0.0f };
	float zoom = 1.0f;
	int max_iteration = 16;
}params;

static void bug_chacker(const wchar_t* msg, HRESULT hr) {
	if (FAILED(hr)) {
		_com_error err(hr);
		const wchar_t* errMsg = err.ErrorMessage();
		wchar_t outerr[512];
		swprintf(outerr, 512, L"%s\n錯誤碼：0x%08X\n原因：%s", msg, hr, errMsg);
		MessageBoxW(nullptr, outerr, L"錯誤", MB_OK);
		SDL_DestroyWindow(window);
		SDL_Quit();
		exit(EXIT_FAILURE);
	}
	return;
}

int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nShowCmd
) {
	bool init = SDL_Init(SDL_INIT_VIDEO);
	if (!init) {
		MessageBoxW(nullptr, L"SDL初始化失敗。", L"錯誤", MB_OK);
		return -1;
	}
	window = SDL_CreateWindow("Mandelbrot", 1920, 1080, SDL_WINDOW_BORDERLESS);
	if (window == nullptr) {
		MessageBoxW(nullptr, L"視窗建立失敗。", L"錯誤", MB_OK);
		SDL_Quit();
		return -1;
	}
	HWND hwnd = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr));
	if (hwnd == nullptr) {
		MessageBoxW(nullptr, L"視窗取得失敗。", L"錯誤", MB_OK);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return -1;
	}

	UINT creationFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#ifdef _DEBUG//除錯用
#pragma comment(lib, "dxguid.lib")
	Microsoft::WRL::ComPtr<IDXGIInfoQueue> infoQueue;
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&infoQueue)))) {
		infoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, TRUE);
	}
	creationFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif
	D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0 };
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = 1920;
	swapChainDesc.Height = 1080;
	swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = 2;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	bug_chacker(L"dxgiFactory 建立失敗", CreateDXGIFactory1(IID_PPV_ARGS(&dxgiFactory)));
	bug_chacker(L"d3dDevice 建立失敗", D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, creationFlags, featureLevels, ARRAYSIZE(featureLevels), D3D11_SDK_VERSION, &d3dDevice, nullptr, &d3dContext));
	bug_chacker(L"SwapChain 建立失敗", dxgiFactory->CreateSwapChainForHwnd(d3dDevice.Get(), hwnd, &swapChainDesc, nullptr, nullptr, &swapChain));
	bug_chacker(L"BackBuffer 取得失敗", swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)));
	bug_chacker(L"RenderTarget 建立失敗", d3dDevice->CreateRenderTargetView(backBuffer.Get(), nullptr, &renderTarget));

	D3D11_VIEWPORT viewport = {};
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;
	viewport.Width = 1920.0f;
	viewport.Height = 1080.0f;
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;

	d3dContext->RSSetViewports(1, &viewport);


	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(Mandelbrot_Params);
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	bug_chacker(L"ConstantBuffer 建立失敗", d3dDevice->CreateBuffer(&desc, nullptr, &constantBuffer));


	std::ifstream file("source.hlsl");
	if (!file.is_open()) {
		MessageBoxW(nullptr, L"無法開啟文件: \"source.hlsl\"", L"錯誤", MB_OK);
		return 1;
	}
	std::stringstream buffer;
	buffer << file.rdbuf();
	std::string shaderSourceindex = buffer.str();
	const char* shaderSource = shaderSourceindex.c_str();
	file.close();

	D3D11_RASTERIZER_DESC rasterizerDesc = {};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID;
	rasterizerDesc.CullMode = D3D11_CULL_NONE;
	rasterizerDesc.DepthClipEnable = TRUE;

	(bug_chacker(L"Vertex Shader 編譯失敗", D3DCompile(shaderSource, strlen(shaderSource), nullptr, nullptr, nullptr, "VS_Main", "vs_5_0", 0, 0, &vsBlob, &errorBlob)));
	(bug_chacker(L"Pixel Shader 編譯失敗", D3DCompile(shaderSource, strlen(shaderSource), nullptr, nullptr, nullptr, "PS_Main", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &psBlob, &errorBlob)));
	(bug_chacker(L"Vertex Shader 建立失敗", d3dDevice->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &vertexShader)));
	(bug_chacker(L"Pixel Shader 建立失敗", d3dDevice->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &pixelShader)));
	(bug_chacker(L"Rasterizer 建立失敗", d3dDevice->CreateRasterizerState(&rasterizerDesc, &rasterizerState)));

	bool running = true;
	SDL_Event event;
	const float clearColor[] = { 0.05f, 1.0f, 0.1f, 1.0f };
	D3D11_MAPPED_SUBRESOURCE mapped = {};
	bool dragging = false;
	float last_mouse_x = 0.0f;
	float last_mouse_y = 0.0f;

	while (running) {
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
			case SDL_EVENT_QUIT:
				running = false;
				break;
			case SDL_EVENT_KEY_DOWN:{
				SDL_Keycode key = event.key.key;
				if (key == SDLK_ESCAPE) {
					running = false;
				}
				if (key == SDLK_KP_PLUS) {
					params.max_iteration *= 2;
					if (params.max_iteration > 131072)
						params.max_iteration = 131072;
				}
				if (key == SDLK_KP_MINUS) {
					params.max_iteration /= 2;
					if (params.max_iteration < 16)
						params.max_iteration = 16;
				}
				break;
				}
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
				if (event.button.button == SDL_BUTTON_LEFT) {
					dragging = true;
					last_mouse_x = event.button.x;
					last_mouse_y = event.button.y;
				}
				break;
			case SDL_EVENT_MOUSE_BUTTON_UP:
				if (event.button.button == SDL_BUTTON_LEFT) {
					dragging = false;
				}
				break;
			case SDL_EVENT_MOUSE_MOTION:
				if (dragging) {
					int width, height;
					SDL_GetWindowSize(window, &width, &height);
					float dx = event.motion.x - last_mouse_x;
					float dy = event.motion.y - last_mouse_y;
					params.center.x -= dx / (height * params.zoom);
					params.center.y += dy / (height * params.zoom);
				}
				last_mouse_x = event.motion.x;
				last_mouse_y = event.motion.y;
				break;
			case SDL_EVENT_MOUSE_WHEEL:
				float wheel = event.wheel.y;
				if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) wheel = -wheel;
				float mouse_x;
				float mouse_y;
				SDL_GetMouseState(&mouse_x, &mouse_y);
				int width, height;
				SDL_GetWindowSize(window, &width, &height);
				float px = (mouse_x - width * 0.5f) / height;
				float py = -(mouse_y - height * 0.5f) / height;
				float world_x = params.center.x + px / params.zoom;
				float world_y = params.center.y + py / params.zoom;
				params.zoom *= std::pow(1.1f, wheel);
				params.center.x = world_x - px / params.zoom;
				params.center.y = world_y - py / params.zoom;
				break;
			}
		}
		if (SUCCEEDED(d3dContext->Map(constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
			std::memcpy(mapped.pData, &params, sizeof(params));
			d3dContext->Unmap(constantBuffer.Get(), 0);
		}

		d3dContext->PSSetConstantBuffers(0, 1, constantBuffer.GetAddressOf());
		d3dContext->OMSetRenderTargets(1, renderTarget.GetAddressOf(), nullptr);
		d3dContext->ClearRenderTargetView(renderTarget.Get(), clearColor);
		d3dContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		d3dContext->VSSetShader(vertexShader.Get(), nullptr, 0);
		d3dContext->PSSetShader(pixelShader.Get(), nullptr, 0);
		d3dContext->RSSetState(rasterizerState.Get());
		d3dContext->Draw(3, 0);
		swapChain->Present(1, 0);
	}

	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}