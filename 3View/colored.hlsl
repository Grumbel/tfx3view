row_major float4x4	worldViewProjection	: register(c0);
float4				logExtinction_distanceScale	: register(c4);
float3				horizonColor		: register(c5);
float4				UVScaleAndOffset	: register(c6);

SamplerState texSampler : register(s0);


struct Vertex {
	float4 XYZ							: POSITION;
	float4 UV_extinctionRG				: TEXCOORD0_centroid;
	float4 extinctionB_inscatteringRGB	: TEXCOORD1;
	float  coverageFactor				: TEXCOORD2;
};

float3 toLinear(
	const float3 sRGBValue
) {
	const float3 lower = sRGBValue / 12.92f;
	// (sRGBValue + 0.055f) / 1.055f
	// == sRGBValue / 1.055f + 0.055f / 1.055f
	// == sRGBValue * 0.94786729858 + 0.0521327014218
	const float3 upper = pow(saturate(mad(sRGBValue, 0.94786729858f, 0.0521327)), 2.4f);

	return (0.04045f >= sRGBValue) ? lower : upper;
}

Vertex vs(
	in float3 xyz	: POSITION,
	in float4 color : COLOR0,
	in float2 uv	: TEXCOORD0
) {
	Vertex result;

	// Linear fog is highly realistic, but it is also annoying here because the visual depth of the atmosphere depends on
	//	height. We cannot model this, so we will just let optical depth increase with the 3rd power of distance.
	float viewerDistance = length(xyz) * logExtinction_distanceScale.w;
	viewerDistance = viewerDistance * viewerDistance * viewerDistance;

	// This saves one instruction over conventional "mul()" since we know W is always 1.
	result.XYZ = mad(worldViewProjection[2], xyz.z, worldViewProjection[3]);
	result.XYZ = mad(worldViewProjection[0], xyz.x, result.XYZ);
	result.XYZ = mad(worldViewProjection[1], xyz.y, result.XYZ);

	// UV coordinate transformation to correct texture portion coordinates.
	result.UV_extinctionRG.xy = mad(UVScaleAndOffset.xy, uv, UVScaleAndOffset.zw);

	// Compute the atmospheric extinction (the multiplicative part of the atmosphere).
	// For space considerations, the color was given in 8 bpc sRGB color space. Convert it to linear space.
	const float3 extinction = exp(viewerDistance * logExtinction_distanceScale.rgb) * toLinear(color.rgb);
	result.UV_extinctionRG.zw = extinction.rg;
	result.extinctionB_inscatteringRGB.x = extinction.b;

	// Compute the atmospheric inscattering (the additive part of the atmosphere).
	const float3 inscattering = horizonColor * (1.0f - exp(viewerDistance * logExtinction_distanceScale.rgb));
	result.extinctionB_inscatteringRGB.yzw = inscattering * color.a;

	result.coverageFactor = color.a; // alpha is always linear
	return result;
}

float4 drawGouraudShaded(
	in const Vertex interpolatedVertex
) : COLOR0 {
	// All this could also have been done in the vertex shader, but that wouldn't be compatible to the textured pixel output.
	const float3 extinction = float3(interpolatedVertex.UV_extinctionRG.zw, interpolatedVertex.extinctionB_inscatteringRGB.x);
	const float3 inscattering = interpolatedVertex.extinctionB_inscatteringRGB.yzw;
	return float4(extinction.rgb + inscattering.rgb, interpolatedVertex.coverageFactor);
}

float4 drawTextured(
	in const Vertex interpolatedVertex
) : COLOR0 {
	const float2 uv = interpolatedVertex.UV_extinctionRG.xy;
	const float4 color = tex2D(texSampler, uv);
	const float3 extinction = float3(interpolatedVertex.UV_extinctionRG.zw, interpolatedVertex.extinctionB_inscatteringRGB.x);
	const float3 inscattering = interpolatedVertex.extinctionB_inscatteringRGB.yzw;

	return float4(mad(color.rgb, extinction.rgb, inscattering.rgb * color.a), interpolatedVertex.coverageFactor * color.a);
}
