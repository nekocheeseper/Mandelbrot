#include "render.hpp"
#include <comdef.h>
#include <fstream>
#include <stdexcept>
#include <utility>
#include <windows.h>

#ifdef _DEBUG
#include <dxgidebug.h>
#pragma comment(lib, "dxguid.lib")
#endif // _DEBUG

// --- Structs ------------------------------------------------
// ############################################################

Render::Rect::Rect(D2D1_RECT_F rect) {
	this->rect = rect;
}

Render::Color::Color(Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> color) {
	this->color = std::move(color);
}

Render::Font::Font(Microsoft::WRL::ComPtr<IDWriteTextFormat> font) {
	this->font = std::move(font);
}

Render::Shader::Shader(Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader, Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader) {
	this->vertexShader = std::move(vertexShader);
	this->pixelShader = std::move(pixelShader);
}

// --- Structs Factory -----------------------------------------
// #############################################################

Render::Rect Render::rect(const float top, const float left, const float width, const float height) {
	return Render::Rect(D2D1_RECT_F{ left, top, left + width, top + height });
}

Render::Color Render::color(const float R, const float G, const float B, const float A) {
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush;
	if (!Render::bug_checker(L"Failed to create Brush.", this->d2d1_context->CreateSolidColorBrush(D2D1_COLOR_F{ R, G, B, A }, &brush))) {
		throw std::runtime_error("Failed to create Brush.");
	}
	return Render::Color(brush);
}

Render::Font Render::font(
	float fontSize,
	const wchar_t* fontFamilyName,
	DWRITE_FONT_WEIGHT fontWeight,
	DWRITE_FONT_STYLE fontStyle,
	DWRITE_FONT_STRETCH fontStretch,
	const wchar_t* localeName,
	IDWriteFontCollection* fontCollection
) {
	Microsoft::WRL::ComPtr<IDWriteTextFormat> text_format;
	if (!Render::bug_checker(L"Failed to create Text Format.", this->write_factory->CreateTextFormat(fontFamilyName, fontCollection, fontWeight, fontStyle, fontStretch, fontSize, localeName, &text_format))) {
		throw std::runtime_error("Failed to create Text Format.");
	}
	return Render::Font(text_format);
}

Render::Shader Render::compile_shader_from_file(const wchar_t* vs_path, const wchar_t* ps_path, const unsigned int compile_flag) {
	Microsoft::WRL::ComPtr<ID3DBlob> vs_blob;
	Microsoft::WRL::ComPtr<ID3DBlob> ps_blob;
	Microsoft::WRL::ComPtr<ID3DBlob> error_blob;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> vertex_shader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> pixel_shader;
	if (!Render::bug_checker(L"Failed to compile Vertex Shader.", D3DCompileFromFile(vs_path, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "VS_Main", "vs_5_0", compile_flag, 0, &vs_blob, &error_blob))) {
		std::ofstream file("error.log", std::ios::app);
		if (error_blob) {
			file << "Failed to compile Vertex Shader.\n";
			file.write(static_cast<const char*>(error_blob->GetBufferPointer()), error_blob->GetBufferSize());
			file << '\n';
		}
		throw std::runtime_error("Failed to compile Vertex Shader.");
	}
	if (!Render::bug_checker(L"Failed to compile Pixel Shader.", D3DCompileFromFile(ps_path, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE, "PS_Main", "ps_5_0", compile_flag, 0, &ps_blob, &error_blob))) {
		std::ofstream file("error.log", std::ios::app);
		if (error_blob) {
			file << "Failed to compile Pixel Shader.\n";
			file.write(static_cast<const char*>(error_blob->GetBufferPointer()), error_blob->GetBufferSize());
			file << '\n';
		}
		throw std::runtime_error("Failed to compile Pixel Shader.");
	}
	if (!Render::bug_checker(L"Failed to create Vertex Shader.", this->d3d11_device->CreateVertexShader(vs_blob->GetBufferPointer(), vs_blob->GetBufferSize(), nullptr, &vertex_shader))) {
		throw std::runtime_error("Failed to create Vertex Shader.");
	}
	if (!Render::bug_checker(L"Failed to create Pixel Shader.", this->d3d11_device->CreatePixelShader(ps_blob->GetBufferPointer(), ps_blob->GetBufferSize(), nullptr, &pixel_shader))) {
		throw std::runtime_error("Failed to create Pixel Shader.");
	}
	return Render::Shader(vertex_shader, pixel_shader);
}

// --- Constructor ---------------------------------------------
// #############################################################

Render::Render() {
	if (!Render::bug_checker(L"Failed to initialize COM.", CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED))) {
		throw std::runtime_error("Failed to initialize COM.");
	}
}

Render::~Render() {
	this->wic_image_factory.Reset();
	CoUninitialize();
}

// --- Initialize ----------------------------------------------
// #############################################################

bool Render::init(HWND hwnd) {
	if (!Render::initialize_factory(hwnd)) return false;
	if (!Render::initialize_render_target()) return false;
	return true;
}

bool Render::initialize_factory(HWND hwnd) {
	Microsoft::WRL::ComPtr<IDXGIFactory6> dxgi_factory;
	Microsoft::WRL::ComPtr<ID3D11Device> d3d11_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3d11_context;
	Microsoft::WRL::ComPtr<IDXGISwapChain1> dxgi_swap_chain;
	Microsoft::WRL::ComPtr<ID2D1Factory3> d2d1_factory;
	Microsoft::WRL::ComPtr<IDXGIDevice> dxgi_device;
	Microsoft::WRL::ComPtr<ID2D1Device2> d2d1_device;
	Microsoft::WRL::ComPtr<ID2D1DeviceContext2> d2d1_context;
	Microsoft::WRL::ComPtr<IDWriteFactory> write_factory;
	Microsoft::WRL::ComPtr<IWICImagingFactory> wic_image_factory;

#ifdef _DEBUG
	Microsoft::WRL::ComPtr<IDXGIInfoQueue> infoQueue;
	if (Render::bug_checker(L"Failed to get DXGI Info Queue. DXGI Debugging has been disabled.", DXGIGetDebugInterface1(0, IID_PPV_ARGS(&infoQueue)))) infoQueue->SetBreakOnSeverity(DXGI_DEBUG_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, TRUE);
#endif // _DEBUG

	bool success = true;
	if (success) {
		success = Render::bug_checker(L"Failed to create DXGI Factory.", CreateDXGIFactory2(0, IID_PPV_ARGS(&dxgi_factory)));
	}
	if (success) {
		UINT flags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#ifdef _DEBUG
		flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif // _DEBUG
		D3D_FEATURE_LEVEL featurelevels[] = { D3D_FEATURE_LEVEL_11_0 };
		success = Render::bug_checker(L"Failed to create D3D11 Device.", D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, featurelevels, ARRAYSIZE(featurelevels), D3D11_SDK_VERSION, &d3d11_device, nullptr, &d3d11_context));
	}
	if (success) {
		DXGI_SWAP_CHAIN_DESC1 desc{};
		desc.Width = 0;
		desc.Height = 0;
		desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		desc.Stereo = FALSE;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.BufferCount = 2;
		desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		desc.Scaling = DXGI_SCALING_STRETCH;
		desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
		desc.Flags = 0;
		success = Render::bug_checker(L"Failed to create DXGI Swap Chain.", dxgi_factory->CreateSwapChainForHwnd(d3d11_device.Get(), hwnd, &desc, nullptr, nullptr, &dxgi_swap_chain));
	}
	if (success) {
		D2D1_FACTORY_OPTIONS factoryoptions{};
#ifdef _DEBUG
		factoryoptions.debugLevel = D2D1_DEBUG_LEVEL_INFORMATION;
#endif // _DEBUG
		success = Render::bug_checker(L"Failed to create D2D Factory.", D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory3), &factoryoptions, reinterpret_cast<void**>(d2d1_factory.GetAddressOf())));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to get DXGI Device.", d3d11_device.As(&dxgi_device));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to create D2D Device.", d2d1_factory->CreateDevice(dxgi_device.Get(), &d2d1_device));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to create D2D Device Context.", d2d1_device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &d2d1_context));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to create DirectX Write Factory.", DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(write_factory.GetAddressOf())));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to create WIC Image Factory.", CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic_image_factory)));
	}
	if (success) {
		this->dxgi_factory = dxgi_factory;
		this->d3d11_device = d3d11_device;
		this->d3d11_context = d3d11_context;
		this->dxgi_swap_chain = dxgi_swap_chain;
		this->d2d1_factory = d2d1_factory;
		this->d2d1_device = d2d1_device;
		this->d2d1_context = d2d1_context;
		this->write_factory = write_factory;
		this->wic_image_factory = wic_image_factory;
	}
	return success;
}

bool Render::initialize_render_target() {
	Microsoft::WRL::ComPtr<IDXGISurface> dxgi_back_buffer;
	Microsoft::WRL::ComPtr<ID2D1Bitmap1> d2d1_render_target;
	Microsoft::WRL::ComPtr<ID3D11Texture2D> d3d11_back_buffer;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> d3d11_render_target;

	bool success = true;
	if (success) {
		success = Render::bug_checker(L"Failed to get DXGI Back Buffer.", this->dxgi_swap_chain->GetBuffer(0, IID_PPV_ARGS(&dxgi_back_buffer)));
	}
	if (success) {
		D2D1_BITMAP_OPTIONS bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
		D2D1_BITMAP_PROPERTIES1 bitmap_properties = D2D1::BitmapProperties1(bitmapOptions, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_IGNORE));
		success = Render::bug_checker(L"Failed to create D2D Render Target Bitmap.", this->d2d1_context->CreateBitmapFromDxgiSurface(dxgi_back_buffer.Get(), &bitmap_properties, &d2d1_render_target));
		if (success) this->d2d1_context->SetTarget(d2d1_render_target.Get());
	}
	if (success) {
		success = Render::bug_checker(L"Failed to get D3D11 Back Buffer.", dxgi_back_buffer.As(&d3d11_back_buffer));
	}
	if (success) {
		success = Render::bug_checker(L"Failed to create D3D11 Render Target.", this->d3d11_device->CreateRenderTargetView(d3d11_back_buffer.Get(), nullptr, &d3d11_render_target));
		if (success) {
			this->d3d11_context->OMSetRenderTargets(1, d3d11_render_target.GetAddressOf(), nullptr);
			this->d3d11_context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		}
	}
	if (success) {
		D3D11_TEXTURE2D_DESC desc{};
		d3d11_back_buffer->GetDesc(&desc);
		D3D11_VIEWPORT viewport = {};
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		viewport.Width = static_cast<float>(desc.Width);
		viewport.Height = static_cast<float>(desc.Height);
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;
		d3d11_context->RSSetViewports(1, &viewport);
		D3D11_RASTERIZER_DESC rasterizer_desc = {};
		rasterizer_desc.FillMode = D3D11_FILL_SOLID;
		rasterizer_desc.CullMode = D3D11_CULL_NONE;
		rasterizer_desc.DepthClipEnable = TRUE;
		Microsoft::WRL::ComPtr<ID3D11RasterizerState> rasterizer_state;
		d3d11_device->CreateRasterizerState(&rasterizer_desc, &rasterizer_state);
		d3d11_context->RSSetState(rasterizer_state.Get());
	}
	if (success) {
		this->dxgi_back_buffer = dxgi_back_buffer;
		this->d2d1_render_target = d2d1_render_target;
		this->d3d11_render_target = d3d11_render_target;
	}
	return success;
}

// --- Drawing -------------------------------------------------
// #############################################################

void Render::fill(Render::Color color) {
	begin_draw();
	this->d2d1_context->Clear(color.color->GetColor());
}

void Render::fill() {
	begin_draw();
	this->d2d1_context->Clear(D2D1::ColorF(D2D1::ColorF::Black));
}

void Render::draw_line(D2D1_POINT_2F start, D2D1_POINT_2F end, Render::Color color, float width) {
	begin_draw();
	this->d2d1_context->DrawLine(start, end, color.color.Get(), width);
}

void Render::draw_line(D2D1_POINT_2F start, D2D1_POINT_2F end, float width) {
	Render::draw_line(start, end, Render::color(0.0f, 0.0f, 0.0f, 1.0f), width);
}

void Render::draw_rect(Render::Rect rect, Render::Color color, float width, bool fill) {
	begin_draw();
	if (fill) this->d2d1_context->FillRectangle(rect.rect, color.color.Get());
	this->d2d1_context->DrawRectangle(rect.rect, color.color.Get(), width);
}

void Render::draw_rect(Render::Rect rect, float width, bool fill) {
	Render::draw_rect(rect, Render::color(0.0f, 0.0f, 0.0f, 1.0f), width, fill);
}

void Render::draw_circle(D2D1_POINT_2F center, float radiusx, float radiusy, Render::Color color, float width, bool fill) {
	begin_draw();
	D2D1_ELLIPSE ellipse = { center, radiusx, radiusy };
	if (fill) this->d2d1_context->FillEllipse(ellipse, color.color.Get());
	this->d2d1_context->DrawEllipse(ellipse, color.color.Get(), width);
}

void Render::draw_circle(D2D1_POINT_2F center, float radiusx, float radiusy, float width, bool fill) {
	Render::draw_circle(center, radiusx, radiusy, Render::color(0.0f, 0.0f, 0.0f, 1.0f), width, fill);
}

void Render::draw_text(const wchar_t* context, const Font& font, Render::Rect rect, Render::Color color) {
	begin_draw();
	d2d1_context->DrawText(context, static_cast<UINT32>(wcslen(context)), font.font.Get(), rect.rect, color.color.Get());
}

void Render::draw_text(const wchar_t* context, const Font& font, Render::Rect rect) {
	Render::draw_text(context, font, rect, Render::color(0.0f, 0.0f, 0.0f, 1.0f));
}

void Render::set_shader(Render::Shader* shader) {
	d3d11_context->VSSetShader(shader->vertexShader.Get(), nullptr, 0);
	d3d11_context->PSSetShader(shader->pixelShader.Get(), nullptr, 0);
	if (shader->d3d11_buffer) {
		d3d11_context->VSSetConstantBuffers(0, 1, shader->d3d11_buffer.GetAddressOf());
		d3d11_context->PSSetConstantBuffers(0, 1, shader->d3d11_buffer.GetAddressOf());
	}
}

void Render::update_shader_params(Render::Shader* shader, const void* params) {
	if (!Render::bug_checker(L"Failed to map Constant Buffer.", d3d11_context->Map(shader->d3d11_buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &shader->mapped))) {
		throw std::runtime_error("Failed to map Constant Buffer.");
	}
	std::memcpy(shader->mapped.pData, params, shader->params_size);
	d3d11_context->Unmap(shader->d3d11_buffer.Get(), 0);
}

bool Render::flip() {
	if (this->d2d_begin_draw) {
		this->d2d_begin_draw = false;
		if (!bug_checker(L"Failed to D2D Drawing.", this->d2d1_context->EndDraw())) return false;
	}
	this->d3d11_context->OMSetRenderTargets(1, d3d11_render_target.GetAddressOf(), nullptr);
	this->d3d11_context->Draw(3, 0);
	if (!bug_checker(L"Failed to D2D Drawing.", this->dxgi_swap_chain->Present(1, 0))) return false;
	return true;
}

// --- Helper --------------------------------------------------
// #############################################################

void Render::transform(float angle, D2D1_POINT_2F center) {
	this->d2d1_context->SetTransform(D2D1::Matrix3x2F::Rotation(angle, center));
}

void Render::set_shader_buffer(Render::Shader* shader, const size_t params_size) {
	if (params_size == 0 || params_size % 16 != 0 || params_size > 65536) {
		throw std::invalid_argument("Invalid Constant Buffer size.");
	}
	shader->params_size = params_size;
	D3D11_BUFFER_DESC p_desc = {};
	p_desc.ByteWidth = params_size;
	p_desc.Usage = D3D11_USAGE_DYNAMIC;
	p_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	p_desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	shader->d3d11_buffer.Reset();
	if (!Render::bug_checker(L"Failed to creat ConstantBuffer.", this->d3d11_device->CreateBuffer(&p_desc, nullptr, &shader->d3d11_buffer))) {
		throw std::runtime_error("Failed to creat ConstantBuffer.");
	}
}

// --- Utils ---------------------------------------------------
// #############################################################

bool Render::bug_checker(const wchar_t* msg, HRESULT hr) {
	if (SUCCEEDED(hr)) return true;
	_com_error err(hr);
	const wchar_t* errmsg = err.ErrorMessage();
	if (!errmsg || !*errmsg) errmsg = L"Unknown error.";
	wchar_t output[512]{};
	swprintf_s(output, 512, L"%s\n\nError Code: 0x%08X\nReason: %s", msg, hr, errmsg);
	MessageBoxW(nullptr, output, L"Error", MB_OK | MB_ICONERROR);
	return false;
}

void Render::begin_draw() {
	if (!this->d2d_begin_draw) {
		this->d2d1_context->BeginDraw();
		this->d2d_begin_draw = true;
	}
}

// --- Resources -----------------------------------------------
// #############################################################
