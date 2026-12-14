struct VertexInput
{
    float2 position : POSITION;
    float2 local : TEXCOORD0;
    float2 halfSize : TEXCOORD1;
    float radius : TEXCOORD2;
    float2 uv : TEXCOORD3;
    float mode : TEXCOORD4;
    float4 color : COLOR;
};

struct VertexOutput
{
    float4 position : SV_Position;
    float2 local : TEXCOORD0;
    float2 halfSize : TEXCOORD1;
    float radius : TEXCOORD2;
    float2 uv : TEXCOORD3;
    float mode : TEXCOORD4;
    float4 color : COLOR;
};

[shader("vertex")]
VertexOutput vertexMain(VertexInput input)
{
    VertexOutput output;
    output.position = float4(input.position, 0.0, 1.0);
    output.local = input.local;
    output.halfSize = input.halfSize;
    output.radius = input.radius;
    output.uv = input.uv;
    output.mode = input.mode;
    output.color = input.color;
    return output;
}

float roundedBoxSdf(float2 p, float2 halfSize, float radius)
{
    float2 q = abs(p) - halfSize + radius;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - radius;
}

uniform float4 colorTop;
uniform float4 colorBottom;

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    float d = roundedBoxSdf(input.local, input.halfSize, max(input.radius, 0.0));
    float antiAlias = max(fwidth(d), 0.0001);
    float alpha = 1.0 - smoothstep(-antiAlias, antiAlias, d);
    float t = saturate(input.local.y / max(input.halfSize.y, 0.0001) * 0.5 + 0.5);
    float4 color = lerp(colorBottom, colorTop, t);
    return float4(color.rgb, color.a * alpha);
}
