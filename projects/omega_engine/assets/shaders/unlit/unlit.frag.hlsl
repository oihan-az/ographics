#include "unlit_material.hlsli"

float4 PSMain() : SV_Target0
{
    return unlit_color(constants.base_color);
}
