struct VS_Output
{
    float4 position : SV_POSITION;
};

VS_Output VS_Main(uint id : SV_VertexID)
{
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

// Mandelbrot 計算
float4 PS_Main(VS_Output input) : SV_TARGET
{

    // 將螢幕座標轉換成複數座標
    float2 uv = (input.position.xy - float2(1920, 1080) * 0.5) / 1080;

    float2 c = float2(0.0, 0.0) + float2(uv.x, -uv.y) / 1;
    
    // z = 0
    float2 z = float2(0.0, 0.0);

    int iteration = 0;
    float y2 = c.y * c.y;

    float x = c.x - 0.25;
    float q = x * x + y2;

    // Main Cardioid
    if (q * (q + x) <= 0.25 * y2)
    {
        return float4(0, 0, 0, 1);
    }

    // Period-2 Bulb
    float bx = c.x + 1.0;

    if (bx * bx + y2 <= 0.0625)
    {
        return float4(0, 0, 0, 1);
    }
    // Mandelbrot 迭代
    for (int i = 0; i < 1024; i++)
    {
        float x = z.x * z.x - z.y * z.y + c.x;
        float y = 2.0 * z.x * z.y + c.y;

        z = float2(x, y);

        if (dot(z, z) > 4.0)
        {
            break;
        }

        iteration++;
    }

    // 根據迭代次數決定顏色
    if (iteration == 1024)
    {
        return float4(0.0, 0.0, 0.0, 1.0);
    }

    float color = (float) iteration / 1024;

    return float4(
        color,
        color * 0.5,
        1.0 - color,
        1.0
    );
}
