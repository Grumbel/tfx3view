SamplerState fontTextureSampler : register(s0);

const float4 color : register(c0);

float4 drawFontPixel(
	in const float4 xyz	: POSITION,
	in const float2 uv	: TEXCOORD0
) : COLOR0 {
	const float coverage = tex2D(fontTextureSampler, uv).r;
	return coverage * color;
}
