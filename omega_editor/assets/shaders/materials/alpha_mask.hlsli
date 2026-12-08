#ifndef OMEGA_ALPHA_MASK_HLSLI
#define OMEGA_ALPHA_MASK_HLSLI

void apply_alpha_mask(float alpha, float cutoff)
{
    clip(alpha - cutoff);
}

#endif // OMEGA_ALPHA_MASK_HLSLI