Texture2D colourTex : register(t0);
SamplerState colourSampler : register(s0);

float4 main(float2 texCoord : TEXCOORD) : SV_TARGET
{
    return colourTex.Sample(colourSampler, texCoord);
}