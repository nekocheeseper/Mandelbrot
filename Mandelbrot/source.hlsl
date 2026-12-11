cbuffer Mandelbrot_Params : register(b0) {
    float2 center;
    float zoom;
    int max_iteration;
};

struct VS_Output {
    float4 position : SV_POSITION;
};

VS_Output VS_Main(uint id : SV_VertexID) {
    VS_Output output;

    float2 position = float2(
        (id << 1) & 2,
        id & 2
    );

    output.position = float4(
        position * 2.0 - 1.0,
        0.0,
        1.0
    );

    return output;
}

float4 PS_Main(VS_Output input) : SV_TARGET {

    float2 uv = (input.position.xy - float2(1920, 1080) * 0.5) / 1080;

    float2 c = center + float2(uv.x, -uv.y) / zoom;
    
    float2 z = float2(0.0, 0.0);

    int iteration = 0;
    float y2 = c.y * c.y;

    float x = c.x - 0.25;
    float q = x * x + y2;

    if (q * (q + x) <= 0.25 * y2) {
        return float4(0, 0, 0, 1);
    }

    float bx = c.x + 1.0;

    if (bx * bx + y2 <= 0.0625) {
        return float4(0, 0, 0, 1);
    }
    for (int i = 0; i < max_iteration; i++) {
        float x = z.x * z.x - z.y * z.y + c.x;
        float y = 2.0 * z.x * z.y + c.y;

        z = float2(x, y);

        if (dot(z, z) > 4.0) {
            break;
        }

        iteration++;
    }

    if (iteration == max_iteration) {
        return float4(0.0, 0.0, 0.0, 1.0);
    }

    float color = (float) iteration / max_iteration;

    return float4(
        color,
        color * 0.5,
        1.0 - color,
        1.0
    );
}
