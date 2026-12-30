# Omega graphics captures

Use **Camera timeline** for final scene motion and **Editor walkthrough** for Inspector controls, highlights and debug views. Keep camera, exposure, crop and history fixed within a comparison. Use lossless captures for pixel-level tests.

Add each file at the listed path. Run `py refresh_docs.py --apply-media` to fill available slots. Review alt text and captions against the actual captures. This checklist is regenerated from the articles.

## graphics/render-features/shadow-map-generation.html

### [Render · Sponza · Shadows from several lights](docs/graphics/render-features/shadow-map-generation.html#pending-2)

`docs/graphics/render-features/shadow-map-generation/captures/overview.webp`

Show sunlight across the arcade, a nearby point-lit brazier and a spot-lit prop in the final scene. Retain the ground contact and the long distant edge. Record the atlas budget and actual view sizes.

### [Render · One receiver under three sources](docs/graphics/render-features/shadow-map-generation.html#pending-3)

`docs/graphics/render-features/shadow-map-generation/captures/light-types.webp`

Arrange a directional light, a spot and a point source around one opaque caster. Capture the three distinct shadow directions in one lit frame and note their allocated tile sizes.

### [Render · No overlap](docs/graphics/render-features/shadow-map-generation.html#pending-4)

`docs/graphics/render-features/shadow-map-generation/captures/cascade-stability.webp`

At a fixed Sponza camera, capture the edge crossing a split with Blend Fraction at 0%. Keep all four split distances, tile sizes and bias constant.

### [Render · 10% overlap](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-cascade-blend)

`docs/graphics/render-features/shadow-map-generation/captures/cascade-blend.webp`

At the same split and camera, set Blend Fraction to 10%. Retain the same crop and lighting to judge the transition.

### [Video · Crossing a split · Lit](docs/graphics/render-features/shadow-map-generation.html#pending-9)

`docs/media/cascades.webm`

Use Camera timeline to move slowly over the paving and turn toward the long shadow. Start and end on opposite sides of the split. Hold lighting fixed. Keep the editor MP4 master and export a WebM copy at the same frame rate for this slot.

### [Video · Crossing a split · Cascade Selection](docs/graphics/render-features/shadow-map-generation.html#shot-shadows-split-view)

`docs/media/shadows/split-view.mp4`

Record the matching movement with Cascade Selection in the viewport. Keep the same directional light and mark the frame where the mixed colors cross the receiver.

### [Editor view · Fixed resolution](docs/graphics/render-features/shadow-map-generation.html#pending-5)

`docs/graphics/render-features/shadow-map-generation/captures/lod-motion.webp`

With adaptive resolution disabled, pause the reference camera track as the point light recedes. Show the Inspector size and the matching receiver.

### [Editor view · Adaptive resolution](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-lod-adaptive)

`docs/graphics/render-features/shadow-map-generation/captures/lod-adaptive.webp`

At the same time and pose, enable adaptive resolution. Include projected extent, desired and allocated size plus the upgrade and downgrade thresholds.

### [Video · Resolution changes during motion](docs/graphics/render-features/shadow-map-generation.html#shot-shadows-lod)

`docs/media/shadows/lod.mp4`

Record the Shadow LOD panel and viewport as a local light recedes and then returns. Include the delay between demand and allocation. Keep the same page budget and record the frame rate.

### [Debug view · Light Atlas Footprint](docs/graphics/render-features/shadow-map-generation.html#pending-6)

`docs/graphics/render-features/shadow-map-generation/captures/atlas-layout.webp`

Enable Whole atlas page. Select a page containing directional, point and spot tiles. Show the page index and live allocation borders. Record page size, budget and tile sizes.

### [Debug view · Shadow Map Depth](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-selected-face)

`docs/graphics/render-features/shadow-map-generation/captures/selected-face.webp`

Capture the +X face of the test light. Include a nearby occluder, the face label and the linear depth setting.

### [Debug view · Shadow UV](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-selected-uv)

`docs/graphics/render-features/shadow-map-generation/captures/selected-uv.webp`

For the same light, frame the receiver looking toward the +X region. Keep the edge where coordinates restart in the crop.

### [Render · Hard · Raised caster](docs/graphics/render-features/shadow-map-generation.html#pending-7)

`docs/graphics/render-features/shadow-map-generation/captures/filter-comparison.webp`

Frame a raised block over a flat receiver with both contact and distant edges. Use one hard comparison. Keep the camera, light, bias and effective resolution fixed.

### [Render · PCF · Raised caster](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-filter-pcf)

`docs/graphics/render-features/shadow-map-generation/captures/filter-pcf.webp`

Frame a raised block over a flat receiver with both contact and distant edges. Use 16 samples in a 1.5 texel radius. Keep the camera, light, bias and effective resolution fixed.

### [Render · PCSS · Raised caster](docs/graphics/render-features/shadow-map-generation.html#shot-graphics-render-features-shadow-map-generation-captures-filter-pcss)

`docs/graphics/render-features/shadow-map-generation/captures/filter-pcss.webp`

Frame a raised block over a flat receiver with both contact and distant edges. Use 16 blocker and 16 filter samples. Record light size and maximum radius. Keep the camera, light, bias and effective resolution fixed.

### [Chart · Shadow generation cost and atlas occupancy](docs/graphics/render-features/shadow-map-generation.html#pending-8)

`docs/graphics/render-features/shadow-map-generation/captures/performance.webp`

Plot measured GPU time against active shadow-casting light count for a fixed path and budget. Include GPU, resolution, page format, filtering and sample window. Measure without recording or debug passes.

## graphics/render-features/volumetric-fog.html

### [Render · Fog between the camera and the surface](docs/graphics/render-features/volumetric-fog.html#pending-1)

`docs/graphics/render-features/volumetric-fog/captures/overview.webp`

In the Intel Sponza courtyard, frame a directional shaft, a narrow spot, a foreground occluder and distant geometry. Use final shading and record the grid, extinction, lighting and exposure.

### [Debug view · Extinction](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-extinction)

`docs/graphics/render-features/volumetric-fog/captures/extinction.webp`

Select a slice crossing the occluder in the reference scene. Record the slice, depth range and base extinction. White marks the configured medium extinction.

### [Debug view · Injected Scattering](docs/graphics/render-features/volumetric-fog.html#pending-7)

`docs/graphics/render-features/volumetric-fog/captures/debug_volumes.webp`

Use that exact slice and mark the shadowed portion of the beam using the caption. Record the preview EV for the subsequent scattering views.

### [Debug view · Temporal Scattering](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-history)

`docs/graphics/render-features/volumetric-fog/captures/history.webp`

Reproduce the injected slice at the same time with temporal accumulation on. Look along the edge where history fills gaps.

### [Debug view · Temporal Difference](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-temporal-difference)

`docs/graphics/render-features/volumetric-fog/captures/temporal-difference.webp`

At the same slice and preview EV capture the absolute difference between the injected and resolved values. Include the moving edge.

### [Debug view · Spatially Filtered Scattering](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-spatial)

`docs/graphics/render-features/volumetric-fog/captures/spatial.webp`

Select the same fixed slice and record the kernel settings. Keep the two sides of the shaft in view.

### [Debug view · Integrated Scattering](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-integrated)

`docs/graphics/render-features/volumetric-fog/captures/integrated.webp`

Select the same slice to show the accumulated radiance from the camera to its far boundary. Keep preview EV fixed.

### [Debug view · Transmittance](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-transmittance)

`docs/graphics/render-features/volumetric-fog/captures/transmittance.webp`

Choose Scene depth. Include the near column and far wall. Use the same camera as the final composite, with clear regions white and opaque regions black.

### [Render · Fogged scene](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-composite)

`docs/graphics/render-features/volumetric-fog/captures/composite.webp`

Return to normal shading. Keep the same depth boundaries and exposure. Show the background contrast behind the shaft.

### [Render · Original R3 · Reference](docs/graphics/render-features/volumetric-fog.html#pending-2)

`docs/graphics/render-features/volumetric-fog/captures/sampling_comparison.webp`

Use a reference build with the original sequence. Frame the shaft edge after the same short warm-up, full jitter, 20% current weight and no spatial filtering. Record the frame index.

### [Render · Stratified R3](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-sampling-stratified)

`docs/graphics/render-features/volumetric-fog/captures/sampling-stratified.webp`

Use the current stratified sequence. Repeat the same crop and frame index with 20% current weight, identical lighting, exposure and history.

### [Render · Variance clipping off](docs/graphics/render-features/volumetric-fog.html#pending-3)

`docs/graphics/render-features/volumetric-fog/captures/history_rectification.webp`

At 10% current weight, capture the moving spot just after it clears a wall edge. Disable clipping and retain the trailing region. Record frame index and pose.

### [Render · Variance clipping on](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-history-clipped)

`docs/graphics/render-features/volumetric-fog/captures/history-clipped.webp`

Match the previous frame at tolerance 1.5 with default uncertainty floors and the same blend, light trajectory, jitter and exposure.

### [Video · Moving spotlight · Clipping off](docs/graphics/render-features/volumetric-fog.html#pending-8)

`docs/media/fog.webm`

Record a fixed camera while a spotlight crosses fog and stops. Disable variance clipping. Keep temporal accumulation active. Hold the final pose for two seconds. Keep the editor MP4 master and export a WebM copy at the same frame rate for this slot.

### [Video · Moving spotlight · Clipping on](docs/graphics/render-features/volumetric-fog.html#shot-fog-clip-on)

`docs/media/fog/clip-on.mp4`

Repeat the same timed movement at tolerance 1.5. Match pre-roll and final hold. For a manually moved light, label the comparison qualitative.

### [Render · Off](docs/graphics/render-features/volumetric-fog.html#pending-4)

`docs/graphics/render-features/volumetric-fog/captures/filtering_comparison.webp`

Keep the beam crossing a sharp foreground edge. Set Filter Strength to 0%. Hold the camera, frame index, warm-up and exposure fixed.

### [Render · XYZ](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-filter-xyz)

`docs/graphics/render-features/volumetric-fog/captures/filter-xyz.webp`

Keep the beam crossing a sharp foreground edge. Use 50% strength and unit axis scales. Hold the camera, frame index, warm-up and exposure fixed.

### [Render · XY only](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-filter-xy)

`docs/graphics/render-features/volumetric-fog/captures/filter-xy.webp`

Keep the beam crossing a sharp foreground edge. Keep 50% strength and set the Z scale to zero. Hold the camera, frame index, warm-up and exposure fixed.

### [Render · Point light · Scale 0](docs/graphics/render-features/volumetric-fog.html#pending-5)

`docs/graphics/render-features/volumetric-fog/captures/punctual_comparison.webp`

Frame the region near the point light origin in fog. Set Attenuation Scale to 0 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Spot light · Scale 0](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-0)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-spot-0.webp`

Frame the region near the spot light origin in fog. Set Attenuation Scale to 0 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Point light · Scale 0.5](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-point-1)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-point-1.webp`

Frame the region near the point light origin in fog. Set Attenuation Scale to 0.5 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Spot light · Scale 0.5](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-1)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-spot-1.webp`

Frame the region near the spot light origin in fog. Set Attenuation Scale to 0.5 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Point light · Scale 1](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-point-2)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-point-2.webp`

Frame the region near the point light origin in fog. Set Attenuation Scale to 1 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Spot light · Scale 1](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-2)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-spot-2.webp`

Frame the region near the spot light origin in fog. Set Attenuation Scale to 1 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Point light · Scale 1.5](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-point-3)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-point-3.webp`

Frame the region near the point light origin in fog. Set Attenuation Scale to 1.5 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Spot light · Scale 1.5](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-3)

`docs/graphics/render-features/volumetric-fog/captures/attenuation-spot-3.webp`

Frame the region near the spot light origin in fog. Set Attenuation Scale to 1.5 and disable cone filtering. Lock camera, grid, intensity, history and exposure.

### [Render · Narrow · Cone Filter Scale 0](docs/graphics/render-features/volumetric-fog.html#pending-6)

`docs/graphics/render-features/volumetric-fog/captures/spotlight_comparison.webp`

Capture the apex at Inner 5° and Outer 10° full angles with Cone Filter Scale 0. Use attenuation scale 1, three axial and two angular samples. Keep pose, history and exposure fixed.

### [Render · Narrow · Cone Filter Scale 1](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-cone-0-1)

`docs/graphics/render-features/volumetric-fog/captures/cone-0-1.webp`

Capture the apex at Inner 5° and Outer 10° full angles with Cone Filter Scale 1. Use attenuation scale 1, three axial and two angular samples. Keep pose, history and exposure fixed.

### [Render · Wide · Cone Filter Scale 0](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-cone-1-0)

`docs/graphics/render-features/volumetric-fog/captures/cone-1-0.webp`

Capture the apex at Inner 30° and Outer 50° full angles with Cone Filter Scale 0. Use attenuation scale 1, three axial and two angular samples. Keep pose, history and exposure fixed.

### [Render · Wide · Cone Filter Scale 1](docs/graphics/render-features/volumetric-fog.html#shot-graphics-render-features-volumetric-fog-captures-cone-1-1)

`docs/graphics/render-features/volumetric-fog/captures/cone-1-1.webp`

Capture the apex at Inner 30° and Outer 50° full angles with Cone Filter Scale 1. Use attenuation scale 1, three axial and two angular samples. Keep pose, history and exposure fixed.

## graphics/systems/graphics-asset-management.html

### [Editor view · Scene and asset browser](docs/graphics/systems/graphics-asset-management.html#pending-1)

`docs/graphics/systems/graphics-asset-management/captures/overview.webp`

Show Sponza after loading with the browser open and a resident mesh selected. Include the viewport and resident asset details.

### [Render · Early](docs/graphics/systems/graphics-asset-management.html#pending-2)

`docs/graphics/systems/graphics-asset-management/captures/loading-early.webp`

Use the same stationary Sponza camera during loading. Capture the first frame with missing geometry. Keep lighting and exposure fixed.

### [Render · Partial](docs/graphics/systems/graphics-asset-management.html#shot-graphics-systems-graphics-asset-management-captures-loading-partial)

`docs/graphics/systems/graphics-asset-management/captures/loading-partial.webp`

Use the same stationary Sponza camera during loading. Show geometry with a visible fallback texture. Keep lighting and exposure fixed.

### [Render · Complete](docs/graphics/systems/graphics-asset-management.html#shot-graphics-systems-graphics-asset-management-captures-loading-complete)

`docs/graphics/systems/graphics-asset-management/captures/loading-complete.webp`

Use the same stationary Sponza camera during loading. Capture the fully resolved material on the same geometry. Keep lighting and exposure fixed.

### [Editor view · Streaming diagnostics](docs/graphics/systems/graphics-asset-management.html#pending-3)

`docs/graphics/systems/graphics-asset-management/captures/streaming-inspector.webp`

Capture an active texture transfer before completion. Show CPU residency, submitted GPU progress, read-ahead readiness and pending submissions.

### [Editor view · Asset Settings](docs/graphics/systems/graphics-asset-management.html#pending-4)

`docs/graphics/systems/graphics-asset-management/captures/asset-settings.webp`

Frame the budgets, staging and GPU allocation values alongside the eviction controls. Keep the distinct memory categories readable.

## pbr/dithering.html

### [Render · Bistro Exterior · Clear gradient above the roofline](docs/pbr/dithering.html#shot-dithering-overview)

`docs/media/dithering/overview.webp`

Render the complete scene with a wide, smooth sky gradient just above the rooftops. Use an unscaled, lossless frame for the fine detail.

### [Debug view · Noise Pattern](docs/pbr/dithering.html#shot-dithering-pattern)

`docs/media/dithering/pattern.webp`

Capture the grayscale pattern at native resolution using lossless readback. Show a 256 × 256 pixel crop without resizing or video compression.

### [Debug view · Dithering Off / On](docs/pbr/dithering.html#shot-dithering-split)

`docs/media/dithering/split.webp`

Use Test gradient at 1920 pixels wide. Put the horizontal split through the middle. Preserve original code values in a lossless image at 1:1.

### [Render · Sky crop · Off](docs/pbr/dithering.html#shot-dithering-sky-off)

`docs/media/dithering/sky-off.webp`

Turn off Test gradient. Use the actual scene with Dithering disabled. Take a lossless 1:1 crop of the sky just above the horizon. Record the pixel bounds.

### [Render · Sky crop · On](docs/pbr/dithering.html#shot-dithering-sky-on)

`docs/media/dithering/sky-on.webp`

Enable Dithering and repeat the same lossless readback at the same pixel bounds and exposure. Keep display scaling at 100%.

## pbr/environment.html

### [Render · Bistro Exterior · Late sunlight](docs/pbr/environment.html#shot-atmosphere-overview)

`docs/media/atmosphere/overview.webp`

Frame a low sun above distant roofs. Keep a lit façade, shadowed street and the gradient from horizon to blue sky in the final frame.

### [Editor view · Sun and atmospheric integration](docs/pbr/environment.html#shot-atmosphere-setup)

`docs/media/atmosphere/setup.webp`

Show the Atmosphere Inspector in a scene with one sun. Include observer settings, cubemap resolution, View Samples and Sun Samples alongside the horizon.

### [Render · Hₘ = 1.2 km · Look for haze confined close to the horizon.](docs/pbr/environment.html#shot-height-low)

`docs/media/height-low.webp`

Use the same low camera over a long Bistro Exterior sightline. Look for haze confined close to the horizon.

### [Render · Hₘ = 2.4 km · At 2.4 km the aerosol density now reaches 37%. Compare the vertical extent of the haze.](docs/pbr/environment.html#shot-height-high)

`docs/media/height-high.webp`

Use the same low camera over a long Bistro Exterior sightline. At 2.4 km the aerosol density now reaches 37%. Compare the vertical extent of the haze.

### [Render · Sun elevation 60° · A short solar path delivers a relatively neutral beam to the lower air.](docs/pbr/environment.html#shot-sun-high)

`docs/media/sun-high.webp`

Keep a pale wall and distant skyline in view. Vary only the sun elevation. A short solar path delivers a relatively neutral beam to the lower air.

### [Render · Sun elevation 5° · The longer solar path removes more blue. Compare the color near the horizon.](docs/pbr/environment.html#shot-sun-low)

`docs/media/sun-low.webp`

Keep a pale wall and distant skyline in view. Vary only the sun elevation. The longer solar path removes more blue. Compare the color near the horizon.

### [Debug view · View Transmittance](docs/pbr/environment.html#shot-transmittance)

`docs/media/transmittance.webp`

In Basic Scene, select the sun and use the same wide view from the horizon to the zenith. Compare the horizon with the zenith to inspect optical path length. Keep the preview EV fixed for both scattering captures.

### [Render · βᵣ blue · 0.5× · Keep red and green fixed. Inspect the sky 90° from the sun.](docs/pbr/environment.html#shot-blue-half)

`docs/media/blue-half.webp`

Keep the camera perpendicular to the sun with a clear sky. Keep red and green fixed. Inspect the sky 90° from the sun.

### [Render · βᵣ blue · 1× · Restore the default blue coefficient and compare the tint at the same angle.](docs/pbr/environment.html#shot-blue-full)

`docs/media/blue-full.webp`

Keep the camera perpendicular to the sun with a clear sky. Restore the default blue coefficient and compare the tint at the same angle.

### [Debug view · Rayleigh Scattering](docs/pbr/environment.html#shot-rayleigh)

`docs/media/rayleigh.webp`

In Basic Scene, select the sun and use the same wide view from the horizon to the zenith. Look for a broad sky gradient away from the solar disc. Keep the preview EV fixed for both scattering captures.

### [Render · g = 0.80 · Center the sun and compare the width of the luminous region.](docs/pbr/environment.html#shot-phase-wide)

`docs/media/phase-wide.webp`

Center the sun above the rooftops and hold the display exposure. Center the sun and compare the width of the luminous region.

### [Render · g = 0.97 · The default phase concentrates energy close to the solar direction. Inspect the falloff outside the peak.](docs/pbr/environment.html#shot-phase-narrow)

`docs/media/phase-narrow.webp`

Center the sun above the rooftops and hold the display exposure. The default phase concentrates energy close to the solar direction. Inspect the falloff outside the peak.

### [Debug view · Mie Scattering](docs/pbr/environment.html#shot-mie)

`docs/media/mie.webp`

In Basic Scene, select the sun and use the same wide view from the horizon to the zenith. Compare the halo against the Rayleigh view at the same exposure. Keep the preview EV fixed for both scattering captures.

### [Render · 12 view · 6 sun · Use a low sun and inspect the gradient just above the horizon.](docs/pbr/environment.html#shot-view-12)

`docs/media/view-12.webp`

At low sun, hold Sun Samples at 6 and keep the same horizon crop. Use a low sun and inspect the gradient just above the horizon.

### [Render · 24 view · 6 sun · Compare the same crop for changes in banding and brightness at twice the view sampling cost.](docs/pbr/environment.html#shot-view-24)

`docs/media/view-24.webp`

At low sun, hold Sun Samples at 6 and keep the same horizon crop. Compare the same crop for changes in banding and brightness at twice the view sampling cost.

### [Render · 24 view · 6 sun · Inspect the transition between sunlit air and the planet’s shadow.](docs/pbr/environment.html#shot-light-6)

`docs/media/light-6.webp`

Use 24 View Samples and frame the boundary of the planet’s shadow. Inspect the transition between sunlit air and the planet’s shadow.

### [Render · 24 view · 12 sun · Doubling solar samples raises the maximum secondary count from 144 to 288. Compare the transition color.](docs/pbr/environment.html#shot-light-12)

`docs/media/light-12.webp`

Use 24 View Samples and frame the boundary of the planet’s shadow. Doubling solar samples raises the maximum secondary count from 144 to 288. Compare the transition color.

## pbr/exposure.html

### [Render · Metering a high-contrast frame](docs/pbr/exposure.html#shot-display-doorway)

`docs/media/display/doorway.webp`

Capture the final frame just as the Bistro doorway enters view. Keep the bright opening and dark foreground visible. Record seconds from the start of the move and exposure limits.

### [Video · Adaptation · Default rates](docs/pbr/exposure.html#shot-display-adapt-default)

`docs/media/display/adapt-default.mp4`

Replay an eight-second camera track from the Bistro interior toward the bright doorway and back. Hold at both ends. Use default adaptation speeds and record the same pre-roll.

### [Video · Adaptation · Slower response](docs/pbr/exposure.html#shot-display-adapt-slow)

`docs/media/display/adapt-slow.mp4`

Repeat the track and pre-roll at identical frame rate with both adaptation rates at 0.25. Leave percentiles, compensation and exposure limits fixed.

## pbr/fog.html

### [Render · Sponza · Light through an arch](docs/pbr/fog.html#shot-fog-overview)

`docs/media/fog/overview.webp`

Frame an illuminated shaft crossing a shaded arch. Keep a foreground silhouette, middle-distance stonework and the far wall visible in the lit image.

### [Render · Fog disabled](docs/pbr/fog.html#shot-fog-clear)

`docs/media/fog/clear.webp`

Use the same Sponza arch as the opening with Volumetric Fog disabled. Keep the sun direction and exposure fixed and frame the distant stonework.

### [Render · Homogeneous fog · Extinction 0.02](docs/pbr/fog.html#shot-fog-medium)

`docs/media/fog/medium.webp`

Enable fog at extinction 0.02 and zero Height Falloff. Wait for history to settle and hold the same camera. Compare the distant stonework with the near arch.

### [Debug view · Extinction](docs/pbr/fog.html#shot-fog-height)

`docs/media/fog/height.webp`

Apply nonzero Height Falloff. Select a fixed slice across the arch. Show the vertical gradient and record Base Height, Height Falloff and the slice index.

### [Debug view · Injected Scattering](docs/pbr/fog.html#shot-fog-injected)

`docs/media/fog/injected.webp`

Use one fixed slice crossing a shadowed shaft. Keep the pillar, slice number and preview EV as the reference for the next two stages.

### [Debug view · Temporal Scattering](docs/pbr/fog.html#shot-fog-temporal)

`docs/media/fog/temporal.webp`

Reproduce the injection view with temporal accumulation enabled. Keep the same depth slice and EV, and show the resolved edge.

### [Debug view · Temporal Difference](docs/pbr/fog.html#shot-fog-difference)

`docs/media/fog/difference.webp`

At the same point in the light movement, capture the absolute difference on the same slice. Show the region behind the moving cone.

### [Debug view · Spatially Filtered Scattering](docs/pbr/fog.html#shot-fog-filtered)

`docs/media/fog/filtered.webp`

Use the previous slice and EV at Filter Strength 50% and unit axis scales. Retain the same narrow beam edge.

### [Debug view · Integrated Scattering](docs/pbr/fog.html#shot-fog-integrated)

`docs/media/fog/integrated.webp`

Switch to Scene depth. Frame the bright arch and the near pillar to show integrated light up to the visible surface.

### [Debug view · Transmittance](docs/pbr/fog.html#shot-fog-transmittance)

`docs/media/fog/transmittance.webp`

Keep Scene depth and the previous archway pose. Capture near stone and distant walls side by side. White means clear and black means opaque.

### [Video · Crossing a shaft of sunlight](docs/pbr/fog.html#shot-fog-walk)

`docs/media/fog/walk.mp4`

Use Camera timeline for a slow move from the dark side of the pillar into the shaft. Keep the sun still, lock exposure and hold the final pose for two seconds to reveal settling.

## pbr/ibl.html

### [Render · Bistro Exterior · Same sky, different surfaces](docs/pbr/ibl.html#shot-ibl-overview)

`docs/media/ibl/overview.webp`

Place a matte dielectric and polished metal sphere beneath a shaded awning. Keep the bright street and sky visible to relate the reflected environment to the scene.

### [Render · Diffuse intensity · 0. Inspect the shadowed side of a matte surface with specular intensity fixed at 1.](docs/pbr/ibl.html#shot-ibl-isolation-1)

`docs/media/ibl/isolation-1.webp`

Frame a matte sphere under the Bistro awning. Diffuse intensity · 0. Inspect the shadowed side of a matte surface with specular intensity fixed at 1.

### [Render · Diffuse intensity · 1. Compare the fill light on the same surface. Keep direct lighting fixed.](docs/pbr/ibl.html#shot-ibl-isolation-2)

`docs/media/ibl/isolation-2.webp`

Frame a matte sphere under the Bistro awning. Diffuse intensity · 1. Compare the fill light on the same surface. Keep direct lighting fixed.

### [Debug view · Diffuse Irradiance · 16 diffuse samples. Look for uneven bands in the irradiance cubemap under a bright sky.](docs/pbr/ibl.html#shot-ibl-diffuse-1)

`docs/media/ibl/diffuse-1.webp`

Use the cubemap projection and hold the bright sky fixed. 16 diffuse samples. Look for uneven bands in the irradiance cubemap under a bright sky.

### [Debug view · Diffuse Irradiance · 256 diffuse samples. Check the same gradient and the transition across the horizon.](docs/pbr/ibl.html#shot-ibl-diffuse-2)

`docs/media/ibl/diffuse-2.webp`

Use the cubemap projection and hold the bright sky fixed. 256 diffuse samples. Check the same gradient and the transition across the horizon.

### [Debug view · Diffuse Irradiance](docs/pbr/ibl.html#shot-ibl-matte-sphere)

`docs/media/ibl/matte-sphere.webp`

Select Sphere with diffuse intensity 1 and show a white dielectric under the same sky as the opening shot. Keep the bright side in frame.

### [Debug view · Prefiltered Environment · Roughness · 0.10. Use the white metal sphere and locate a sharp, bright reflection.](docs/pbr/ibl.html#shot-ibl-roughness-1)

`docs/media/ibl/roughness-1.webp`

Select Sphere and keep the same view and preview exposure. Roughness · 0.10. Use the white metal sphere and locate a sharp, bright reflection.

### [Debug view · Prefiltered Environment · Roughness · 0.75. Keep the view fixed and compare the width and peak brightness of that reflection.](docs/pbr/ibl.html#shot-ibl-roughness-2)

`docs/media/ibl/roughness-2.webp`

Select Sphere and keep the same view and preview exposure. Roughness · 0.75. Keep the view fixed and compare the width and peak brightness of that reflection.

### [Debug view · Prefiltered Environment · 16 specular samples. Inspect the filtered environment at roughness 0.45 near a small bright source.](docs/pbr/ibl.html#shot-ibl-specular-1)

`docs/media/ibl/specular-1.webp`

Select Cubemap and use roughness 0.45 with the same bright sky. 16 specular samples. Inspect the filtered environment at roughness 0.45 near a small bright source.

### [Debug view · Prefiltered Environment · 128 specular samples. Compare the same region for residual streaks and isolated bright spots.](docs/pbr/ibl.html#shot-ibl-specular-2)

`docs/media/ibl/specular-2.webp`

Select Cubemap and use roughness 0.45 with the same bright sky. 128 specular samples. Compare the same region for residual streaks and isolated bright spots.

### [Debug view · BRDF Integration LUT · Scale · A. The smooth, face-on corner approaches white.](docs/pbr/ibl.html#shot-ibl-lut-1)

`docs/media/ibl/lut-1.webp`

Capture the full LUT with the requested channel selected and both axes visible. Scale · A. The smooth, face-on corner approaches white.

### [Debug view · BRDF Integration LUT · Bias · B. Compare the grazing edge with the face-on edge at low roughness.](docs/pbr/ibl.html#shot-ibl-lut-2)

`docs/media/ibl/lut-2.webp`

Capture the full LUT with the requested channel selected and both axes visible. Bias · B. Compare the grazing edge with the face-on edge at low roughness.

## pbr/index.html

### [Render · Sponza · Complete PBR frame](docs/pbr/index.html#shot-pipeline-sponza)

`docs/media/pipeline/sponza.webp`

Render a wide view down the atrium. Keep the sky opening, lit stone, a reflective surface, a cast shadow and a shaft of light in the same frame. Use the complete PBR pipeline and hide editor overlays.

### [Video · From the arcade into sunlight](docs/pbr/index.html#shot-pipeline-atrium)

`docs/media/pipeline/atrium.mp4`

Use Camera timeline for one 10-second take. Begin in the shade, move past a column, tilt toward the sky and hold on the lit floor long enough for exposure to settle. Keep the final color output visible.

### [Render · Visible environment](docs/pbr/index.html#shot-pipeline-sky)

`docs/media/pipeline/sky.webp`

Crop the clear sky and column edge from the courtyard camera. Keep the sun at the right of the opening.

### [Render · Reflected environment](docs/pbr/index.html#shot-pipeline-reflection)

`docs/media/pipeline/reflection.webp`

Frame a smooth test sphere under that same sky. Include the sun reflection and a rougher adjacent surface so the change in sharpness is visible.

## pbr/lights.html

### [Render · Bistro Interior · Punctual lighting](docs/pbr/lights.html#shot-lights-overview)

`docs/media/lights/overview.webp`

Frame a table under a pendant with a warm local light, a cooler window contribution and a visible falloff against the wall. Keep the room in context.

### [Render · Directional · Sunlit courtyard](docs/pbr/lights.html#shot-lights-sun)

`docs/media/lights/sun.webp`

Keep one sun in Sponza and frame a column that casts a long shadow across a stone wall.

### [Editor view · Directional Light · Selection draw](docs/pbr/lights.html#shot-lights-sun-selected)

`docs/media/lights/sun-selected.webp`

Select the sun. Capture its direction arrow and sun symbol against the same column, with the rotation visible in the Inspector.

### [Render · Point · Light across a table](docs/pbr/lights.html#shot-lights-point)

`docs/media/lights/point.webp`

Place a point light above a Bistro table. Include a nearby place setting and a distant wall outside the chosen range.

### [Editor view · Point Light · Range sphere](docs/pbr/lights.html#shot-lights-point-selected)

`docs/media/lights/point-selected.webp`

Select the same point light. Show the sphere intersecting the table and stopping short of the far wall. Include the Range value.

### [Render · Spot · Pool of light](docs/pbr/lights.html#shot-lights-spot)

`docs/media/lights/spot.webp`

Aim a spot at a matte Bistro wall. Use Inner 20° and Outer 30°. Include the bright center, transition and unlit wall.

### [Editor view · Spot Light · Cone and axis](docs/pbr/lights.html#shot-lights-spot-selected)

`docs/media/lights/spot-selected.webp`

Select the same light. From a side view capture the bright outer boundary, fainter inner cone, central axis and range endpoint. Keep the wall in view.

### [Video · Widen the outer cone](docs/pbr/lights.html#shot-lights-cone-edit)

`docs/media/lights/cone-edit.mp4`

Record an Editor walkthrough with the selected light and wall visible. Hold Inner at 20° and widen Outer from 30° to 50°. Pause at both endpoints.

### [Debug view · Direct Diffuse](docs/pbr/lights.html#shot-lights-spot-diffuse)

`docs/media/lights/spot-diffuse.webp`

Leave one spot active. Show its diffuse footprint on the wall, with other direct lights disabled.

### [Debug view · Injected Scattering](docs/pbr/lights.html#shot-lights-spot-injection)

`docs/media/lights/spot-injection.webp`

Use that same spotlight and camera with fog enabled. Inspect a fixed slice through the cone and record its index and preview EV.

## pbr/opaque-material.html

### [Render · San Miguel · Cutout foliage](docs/pbr/opaque-material.html#shot-opaque-material-overview)

`docs/media/opaque-material/overview.webp`

Show a backlit branch, open sky through the leaves and its projected shadow on a pale wall. Keep the rest of the PBR pipeline active.

### [Material preview · Opaque · Controlled cutout preview](docs/pbr/opaque-material.html#shot-opaque)

`docs/media/opaque.webp`

Render a textured leaf card through a fixed PBR Opaque consumer against neutral gray. Show the leaf edge and a gap in the middle. Leave lighting, roughness and metallic fixed.

### [Material preview · Color Factor · White · Preview](docs/pbr/opaque-material.html#shot-materials-color-factor-white-preview)

`docs/media/materials/color-factor/white-preview.webp`

Use the fixed plane preview. Set the factor to (1, 1, 1, 1) with a neutral texture. Keep the light, angle and framing identical.

### [Render · Color Factor · White · In scene](docs/pbr/opaque-material.html#shot-materials-color-factor-white-lit)

`docs/media/materials/color-factor/white-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Set the factor to (1, 1, 1, 1) with a neutral texture. Keep the same camera and exposure.

### [Debug view · Base Color · White](docs/pbr/opaque-material.html#shot-materials-color-factor-white-base-color)

`docs/media/materials/color-factor/white-base-color.webp`

Reopen the matching scene at Color Factor = White. Inspect Base Color on the same object and crop. Set the factor to (1, 1, 1, 1) with a neutral texture.

### [Material preview · Color Factor · Warm · Preview](docs/pbr/opaque-material.html#shot-materials-color-factor-warm-preview)

`docs/media/materials/color-factor/warm-preview.webp`

Use the fixed plane preview. Use (1, 0.6, 0.25, 1) with the same texture. Keep the light, angle and framing identical.

### [Render · Color Factor · Warm · In scene](docs/pbr/opaque-material.html#shot-materials-color-factor-warm-lit)

`docs/media/materials/color-factor/warm-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use (1, 0.6, 0.25, 1) with the same texture. Keep the same camera and exposure.

### [Debug view · Base Color · Warm](docs/pbr/opaque-material.html#shot-materials-color-factor-warm-base-color)

`docs/media/materials/color-factor/warm-base-color.webp`

Reopen the matching scene at Color Factor = Warm. Inspect Base Color on the same object and crop. Use (1, 0.6, 0.25, 1) with the same texture.

### [Material preview · Color Factor · Half RGB · Preview](docs/pbr/opaque-material.html#shot-materials-color-factor-gray-preview)

`docs/media/materials/color-factor/gray-preview.webp`

Use the fixed plane preview. Use (0.5, 0.5, 0.5, 1). Compare the unlit color at the center. Keep the light, angle and framing identical.

### [Render · Color Factor · Half RGB · In scene](docs/pbr/opaque-material.html#shot-materials-color-factor-gray-lit)

`docs/media/materials/color-factor/gray-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use (0.5, 0.5, 0.5, 1). Compare the unlit color at the center. Keep the same camera and exposure.

### [Debug view · Base Color · Half RGB](docs/pbr/opaque-material.html#shot-materials-color-factor-gray-base-color)

`docs/media/materials/color-factor/gray-base-color.webp`

Reopen the matching scene at Color Factor = Half RGB. Inspect Base Color on the same object and crop. Use (0.5, 0.5, 0.5, 1). Compare the unlit color at the center.

### [Material preview · Base Color Texture · None · Preview](docs/pbr/opaque-material.html#shot-materials-base-color-texture-none-preview)

`docs/media/materials/base-color-texture/none-preview.webp`

Use the fixed plane preview. Clear the texture and set Color Factor to white. Keep the light, angle and framing identical.

### [Render · Base Color Texture · None · In scene](docs/pbr/opaque-material.html#shot-materials-base-color-texture-none-lit)

`docs/media/materials/base-color-texture/none-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Clear the texture and set Color Factor to white. Keep the same camera and exposure.

### [Debug view · Base Color · None](docs/pbr/opaque-material.html#shot-materials-base-color-texture-none-base-color)

`docs/media/materials/base-color-texture/none-base-color.webp`

Reopen the matching scene at Base Color Texture = None. Inspect Base Color on the same object and crop. Clear the texture and set Color Factor to white.

### [Material preview · Base Color Texture · Color chart · Preview](docs/pbr/opaque-material.html#shot-materials-base-color-texture-pattern-preview)

`docs/media/materials/base-color-texture/pattern-preview.webp`

Use the fixed plane preview. Assign a labeled, asymmetric RGB chart to reveal UV orientation. Keep the light, angle and framing identical.

### [Render · Base Color Texture · Color chart · In scene](docs/pbr/opaque-material.html#shot-materials-base-color-texture-pattern-lit)

`docs/media/materials/base-color-texture/pattern-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Assign a labeled, asymmetric RGB chart to reveal UV orientation. Keep the same camera and exposure.

### [Debug view · Base Color · Color chart](docs/pbr/opaque-material.html#shot-materials-base-color-texture-pattern-base-color)

`docs/media/materials/base-color-texture/pattern-base-color.webp`

Reopen the matching scene at Base Color Texture = Color chart. Inspect Base Color on the same object and crop. Assign a labeled, asymmetric RGB chart to reveal UV orientation.

### [Material preview · Alpha Mask · Off · Preview](docs/pbr/opaque-material.html#shot-materials-alpha-mask-off-preview)

`docs/media/materials/alpha-mask/off-preview.webp`

Use the fixed leaf card preview. Use the same RGBA leaf with Alpha Mask off. Keep the full card in frame. Keep the light, angle and framing identical.

### [Render · Alpha Mask · Off · In scene](docs/pbr/opaque-material.html#shot-materials-alpha-mask-off-lit)

`docs/media/materials/alpha-mask/off-lit.webp`

Frame a leaf against the San Miguel courtyard wall with the leaf shadow on the stone. Use the same RGBA leaf with Alpha Mask off. Keep the full card in frame. Keep the same camera and exposure.

### [Material preview · Alpha Mask · On · Preview](docs/pbr/opaque-material.html#shot-materials-alpha-mask-on-preview)

`docs/media/materials/alpha-mask/on-preview.webp`

Use the fixed leaf card preview. Enable Alpha Mask at 50% cutoff. Include a gap between two leaf tips. Keep the light, angle and framing identical.

### [Render · Alpha Mask · On · In scene](docs/pbr/opaque-material.html#shot-materials-alpha-mask-on-lit)

`docs/media/materials/alpha-mask/on-lit.webp`

Frame a leaf against the San Miguel courtyard wall with the leaf shadow on the stone. Enable Alpha Mask at 50% cutoff. Include a gap between two leaf tips. Keep the same camera and exposure.

### [Material preview · Alpha Cutoff · 20% · Preview](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-20-preview)

`docs/media/materials/alpha-cutoff/20-preview.webp`

Use the fixed leaf card preview. Enable the mask at 20%. Use white RGBA and include thin stems and the cast silhouette. Keep the light, angle and framing identical.

### [Render · Alpha Cutoff · 20% · In scene](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-20-lit)

`docs/media/materials/alpha-cutoff/20-lit.webp`

Frame a leaf against the San Miguel courtyard wall with the leaf shadow on the stone. Enable the mask at 20%. Use white RGBA and include thin stems and the cast silhouette. Keep the same camera and exposure.

### [Material preview · Alpha Cutoff · 50% · Preview](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-50-preview)

`docs/media/materials/alpha-cutoff/50-preview.webp`

Use the fixed leaf card preview. Enable the mask at 50%. Use white RGBA and include thin stems and the cast silhouette. Keep the light, angle and framing identical.

### [Render · Alpha Cutoff · 50% · In scene](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-50-lit)

`docs/media/materials/alpha-cutoff/50-lit.webp`

Frame a leaf against the San Miguel courtyard wall with the leaf shadow on the stone. Enable the mask at 50%. Use white RGBA and include thin stems and the cast silhouette. Keep the same camera and exposure.

### [Material preview · Alpha Cutoff · 80% · Preview](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-80-preview)

`docs/media/materials/alpha-cutoff/80-preview.webp`

Use the fixed leaf card preview. Enable the mask at 80%. Use white RGBA and include thin stems and the cast silhouette. Keep the light, angle and framing identical.

### [Render · Alpha Cutoff · 80% · In scene](docs/pbr/opaque-material.html#shot-materials-alpha-cutoff-80-lit)

`docs/media/materials/alpha-cutoff/80-lit.webp`

Frame a leaf against the San Miguel courtyard wall with the leaf shadow on the stone. Enable the mask at 80%. Use white RGBA and include thin stems and the cast silhouette. Keep the same camera and exposure.

### [Debug view · Shadow Map Depth](docs/pbr/opaque-material.html#shot-opaque-material-cutout-depth)

`docs/media/opaque-material/cutout-depth.webp`

Choose the light facing the leaf. At 50% cutoff, frame the caster in its depth tile with the holes visible. Record the selected cascade or face and the depth display settings.

### [Render · Shadow on the receiver](docs/pbr/opaque-material.html#shot-opaque-material-cutout-shadow)

`docs/media/opaque-material/cutout-shadow.webp`

At the same 50% cutoff, show the gaps projected onto the stone. Keep the camera close enough to separate masking from filter softness.

## pbr/opaque.html

### [Render · Sponza · Light on metal and stone](docs/pbr/opaque.html#shot-surfaces-overview)

`docs/media/surfaces/overview.webp`

Frame a polished railing against rough masonry. Keep direct highlights, reflected sky and a shadow edge visible in the complete lit frame.

### [Editor view · Selected PBR Opaque Renderable](docs/pbr/opaque.html#shot-surfaces-renderable)

`docs/media/surfaces/renderable.webp`

Select the railing test object in Sponza. Show the Geometry and Material references in the Inspector beside the object. Keep the viewport readable.

### [Render · Assigned material in context](docs/pbr/opaque.html#shot-surfaces-renderable-lit)

`docs/media/surfaces/renderable-lit.webp`

Frame that same railing without editor controls. Show the UV pattern and a highlight that crosses a bend.

### [Debug view · Normal Map Variance](docs/pbr/opaque.html#shot-surfaces-variance)

`docs/media/surfaces/variance.webp`

Frame the textured Sponza rail at a shallow angle. Include the transition from fine grooves to the distant mip.

### [Debug view · Specular AA Delta](docs/pbr/opaque.html#shot-surfaces-delta)

`docs/media/surfaces/delta.webp`

Use the same rail and pose with both filtering scales at 1. Include a smooth patch as the black reference.

### [Video · Specular anti-aliasing off](docs/pbr/opaque.html#shot-surfaces-aa-off)

`docs/media/surfaces/aa-off.mp4`

Use a six-second lateral camera track across a glossy rail. Disable Specular anti-aliasing and keep exposure and the normal map fixed.

### [Video · Specular anti-aliasing on](docs/pbr/opaque.html#shot-surfaces-aa-on)

`docs/media/surfaces/aa-on.mp4`

Replay the same track and warm-up with both variance scales at 1. Center the same small highlight so its temporal stability can be compared.

### [Debug view · Direct Fresnel](docs/pbr/opaque.html#shot-surfaces-fresnel-direct)

`docs/media/surfaces/fresnel-direct.webp`

Choose the directional light and frame the edge and center of a curved metal fitting. Hold the camera angle for the next view.

### [Debug view · Environment Fresnel](docs/pbr/opaque.html#shot-surfaces-fresnel-sky)

`docs/media/surfaces/fresnel-sky.webp`

Use the same curved fitting. Show the roughness-aware grazing term used for the diffuse IBL energy split.

### [Debug view · GGX Distribution](docs/pbr/opaque.html#shot-surfaces-ggx)

`docs/media/surfaces/ggx.webp`

Lock the light and choose a low preview EV so the center of the density peak remains readable. Record that EV.

### [Debug view · Smith Geometry](docs/pbr/opaque.html#shot-surfaces-smith)

`docs/media/surfaces/smith.webp`

Keep the same light. Include a grazing patch on the fitting and a face-on patch to separate masking from scene shadows.

### [Debug view · Direct Diffuse](docs/pbr/opaque.html#shot-surfaces-direct-diffuse)

`docs/media/surfaces/direct-diffuse.webp`

Keep both lit and shaded stone in the frame with a metal fitting. Isolate the direct diffuse contribution at the shared preview EV.

### [Debug view · Direct Specular](docs/pbr/opaque.html#shot-surfaces-direct-specular)

`docs/media/surfaces/direct-specular.webp`

Show the matching specular contribution using the same view and EV. Keep the highlight on the metal fitting visible.

### [Debug view · Indirect Diffuse](docs/pbr/opaque.html#shot-surfaces-indirect-diffuse)

`docs/media/surfaces/indirect-diffuse.webp`

Keep both lit and shaded stone in the frame with a metal fitting. Isolate the indirect diffuse contribution at the shared preview EV.

### [Debug view · Indirect Specular](docs/pbr/opaque.html#shot-surfaces-indirect-specular)

`docs/media/surfaces/indirect-specular.webp`

Show the matching specular contribution using the same view and EV. Keep the highlight on the metal fitting visible.

### [Debug view · Shadow Visibility](docs/pbr/opaque.html#shot-surfaces-visibility)

`docs/media/surfaces/visibility.webp`

Select the sun in Sponza and show the directional shadow cutting across the same paving and railing. Include both fully lit and fully blocked receivers.

### [Editor view · Material and prefab previews](docs/pbr/opaque.html#shot-surfaces-preview-rig)

`docs/media/surfaces/preview-rig.webp`

Open the same PBR material and its prefab in the editor. Show the sphere preview beside the prefab’s own geometry using the built-in preview lighting.

## pbr/output.html

### [Render · Bistro Interior · Window and shadow detail](docs/pbr/output.html#shot-display-overview)

`docs/media/display/overview.webp`

Keep the bright exterior, a colored highlight and a dark table in one final frame. Let the meter settle at 0 EV compensation.

### [Debug view · Exposure Limits](docs/pbr/output.html#shot-display-limits)

`docs/media/display/limits.webp`

Show the bright Bistro window and dark furniture. Keep the current min and max visible in the Inspector and retain a region inside the configured limits.

### [Debug view · Before / After ACES](docs/pbr/output.html#shot-display-aces)

`docs/media/display/aces.webp`

Place the split across a bright window frame so the same detail spans both halves. Use 0 EV compensation. The left side shows exposed RGB clipped to display range.

### [Debug view · Output Clipping](docs/pbr/output.html#shot-display-clipped)

`docs/media/display/clipped.webp`

Use the same lit interior. Include a bright outdoor edge, dark furnishings and a colored object. Preserve the clipping legend and note compensation.

### [Render · −1 EV compensation](docs/pbr/output.html#shot-display-minus-one)

`docs/media/display/minus-one.webp`

Use the Bistro doorway with the meter settled and identical exposure limits. Change only Compensation to −1 EV. Compare the window trim and the shadows below the table.

### [Render · 0 EV compensation](docs/pbr/output.html#shot-display-zero)

`docs/media/display/zero.webp`

Use the Bistro doorway with the meter settled and identical exposure limits. Change only Compensation to 0 EV. Compare the window trim and the shadows below the table.

### [Render · +1 EV compensation](docs/pbr/output.html#shot-display-plus-one)

`docs/media/display/plus-one.webp`

Use the Bistro doorway with the meter settled and identical exposure limits. Change only Compensation to +1 EV. Compare the window trim and the shadows below the table.

## pbr/pbr-opaque.html

### [Material preview · PBR Opaque · Reference sphere](docs/pbr/pbr-opaque.html#shot-pbr-opaque)

`docs/media/pbr-opaque.webp`

Use the material preview in the editor. Show a smooth, warm metal sphere at 30% roughness with the reflected light in view. Keep the neutral background and crop out unrelated panels.

### [Material preview · Opaque Material · Gray · Preview](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-stone-preview)

`docs/media/materials/opaque-material/stone-preview.webp`

Use the fixed sphere preview. Choose an Opaque asset with RGB (0.5, 0.5, 0.5). Keep metallic at zero. Keep the light, angle and framing identical.

### [Render · Opaque Material · Gray · In scene](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-stone-lit)

`docs/media/materials/opaque-material/stone-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Choose an Opaque asset with RGB (0.5, 0.5, 0.5). Keep metallic at zero. Keep the same camera and exposure.

### [Debug view · Base Color · Gray](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-stone-base-color)

`docs/media/materials/opaque-material/stone-base-color.webp`

Reopen the matching scene at Opaque Material = Gray. Inspect Base Color on the same object and crop. Choose an Opaque asset with RGB (0.5, 0.5, 0.5). Keep metallic at zero.

### [Material preview · Opaque Material · Clay · Preview](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-clay-preview)

`docs/media/materials/opaque-material/clay-preview.webp`

Use the fixed sphere preview. Change only the reference to an otherwise identical asset with RGB (0.7, 0.2, 0.1). Keep the light, angle and framing identical.

### [Render · Opaque Material · Clay · In scene](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-clay-lit)

`docs/media/materials/opaque-material/clay-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Change only the reference to an otherwise identical asset with RGB (0.7, 0.2, 0.1). Keep the same camera and exposure.

### [Debug view · Base Color · Clay](docs/pbr/pbr-opaque.html#shot-materials-opaque-material-clay-base-color)

`docs/media/materials/opaque-material/clay-base-color.webp`

Reopen the matching scene at Opaque Material = Clay. Inspect Base Color on the same object and crop. Change only the reference to an otherwise identical asset with RGB (0.7, 0.2, 0.1).

### [Material preview · Metallic · 0% · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-0-preview)

`docs/media/materials/metallic/0-preview.webp`

Use the fixed sphere preview. Set Metallic to 0%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the light, angle and framing identical.

### [Render · Metallic · 0% · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-0-lit)

`docs/media/materials/metallic/0-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Metallic to 0%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the same camera and exposure.

### [Debug view · Metalness · 0%](docs/pbr/pbr-opaque.html#shot-materials-metallic-0-metalness)

`docs/media/materials/metallic/0-metalness.webp`

Reopen the matching scene at Metallic = 0%. Inspect Metalness on the same object and crop. Set Metallic to 0%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color.

### [Material preview · Metallic · 50% · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-50-preview)

`docs/media/materials/metallic/50-preview.webp`

Use the fixed sphere preview. Set Metallic to 50%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the light, angle and framing identical.

### [Render · Metallic · 50% · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-50-lit)

`docs/media/materials/metallic/50-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Metallic to 50%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the same camera and exposure.

### [Debug view · Metalness · 50%](docs/pbr/pbr-opaque.html#shot-materials-metallic-50-metalness)

`docs/media/materials/metallic/50-metalness.webp`

Reopen the matching scene at Metallic = 50%. Inspect Metalness on the same object and crop. Set Metallic to 50%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color.

### [Material preview · Metallic · 100% · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-100-preview)

`docs/media/materials/metallic/100-preview.webp`

Use the fixed sphere preview. Set Metallic to 100%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the light, angle and framing identical.

### [Render · Metallic · 100% · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-100-lit)

`docs/media/materials/metallic/100-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Metallic to 100%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color. Keep the same camera and exposure.

### [Debug view · Metalness · 100%](docs/pbr/pbr-opaque.html#shot-materials-metallic-100-metalness)

`docs/media/materials/metallic/100-metalness.webp`

Reopen the matching scene at Metallic = 100%. Inspect Metalness on the same object and crop. Set Metallic to 100%, use a warm base color, roughness 30% and no packed map. Compare the reflected light color.

### [Material preview · Roughness · 10% · Preview](docs/pbr/pbr-opaque.html#shot-materials-roughness-10-preview)

`docs/media/materials/roughness/10-preview.webp`

Use the fixed sphere preview. Set Roughness to 10%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the light, angle and framing identical.

### [Render · Roughness · 10% · In scene](docs/pbr/pbr-opaque.html#shot-materials-roughness-10-lit)

`docs/media/materials/roughness/10-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Roughness to 10%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the same camera and exposure.

### [Debug view · Authored Roughness · 10%](docs/pbr/pbr-opaque.html#shot-materials-roughness-10-authored-roughness)

`docs/media/materials/roughness/10-authored-roughness.webp`

Reopen the matching scene at Roughness = 10%. Inspect Authored Roughness on the same object and crop. Set Roughness to 10%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Debug view · Effective Roughness · 10%](docs/pbr/pbr-opaque.html#shot-materials-roughness-10-effective-roughness)

`docs/media/materials/roughness/10-effective-roughness.webp`

Reopen the matching scene at Roughness = 10%. Inspect Effective Roughness on the same object and crop. Set Roughness to 10%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Material preview · Roughness · 40% · Preview](docs/pbr/pbr-opaque.html#shot-materials-roughness-40-preview)

`docs/media/materials/roughness/40-preview.webp`

Use the fixed sphere preview. Set Roughness to 40%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the light, angle and framing identical.

### [Render · Roughness · 40% · In scene](docs/pbr/pbr-opaque.html#shot-materials-roughness-40-lit)

`docs/media/materials/roughness/40-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Roughness to 40%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the same camera and exposure.

### [Debug view · Authored Roughness · 40%](docs/pbr/pbr-opaque.html#shot-materials-roughness-40-authored-roughness)

`docs/media/materials/roughness/40-authored-roughness.webp`

Reopen the matching scene at Roughness = 40%. Inspect Authored Roughness on the same object and crop. Set Roughness to 40%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Debug view · Effective Roughness · 40%](docs/pbr/pbr-opaque.html#shot-materials-roughness-40-effective-roughness)

`docs/media/materials/roughness/40-effective-roughness.webp`

Reopen the matching scene at Roughness = 40%. Inspect Effective Roughness on the same object and crop. Set Roughness to 40%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Material preview · Roughness · 80% · Preview](docs/pbr/pbr-opaque.html#shot-materials-roughness-80-preview)

`docs/media/materials/roughness/80-preview.webp`

Use the fixed sphere preview. Set Roughness to 80%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the light, angle and framing identical.

### [Render · Roughness · 80% · In scene](docs/pbr/pbr-opaque.html#shot-materials-roughness-80-lit)

`docs/media/materials/roughness/80-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Roughness to 80%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the same camera and exposure.

### [Debug view · Authored Roughness · 80%](docs/pbr/pbr-opaque.html#shot-materials-roughness-80-authored-roughness)

`docs/media/materials/roughness/80-authored-roughness.webp`

Reopen the matching scene at Roughness = 80%. Inspect Authored Roughness on the same object and crop. Set Roughness to 80%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Debug view · Effective Roughness · 80%](docs/pbr/pbr-opaque.html#shot-materials-roughness-80-effective-roughness)

`docs/media/materials/roughness/80-effective-roughness.webp`

Reopen the matching scene at Roughness = 80%. Inspect Effective Roughness on the same object and crop. Set Roughness to 80%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Material preview · Roughness · 100% · Preview](docs/pbr/pbr-opaque.html#shot-materials-roughness-100-preview)

`docs/media/materials/roughness/100-preview.webp`

Use the fixed sphere preview. Set Roughness to 100%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the light, angle and framing identical.

### [Render · Roughness · 100% · In scene](docs/pbr/pbr-opaque.html#shot-materials-roughness-100-lit)

`docs/media/materials/roughness/100-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Set Roughness to 100%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge. Keep the same camera and exposure.

### [Debug view · Authored Roughness · 100%](docs/pbr/pbr-opaque.html#shot-materials-roughness-100-authored-roughness)

`docs/media/materials/roughness/100-authored-roughness.webp`

Reopen the matching scene at Roughness = 100%. Inspect Authored Roughness on the same object and crop. Set Roughness to 100%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Debug view · Effective Roughness · 100%](docs/pbr/pbr-opaque.html#shot-materials-roughness-100-effective-roughness)

`docs/media/materials/roughness/100-effective-roughness.webp`

Reopen the matching scene at Roughness = 100%. Inspect Effective Roughness on the same object and crop. Set Roughness to 100%. Clear the packed texture, keep the same fine normal map and metallic at 100%. Inspect the reflected column edge.

### [Material preview · Metallic Roughness Texture · None · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-none-preview)

`docs/media/materials/metallic-roughness-texture/none-preview.webp`

Use the fixed sphere preview. Remove the texture. Check the uniform reference. Keep the light, angle and framing identical.

### [Render · Metallic Roughness Texture · None · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-none-lit)

`docs/media/materials/metallic-roughness-texture/none-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Remove the texture. Check the uniform reference. Keep the same camera and exposure.

### [Debug view · Authored Roughness · None](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-none-authored-roughness)

`docs/media/materials/metallic-roughness-texture/none-authored-roughness.webp`

Reopen the matching scene at Metallic Roughness Texture = None. Inspect Authored Roughness on the same object and crop. Remove the texture. Check the uniform reference.

### [Debug view · Metalness · None](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-none-metalness)

`docs/media/materials/metallic-roughness-texture/none-metalness.webp`

Reopen the matching scene at Metallic Roughness Texture = None. Inspect Metalness on the same object and crop. Remove the texture. Check the uniform reference.

### [Material preview · Metallic Roughness Texture · Green ramp · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-green-preview)

`docs/media/materials/metallic-roughness-texture/green-preview.webp`

Use the fixed sphere preview. Use a horizontal green ramp from 0 to 1 with blue fixed at 1. Keep the light, angle and framing identical.

### [Render · Metallic Roughness Texture · Green ramp · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-green-lit)

`docs/media/materials/metallic-roughness-texture/green-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Use a horizontal green ramp from 0 to 1 with blue fixed at 1. Keep the same camera and exposure.

### [Debug view · Authored Roughness · Green ramp](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-green-authored-roughness)

`docs/media/materials/metallic-roughness-texture/green-authored-roughness.webp`

Reopen the matching scene at Metallic Roughness Texture = Green ramp. Inspect Authored Roughness on the same object and crop. Use a horizontal green ramp from 0 to 1 with blue fixed at 1.

### [Debug view · Metalness · Green ramp](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-green-metalness)

`docs/media/materials/metallic-roughness-texture/green-metalness.webp`

Reopen the matching scene at Metallic Roughness Texture = Green ramp. Inspect Metalness on the same object and crop. Use a horizontal green ramp from 0 to 1 with blue fixed at 1.

### [Material preview · Metallic Roughness Texture · Blue ramp · Preview](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-blue-preview)

`docs/media/materials/metallic-roughness-texture/blue-preview.webp`

Use the fixed sphere preview. Use a horizontal blue ramp from 0 to 1 with green fixed at 1. Keep the light, angle and framing identical.

### [Render · Metallic Roughness Texture · Blue ramp · In scene](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-blue-lit)

`docs/media/materials/metallic-roughness-texture/blue-lit.webp`

Frame the test object beside the Sponza railing with a strong grazing reflection. Use a horizontal blue ramp from 0 to 1 with green fixed at 1. Keep the same camera and exposure.

### [Debug view · Authored Roughness · Blue ramp](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-blue-authored-roughness)

`docs/media/materials/metallic-roughness-texture/blue-authored-roughness.webp`

Reopen the matching scene at Metallic Roughness Texture = Blue ramp. Inspect Authored Roughness on the same object and crop. Use a horizontal blue ramp from 0 to 1 with green fixed at 1.

### [Debug view · Metalness · Blue ramp](docs/pbr/pbr-opaque.html#shot-materials-metallic-roughness-texture-blue-metalness)

`docs/media/materials/metallic-roughness-texture/blue-metalness.webp`

Reopen the matching scene at Metallic Roughness Texture = Blue ramp. Inspect Metalness on the same object and crop. Use a horizontal blue ramp from 0 to 1 with green fixed at 1.

### [Material preview · Normal Scale · 0 · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-0-preview)

`docs/media/materials/normal-scale/0-preview.webp`

Use the fixed sphere preview. Use the same detailed normal map and set Normal Scale to 0. Look at the grooves crossing the highlight. Keep the light, angle and framing identical.

### [Render · Normal Scale · 0 · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-0-lit)

`docs/media/materials/normal-scale/0-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use the same detailed normal map and set Normal Scale to 0. Look at the grooves crossing the highlight. Keep the same camera and exposure.

### [Debug view · World Normal · 0](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-0-world-normal)

`docs/media/materials/normal-scale/0-world-normal.webp`

Reopen the matching scene at Normal Scale = 0. Inspect World Normal on the same object and crop. Use the same detailed normal map and set Normal Scale to 0. Look at the grooves crossing the highlight.

### [Material preview · Normal Scale · 1 · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-1-preview)

`docs/media/materials/normal-scale/1-preview.webp`

Use the fixed sphere preview. Use the same detailed normal map and set Normal Scale to 1. Look at the grooves crossing the highlight. Keep the light, angle and framing identical.

### [Render · Normal Scale · 1 · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-1-lit)

`docs/media/materials/normal-scale/1-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use the same detailed normal map and set Normal Scale to 1. Look at the grooves crossing the highlight. Keep the same camera and exposure.

### [Debug view · World Normal · 1](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-1-world-normal)

`docs/media/materials/normal-scale/1-world-normal.webp`

Reopen the matching scene at Normal Scale = 1. Inspect World Normal on the same object and crop. Use the same detailed normal map and set Normal Scale to 1. Look at the grooves crossing the highlight.

### [Material preview · Normal Scale · 2 · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-2-preview)

`docs/media/materials/normal-scale/2-preview.webp`

Use the fixed sphere preview. Use the same detailed normal map and set Normal Scale to 2. Look at the grooves crossing the highlight. Keep the light, angle and framing identical.

### [Render · Normal Scale · 2 · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-2-lit)

`docs/media/materials/normal-scale/2-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use the same detailed normal map and set Normal Scale to 2. Look at the grooves crossing the highlight. Keep the same camera and exposure.

### [Debug view · World Normal · 2](docs/pbr/pbr-opaque.html#shot-materials-normal-scale-2-world-normal)

`docs/media/materials/normal-scale/2-world-normal.webp`

Reopen the matching scene at Normal Scale = 2. Inspect World Normal on the same object and crop. Use the same detailed normal map and set Normal Scale to 2. Look at the grooves crossing the highlight.

### [Material preview · Normal Texture · None · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-none-preview)

`docs/media/materials/normal-texture/none-preview.webp`

Use the fixed sphere preview. Clear the map and leave Normal Scale at 1. Keep the light, angle and framing identical.

### [Render · Normal Texture · None · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-none-lit)

`docs/media/materials/normal-texture/none-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Clear the map and leave Normal Scale at 1. Keep the same camera and exposure.

### [Debug view · World Normal · None](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-none-world-normal)

`docs/media/materials/normal-texture/none-world-normal.webp`

Reopen the matching scene at Normal Texture = None. Inspect World Normal on the same object and crop. Clear the map and leave Normal Scale at 1.

### [Material preview · Normal Texture · Flat · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-flat-preview)

`docs/media/materials/normal-texture/flat-preview.webp`

Use the fixed sphere preview. Bind a flat tangent normal pointing along +Z. Keep the light, angle and framing identical.

### [Render · Normal Texture · Flat · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-flat-lit)

`docs/media/materials/normal-texture/flat-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Bind a flat tangent normal pointing along +Z. Keep the same camera and exposure.

### [Debug view · World Normal · Flat](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-flat-world-normal)

`docs/media/materials/normal-texture/flat-world-normal.webp`

Reopen the matching scene at Normal Texture = Flat. Inspect World Normal on the same object and crop. Bind a flat tangent normal pointing along +Z.

### [Material preview · Normal Texture · Grooves · Preview](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-grooves-preview)

`docs/media/materials/normal-texture/grooves-preview.webp`

Use the fixed sphere preview. Use a grooved normal map at scale 1. Hold distance and mip selection fixed. Keep the light, angle and framing identical.

### [Render · Normal Texture · Grooves · In scene](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-grooves-lit)

`docs/media/materials/normal-texture/grooves-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Use a grooved normal map at scale 1. Hold distance and mip selection fixed. Keep the same camera and exposure.

### [Debug view · World Normal · Grooves](docs/pbr/pbr-opaque.html#shot-materials-normal-texture-grooves-world-normal)

`docs/media/materials/normal-texture/grooves-world-normal.webp`

Reopen the matching scene at Normal Texture = Grooves. Inspect World Normal on the same object and crop. Use a grooved normal map at scale 1. Hold distance and mip selection fixed.

### [Material preview · Occlusion Strength · 0% · Preview](docs/pbr/pbr-opaque.html#shot-materials-occlusion-strength-zero-preview)

`docs/media/materials/occlusion-strength/zero-preview.webp`

Use the fixed sphere preview. Assign a high-contrast occlusion test map with strength at 0%. Keep the light, angle and framing identical.

### [Render · Occlusion Strength · 0% · In scene](docs/pbr/pbr-opaque.html#shot-materials-occlusion-strength-zero-lit)

`docs/media/materials/occlusion-strength/zero-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Assign a high-contrast occlusion test map with strength at 0%. Keep the same camera and exposure.

### [Material preview · Occlusion Strength · 100% · Preview](docs/pbr/pbr-opaque.html#shot-materials-occlusion-strength-full-preview)

`docs/media/materials/occlusion-strength/full-preview.webp`

Use the fixed sphere preview. Keep the map and set strength to 100%. Check the same recess for any difference. Keep the light, angle and framing identical.

### [Render · Occlusion Strength · 100% · In scene](docs/pbr/pbr-opaque.html#shot-materials-occlusion-strength-full-lit)

`docs/media/materials/occlusion-strength/full-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Keep the map and set strength to 100%. Check the same recess for any difference. Keep the same camera and exposure.

### [Material preview · Occlusion Texture · None · Preview](docs/pbr/pbr-opaque.html#shot-materials-occlusion-texture-none-preview)

`docs/media/materials/occlusion-texture/none-preview.webp`

Use the fixed sphere preview. Clear the slot at 100% strength. Keep indirect lighting enabled. Keep the light, angle and framing identical.

### [Render · Occlusion Texture · None · In scene](docs/pbr/pbr-opaque.html#shot-materials-occlusion-texture-none-lit)

`docs/media/materials/occlusion-texture/none-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Clear the slot at 100% strength. Keep indirect lighting enabled. Keep the same camera and exposure.

### [Material preview · Occlusion Texture · Assigned · Preview](docs/pbr/pbr-opaque.html#shot-materials-occlusion-texture-assigned-preview)

`docs/media/materials/occlusion-texture/assigned-preview.webp`

Use the fixed sphere preview. Bind a black and white test map at 100% strength. Record the unchanged response without adding a simulated effect. Keep the light, angle and framing identical.

### [Render · Occlusion Texture · Assigned · In scene](docs/pbr/pbr-opaque.html#shot-materials-occlusion-texture-assigned-lit)

`docs/media/materials/occlusion-texture/assigned-lit.webp`

Frame a tangent-mapped stone panel beside a column under raking sunlight. Bind a black and white test map at 100% strength. Record the unchanged response without adding a simulated effect. Keep the same camera and exposure.

### [Material preview · Emissive Factor · RGB × 0 · Preview](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-0-preview)

`docs/media/materials/emissive-factor/0-preview.webp`

Use the fixed sphere preview. Use equal RGB channels of 0 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the light, angle and framing identical.

### [Render · Emissive Factor · RGB × 0 · In scene](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-0-lit)

`docs/media/materials/emissive-factor/0-lit.webp`

Frame the same emissive sign in the shadowed Bistro entrance. Use equal RGB channels of 0 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the same camera and exposure.

### [Debug view · Emissive · RGB × 0](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-0-emissive)

`docs/media/materials/emissive-factor/0-emissive.webp`

Reopen the matching scene at Emissive Factor = RGB × 0. Inspect Emissive on the same object and crop. Use equal RGB channels of 0 with no texture. Keep the unlit surroundings in the shot to judge contrast.

### [Material preview · Emissive Factor · RGB × 1 · Preview](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-1-preview)

`docs/media/materials/emissive-factor/1-preview.webp`

Use the fixed sphere preview. Use equal RGB channels of 1 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the light, angle and framing identical.

### [Render · Emissive Factor · RGB × 1 · In scene](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-1-lit)

`docs/media/materials/emissive-factor/1-lit.webp`

Frame the same emissive sign in the shadowed Bistro entrance. Use equal RGB channels of 1 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the same camera and exposure.

### [Debug view · Emissive · RGB × 1](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-1-emissive)

`docs/media/materials/emissive-factor/1-emissive.webp`

Reopen the matching scene at Emissive Factor = RGB × 1. Inspect Emissive on the same object and crop. Use equal RGB channels of 1 with no texture. Keep the unlit surroundings in the shot to judge contrast.

### [Material preview · Emissive Factor · RGB × 4 · Preview](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-4-preview)

`docs/media/materials/emissive-factor/4-preview.webp`

Use the fixed sphere preview. Use equal RGB channels of 4 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the light, angle and framing identical.

### [Render · Emissive Factor · RGB × 4 · In scene](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-4-lit)

`docs/media/materials/emissive-factor/4-lit.webp`

Frame the same emissive sign in the shadowed Bistro entrance. Use equal RGB channels of 4 with no texture. Keep the unlit surroundings in the shot to judge contrast. Keep the same camera and exposure.

### [Debug view · Emissive · RGB × 4](docs/pbr/pbr-opaque.html#shot-materials-emissive-factor-4-emissive)

`docs/media/materials/emissive-factor/4-emissive.webp`

Reopen the matching scene at Emissive Factor = RGB × 4. Inspect Emissive on the same object and crop. Use equal RGB channels of 4 with no texture. Keep the unlit surroundings in the shot to judge contrast.

### [Material preview · Emissive Texture · None · Preview](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-none-preview)

`docs/media/materials/emissive-texture/none-preview.webp`

Use the fixed sphere preview. Leave the slot empty with factor (1, 1, 1). Keep the light, angle and framing identical.

### [Render · Emissive Texture · None · In scene](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-none-lit)

`docs/media/materials/emissive-texture/none-lit.webp`

Frame the same emissive sign in the shadowed Bistro entrance. Leave the slot empty with factor (1, 1, 1). Keep the same camera and exposure.

### [Debug view · Emissive · None](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-none-emissive)

`docs/media/materials/emissive-texture/none-emissive.webp`

Reopen the matching scene at Emissive Texture = None. Inspect Emissive on the same object and crop. Leave the slot empty with factor (1, 1, 1).

### [Material preview · Emissive Texture · Pattern · Preview](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-pattern-preview)

`docs/media/materials/emissive-texture/pattern-preview.webp`

Use the fixed sphere preview. Assign a colored lettering texture on black with the same white factor. Keep the light, angle and framing identical.

### [Render · Emissive Texture · Pattern · In scene](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-pattern-lit)

`docs/media/materials/emissive-texture/pattern-lit.webp`

Frame the same emissive sign in the shadowed Bistro entrance. Assign a colored lettering texture on black with the same white factor. Keep the same camera and exposure.

### [Debug view · Emissive · Pattern](docs/pbr/pbr-opaque.html#shot-materials-emissive-texture-pattern-emissive)

`docs/media/materials/emissive-texture/pattern-emissive.webp`

Reopen the matching scene at Emissive Texture = Pattern. Inspect Emissive on the same object and crop. Assign a colored lettering texture on black with the same white factor.

## pbr/shadows.html

### [Render · Sponza · Contact and distant shadows](docs/pbr/shadows.html#shot-shadows-overview)

`docs/media/shadows/overview.webp`

In the final lit frame, show a column base, its long shadow on the paving and a second cast shadow from a local source. Preserve light shafts and reflected fill.

### [Render · Without Shadow Caster](docs/pbr/shadows.html#shot-shadows-caster-absent)

`docs/media/shadows/caster-absent.webp`

Frame one planter under a sunlit arch. Remove Shadow Caster from the planter only and include the ground underneath.

### [Render · With Shadow Caster](docs/pbr/shadows.html#shot-shadows-caster-present)

`docs/media/shadows/caster-present.webp`

Restore the tag on the same planter. Compare its projected edge on the paving with all other casters unchanged.

### [Editor view · Directional Shadow · Split distribution](docs/pbr/shadows.html#shot-shadows-splits)

`docs/media/shadows/splits.webp`

Select the sun with four cascades. Show the Inspector distribution preview, distances, 50% scale and 10% blend. Keep the affected floor in the viewport.

### [Debug view · Cascade Selection](docs/pbr/shadows.html#shot-cascades)

`docs/media/cascades.webp`

Select the Sponza sun. Show the paving across at least two splits, including a mixed-color band and a shaded column base.

### [Render · Brazier · Near Plane 0.1](docs/pbr/shadows.html#shot-shadows-brazier-010)

`docs/media/shadows/brazier-010.webp`

Show a Sponza brazier with the light close to its metal rim. Include the nearby projected shadow at the default near distance.

### [Render · Brazier · Near Plane 0.02](docs/pbr/shadows.html#shot-shadows-brazier-002)

`docs/media/shadows/brazier-002.webp`

Use the same point light and face with Near Plane 0.02. Inspect the rim shadow and any depth artifacts. This is a scene override.

### [Debug view · Shadow Map Depth](docs/pbr/shadows.html#shot-shadows-face)

`docs/media/shadows/face.webp`

Select the brazier light and the face looking at the rim. Enable Linear depth. Include the face name and contrast value.

### [Editor view · Spot Shadow · Projection setup](docs/pbr/shadows.html#shot-shadows-spot-setup)

`docs/media/shadows/spot-setup.webp`

Select the Bistro spotlight. Show its light cone, the Spot Shadow Inspector and the raised object that should cast onto the wall.

### [Debug view · Shadow UV](docs/pbr/shadows.html#shot-shadows-spot-uv)

`docs/media/shadows/spot-uv.webp`

Select the same spotlight. Capture the wall with the red and green tile coordinates and the coverage boundary in view.

### [Debug view · Light Atlas Footprint](docs/pbr/shadows.html#shot-shadows-footprint)

`docs/media/shadows/footprint.webp`

Select a point light and a cube face. Show the chosen gold tile and its sibling tiles on the same page. Include the page index and face.

### [Editor view · Adaptive resolution · Requested and allocated sizes](docs/pbr/shadows.html#shot-shadows-lod-state)

`docs/media/shadows/lod-state.webp`

Show the Shadow LOD Inspector with the same local light near an upgrade threshold. Include its projected extent, desired size and actual allocation.

## pbr/skybox.html

### [Render · Intel Sponza · An opening to the sky](docs/pbr/skybox.html#shot-skybox-overview)

`docs/media/skybox/overview.webp`

Frame the sky through a courtyard opening between two columns at different depths. Include a sharp sun or recognizable gradient behind them.

### [Video · Translate at a fixed height](docs/pbr/skybox.html#shot-skybox-translation)

`docs/media/skybox/translation.mp4`

Use Camera timeline for a five-second sideways move past a column. Keep camera rotation, height, sun and projection fixed. Include a clear horizon.

### [Video · Rotate in place](docs/pbr/skybox.html#shot-skybox-rotation)

`docs/media/skybox/rotation.mp4`

From the original pose, pan horizontally for five seconds. Hold camera position and the sky settings fixed. Keep the same column visible at the start.

### [Render · Which pixels receive the sky?](docs/pbr/skybox.html#shot-skybox-edge)

`docs/media/skybox/edge.webp`

Capture a detailed crop of the boundary between the roof and sky in Intel Sponza. Place a foreground column against the bright region to show which pixels survive the depth test.

# Other pending pages

These older entries are outside the graphics update.

## editor/diagnostics.html

### [Missing image · Cascade Selection](docs/editor/diagnostics.html#pending-1)

`docs/media/cascade-selection.webp`

Capture the same view with and without the cascade overlay. Include the visualization settings.

### [Missing image · Frame timings and memory](docs/editor/diagnostics.html#pending-2)

`docs/media/profiling.webp`

Show a representative frame with CPU timings, GPU feature timings, memory usage and the capture configuration.

## editor/import.html

### [Missing video · Source model to prefab](docs/editor/import.html#pending-1)

`docs/media/import.webm`

Capture the Prefabs tab import, the resulting assets and an instance in the scene.

## editor/previews.html

### [Missing image · Material preview and scene](docs/editor/previews.html#pending-1)

`docs/media/preview.webp`

Compare the same metallic material under preview lighting and the Sponza environment.

## editor/workspace.html

### [Missing video · Transform gizmo and snapping](docs/editor/workspace.html#pending-1)

`docs/media/workspace.webm`

Move a selected child using snapping, undo the move and show the inspector values.

## engine/systems.html

### [Missing image · Prefab hierarchy and shared mesh](docs/engine/systems.html#pending-1)

`docs/media/prefab.webp`

Show two instances in the hierarchy and the shared native mesh in the asset browser.

## start.html

### [Missing video · First launch and project setup](docs/start.html#pending-1)

`docs/media/first-launch.webm`

Record the launcher, Basic Scene selection, the project settings and the resulting viewport.

