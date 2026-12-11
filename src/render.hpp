#include <d2d1_3.h>
#include <d2d1_3helper.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <dwrite_3.h>
#include <dxgi1_6.h>
#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "d3dcompiler.lib")

class Render {
public:

	// --- Structs ------------------------------------------------
	// ############################################################

	struct Rect {
		Rect(D2D1_RECT_F rect);
		D2D1_RECT_F rect;
	};

	struct Color {
		Color(Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> color);
		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> color;
	};

	struct Font {
		Font(Microsoft::WRL::ComPtr<IDWriteTextFormat> font);
		Microsoft::WRL::ComPtr<IDWriteTextFormat> font;
	};

	struct Shader {
		Shader(Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader, Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader);
		Microsoft::WRL::ComPtr<ID3D11VertexShader> vertexShader;
		Microsoft::WRL::ComPtr<ID3D11PixelShader> pixelShader;
		Microsoft::WRL::ComPtr<ID3D11Buffer> d3d11_buffer = nullptr;
		size_t params_size = 0;
		D3D11_MAPPED_SUBRESOURCE mapped = {};
	};

	// --- Structs Factory -----------------------------------------
	// #############################################################

	Render::Rect rect(const float top, const float left, const float width, const float height);

	Render::Color color(const float R, const float G, const float B, const float A = 1.0);

	Render::Font font(
		float fontSize = 24.0f,
		const wchar_t* fontFamilyName = L"Arial",
		DWRITE_FONT_WEIGHT fontWeight = DWRITE_FONT_WEIGHT_NORMAL,
		DWRITE_FONT_STYLE fontStyle = DWRITE_FONT_STYLE_NORMAL,
		DWRITE_FONT_STRETCH fontStretch = DWRITE_FONT_STRETCH_NORMAL,
		const wchar_t* localeName = L"en-us",
		IDWriteFontCollection* fontCollection = nullptr
	);

	Render::Shader compile_shader_from_file(const wchar_t* vs_path, const wchar_t* ps_path, const unsigned int compile_flag = D3DCOMPILE_OPTIMIZATION_LEVEL3);

	// --- Constructor ---------------------------------------------
	// #############################################################

	Render();
	~Render();

	Render(const Render& other) = delete;
	Render(Render&& other) noexcept = delete;

	Render& operator=(const Render& other) = delete;
	Render& operator=(Render&& other) noexcept = delete;

	// --- Initialize ----------------------------------------------
	// #############################################################

	bool init(HWND hwnd);

	bool initialize_factory(HWND hwnd);
	bool initialize_render_target();

	// --- Drawing -------------------------------------------------
	// #############################################################

	void fill(Render::Color color);
	void fill();

	void draw_line(D2D1_POINT_2F start, D2D1_POINT_2F end, Render::Color color, float width = 1.0);
	void draw_line(D2D1_POINT_2F start, D2D1_POINT_2F end, float width = 1.0);

	void draw_rect(Render::Rect rect, Render::Color color, float width = 1.0f, bool fill = false);
	void draw_rect(Render::Rect rect, float width = 1.0f, bool fill = false);

	void draw_circle(D2D1_POINT_2F center, float radiusx, float radiusy, Render::Color color, float width = 1.0f, bool fill = false);
	void draw_circle(D2D1_POINT_2F center, float radiusx, float radiusy, float width = 1.0f, bool fill = false);

	void draw_text(const wchar_t* context, const Render::Font& font, Render::Rect rect, Render::Color color);
	void draw_text(const wchar_t* context, const Render::Font& font, Render::Rect rect);

	void set_shader(Render::Shader* shader);
	void update_shader_params(Render::Shader* shader, const void* params);

	bool flip();

	// --- Helper --------------------------------------------------
	// #############################################################

	void transform(float angle, D2D1_POINT_2F center);
	// d2d reload

	void set_shader_buffer(Render::Shader* shader, const size_t params_size);

	//private:

		// --- Utils ---------------------------------------------------
		// #############################################################

	bool bug_checker(const wchar_t* msg, HRESULT hr);
	void begin_draw();

	// --- Resources -----------------------------------------------
	// #############################################################

	bool d2d_begin_draw = false;

	Microsoft::WRL::ComPtr<IDXGIFactory6> dxgi_factory;
	Microsoft::WRL::ComPtr<ID3D11Device> d3d11_device;
	Microsoft::WRL::ComPtr<ID3D11DeviceContext> d3d11_context;
	Microsoft::WRL::ComPtr<IDXGISwapChain1> dxgi_swap_chain;
	Microsoft::WRL::ComPtr<ID2D1Factory3> d2d1_factory;
	Microsoft::WRL::ComPtr<ID2D1Device2> d2d1_device;
	Microsoft::WRL::ComPtr<ID2D1DeviceContext2> d2d1_context;
	Microsoft::WRL::ComPtr<IDWriteFactory> write_factory;
	Microsoft::WRL::ComPtr<IWICImagingFactory> wic_image_factory;

	Microsoft::WRL::ComPtr<IDXGISurface> dxgi_back_buffer;
	Microsoft::WRL::ComPtr<ID2D1Bitmap1> d2d1_render_target;
	Microsoft::WRL::ComPtr<ID3D11RenderTargetView> d3d11_render_target;

};
