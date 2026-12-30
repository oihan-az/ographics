window.omegaDocs = [
  {
    "path": "index.html",
    "group": "Overview",
    "title": "Omega",
    "intro": "",
    "sections": [],
    "gaps": []
  },
  {
    "path": "start.html",
    "group": "Overview",
    "title": "Get started",
    "intro": "Build the Windows workspace to run the editor with its PBR plugin. For a smaller experiment, build one graphics library independently.",
    "sections": [
      [
        "build-the-workspace",
        "Build the workspace"
      ],
      [
        "create-a-first-scene",
        "Create a first scene"
      ],
      [
        "troubleshooting",
        "Troubleshooting"
      ],
      [
        "choose-a-starting-point",
        "Choose a starting point"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing video · First launch and project setup"
      ]
    ]
  },
  {
    "path": "engine/index.html",
    "group": "Overview",
    "title": "Omega Engine",
    "intro": "A modular C++ runtime for real-time graphics. It manages entities, scenes and assets and connects them to the active rendering pipeline.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "editor/index.html",
    "group": "Overview",
    "title": "Omega Editor",
    "intro": "A desktop workspace for building and inspecting Omega scenes. It brings together asset importing, viewport editing, rendering controls and performance profiling.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "rendering/index.html",
    "group": "Rendering Framework",
    "title": "Rendering Framework",
    "intro": "The three graphics libraries build on each other. Start with the lowest layer that solves the problem you have.",
    "sections": [
      [
        "graphics-libraries",
        "Graphics libraries"
      ],
      [
        "platform-integration",
        "Platform integration"
      ]
    ],
    "gaps": []
  },
  {
    "path": "rendering/ogfx.html",
    "group": "Rendering Framework",
    "title": "ogfx",
    "intro": "A low-level C++ graphics interface for rasterization, compute and ray tracing. Its Vulkan backend handles GPU resources, command recording and synchronization.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "rendering/orendergraph.html",
    "group": "Rendering Framework",
    "title": "orendergraph",
    "intro": "A render graph that orders GPU passes from the resources they read and write. It tracks resource lifetimes and inserts the barriers needed between passes.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "rendering/orenderer.html",
    "group": "Rendering Framework",
    "title": "orenderer",
    "intro": "A library for building rendering pipelines from reusable features. It coordinates frame execution and measures GPU time for each feature.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "rendering/modules.html",
    "group": "Graphics Plugins",
    "title": "Graphics Plugins",
    "intro": "Graphics plugins provide reusable scene components, materials and rendering operations. A graphics pipeline selects these capabilities and decides how their results form a frame.",
    "sections": [
      [
        "pipelines",
        "Pipelines"
      ],
      [
        "modules",
        "Modules"
      ]
    ],
    "gaps": []
  },
  {
    "path": "pbr/index.html",
    "group": "Graphics Plugins",
    "title": "PBR Pipeline",
    "intro": "Follow a frame from incoming light to a display-ready image. The pipeline chooses which environment illuminates the scene and which environment appears behind it.",
    "sections": [
      [
        "pipelines",
        "PBR frame"
      ],
      [
        "plugin-composition",
        "Plugin composition"
      ],
      [
        "environment-and-lighting",
        "Environment and lighting"
      ],
      [
        "visibility-and-surfaces",
        "Visibility and surfaces"
      ],
      [
        "air-and-display",
        "Air and display"
      ],
      [
        "features",
        "Follow a resource"
      ]
    ],
    "gaps": [
      [
        "shot-pipeline-sponza",
        "Render · Sponza · Complete PBR frame"
      ],
      [
        "shot-pipeline-atrium",
        "Video · From the arcade into sunlight"
      ],
      [
        "shot-pipeline-sky",
        "Render · Visible environment"
      ],
      [
        "shot-pipeline-reflection",
        "Render · Reflected environment"
      ]
    ],
    "trail": [
      "Pipelines"
    ],
    "owner": "Pipelines"
  },
  {
    "path": "pbr/environment.html",
    "group": "Graphics Plugins",
    "title": "Atmosphere",
    "intro": "A planet surrounded by a thin shell of air scatters sunlight into the camera. A single global configuration describes the air, while a directional light supplies the sun.",
    "sections": [
      [
        "settings",
        "Settings"
      ],
      [
        "sun-and-observer",
        "Sun and observer"
      ],
      [
        "density-and-color",
        "Density and color"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "environment-map-generation",
        "Environment map generation"
      ],
      [
        "the-path-through-the-atmosphere",
        "The path through the atmosphere"
      ],
      [
        "density-with-altitude",
        "Density with altitude"
      ],
      [
        "optical-depth",
        "Optical depth and transmission"
      ],
      [
        "view-transmittance",
        "How much light reaches the observer?"
      ],
      [
        "angular-scattering",
        "Rayleigh phase function"
      ],
      [
        "rayleigh-scattering",
        "Which part of the sky comes from molecules?"
      ],
      [
        "mie-phase",
        "Mie phase function"
      ],
      [
        "mie-scattering",
        "What concentrates light around the sun?"
      ],
      [
        "combining-the-two-light-paths",
        "Combining the two light paths"
      ],
      [
        "sampling-and-image-quality",
        "Sampling and image quality"
      ],
      [
        "shot-transmittance",
        "View Transmittance · Debug view"
      ],
      [
        "shot-rayleigh",
        "Rayleigh Scattering · Debug view"
      ],
      [
        "shot-mie",
        "Mie Scattering · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-atmosphere-overview",
        "Render · Bistro Exterior · Late sunlight"
      ],
      [
        "shot-atmosphere-setup",
        "Editor view · Sun and atmospheric integration"
      ],
      [
        "shot-height-low",
        "Render · Hₘ = 1.2 km · Look for haze confined close to the horizon."
      ],
      [
        "shot-height-high",
        "Render · Hₘ = 2.4 km · At 2.4 km the aerosol density now reaches 37%. Compare the vertical extent of the haze."
      ],
      [
        "shot-sun-high",
        "Render · Sun elevation 60° · A short solar path delivers a relatively neutral beam to the lower air."
      ],
      [
        "shot-sun-low",
        "Render · Sun elevation 5° · The longer solar path removes more blue. Compare the color near the horizon."
      ],
      [
        "shot-transmittance",
        "Debug view · View Transmittance"
      ],
      [
        "shot-blue-half",
        "Render · βᵣ blue · 0.5× · Keep red and green fixed. Inspect the sky 90° from the sun."
      ],
      [
        "shot-blue-full",
        "Render · βᵣ blue · 1× · Restore the default blue coefficient and compare the tint at the same angle."
      ],
      [
        "shot-rayleigh",
        "Debug view · Rayleigh Scattering"
      ],
      [
        "shot-phase-wide",
        "Render · g = 0.80 · Center the sun and compare the width of the luminous region."
      ],
      [
        "shot-phase-narrow",
        "Render · g = 0.97 · The default phase concentrates energy close to the solar direction. Inspect the falloff outside the peak."
      ],
      [
        "shot-mie",
        "Debug view · Mie Scattering"
      ],
      [
        "shot-view-12",
        "Render · 12 view · 6 sun · Use a low sun and inspect the gradient just above the horizon."
      ],
      [
        "shot-view-24",
        "Render · 24 view · 6 sun · Compare the same crop for changes in banding and brightness at twice the view sampling cost."
      ],
      [
        "shot-light-6",
        "Render · 24 view · 6 sun · Inspect the transition between sunlit air and the planet’s shadow."
      ],
      [
        "shot-light-12",
        "Render · 24 view · 12 sun · Doubling solar samples raises the maximum secondary count from 144 to 288. Compare the transition color."
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "pbr/ibl.html",
    "group": "Graphics Plugins",
    "title": "Image-Based Lighting",
    "intro": "A high dynamic range cubemap describes incoming light from every direction. Three independent calculations turn it into diffuse illumination and view-dependent reflections.",
    "sections": [
      [
        "settings",
        "Settings"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "diffuse-irradiance",
        "Diffuse irradiance"
      ],
      [
        "debug-irradiance",
        "Which side receives the most fill light?"
      ],
      [
        "specular-prefilter",
        "Specular prefilter"
      ],
      [
        "debug-prefilter",
        "How does roughness choose a reflection?"
      ],
      [
        "sample-footprint",
        "Choosing the source mip"
      ],
      [
        "brdf-lookup",
        "BRDF integration lookup"
      ],
      [
        "debug-brdf",
        "Where do scale and bias come from?"
      ],
      [
        "shot-ibl-diffuse-1",
        "Diffuse Irradiance · Debug view"
      ],
      [
        "shot-ibl-roughness-1",
        "Prefiltered Environment · Debug view"
      ],
      [
        "shot-ibl-lut-1",
        "BRDF Integration LUT · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-ibl-overview",
        "Render · Bistro Exterior · Same sky, different surfaces"
      ],
      [
        "shot-ibl-isolation-1",
        "Render · Diffuse intensity · 0. Inspect the shadowed side of a matte surface with specular intensity fixed at 1."
      ],
      [
        "shot-ibl-isolation-2",
        "Render · Diffuse intensity · 1. Compare the fill light on the same surface. Keep direct lighting fixed."
      ],
      [
        "shot-ibl-diffuse-1",
        "Debug view · Diffuse Irradiance · 16 diffuse samples. Look for uneven bands in the irradiance cubemap under a bright sky."
      ],
      [
        "shot-ibl-diffuse-2",
        "Debug view · Diffuse Irradiance · 256 diffuse samples. Check the same gradient and the transition across the horizon."
      ],
      [
        "shot-ibl-matte-sphere",
        "Debug view · Diffuse Irradiance"
      ],
      [
        "shot-ibl-roughness-1",
        "Debug view · Prefiltered Environment · Roughness · 0.10. Use the white metal sphere and locate a sharp, bright reflection."
      ],
      [
        "shot-ibl-roughness-2",
        "Debug view · Prefiltered Environment · Roughness · 0.75. Keep the view fixed and compare the width and peak brightness of that reflection."
      ],
      [
        "shot-ibl-specular-1",
        "Debug view · Prefiltered Environment · 16 specular samples. Inspect the filtered environment at roughness 0.45 near a small bright source."
      ],
      [
        "shot-ibl-specular-2",
        "Debug view · Prefiltered Environment · 128 specular samples. Compare the same region for residual streaks and isolated bright spots."
      ],
      [
        "shot-ibl-lut-1",
        "Debug view · BRDF Integration LUT · Scale · A. The smooth, face-on corner approaches white."
      ],
      [
        "shot-ibl-lut-2",
        "Debug view · BRDF Integration LUT · Bias · B. Compare the grazing edge with the face-on edge at low roughness."
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "pbr/skybox.html",
    "group": "Graphics Plugins",
    "title": "Skybox",
    "intro": "Move sideways and a nearby column slides across the horizon. Turn the camera and the horizon moves too. A skybox creates this sense of distance by sampling a cubemap using only the viewing direction.",
    "sections": [
      [
        "render-features",
        "Render features"
      ],
      [
        "skybox",
        "Skybox"
      ],
      [
        "view",
        "Removing camera translation"
      ],
      [
        "depth",
        "Keeping the foreground visible"
      ],
      [
        "radiance",
        "Sampling the visible sky"
      ],
      [
        "integration",
        "Using the module"
      ]
    ],
    "gaps": [
      [
        "shot-skybox-overview",
        "Render · Intel Sponza · An opening to the sky"
      ],
      [
        "shot-skybox-translation",
        "Video · Translate at a fixed height"
      ],
      [
        "shot-skybox-rotation",
        "Video · Rotate in place"
      ],
      [
        "shot-skybox-edge",
        "Render · Which pixels receive the sky?"
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "pbr/lights.html",
    "group": "Graphics Plugins",
    "title": "Lights",
    "intro": "Each light supplies a direction and incident radiance at a shading point. Distance and cone angle determine how much of a local source reaches that point.",
    "sections": [
      [
        "components",
        "Components"
      ],
      [
        "directional-light",
        "Directional Light"
      ],
      [
        "point-light",
        "Point Light"
      ],
      [
        "spot-light",
        "Spot Light"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "light-synchronization",
        "Light data synchronization"
      ],
      [
        "incident-light-and-visibility",
        "Incident light and visibility"
      ],
      [
        "shot-lights-spot-diffuse",
        "Direct Diffuse · Debug view"
      ],
      [
        "shot-lights-spot-injection",
        "Injected Scattering · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-lights-overview",
        "Render · Bistro Interior · Punctual lighting"
      ],
      [
        "shot-lights-sun",
        "Render · Directional · Sunlit courtyard"
      ],
      [
        "shot-lights-sun-selected",
        "Editor view · Directional Light · Selection draw"
      ],
      [
        "shot-lights-point",
        "Render · Point · Light across a table"
      ],
      [
        "shot-lights-point-selected",
        "Editor view · Point Light · Range sphere"
      ],
      [
        "shot-lights-spot",
        "Render · Spot · Pool of light"
      ],
      [
        "shot-lights-spot-selected",
        "Editor view · Spot Light · Cone and axis"
      ],
      [
        "shot-lights-cone-edit",
        "Video · Widen the outer cone"
      ],
      [
        "shot-lights-spot-diffuse",
        "Debug view · Direct Diffuse"
      ],
      [
        "shot-lights-spot-injection",
        "Debug view · Injected Scattering"
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "pbr/shadows.html",
    "group": "Graphics Plugins",
    "title": "Shadows",
    "intro": "A shadow map records the nearest visible depth from a light. Comparing a receiver with that depth estimates whether the light can reach it.",
    "sections": [
      [
        "components",
        "Components"
      ],
      [
        "shadow-caster",
        "Shadow Caster"
      ],
      [
        "directional-shadow",
        "Directional Shadow"
      ],
      [
        "cascade-selection",
        "Where does the next cascade take over?"
      ],
      [
        "point-shadow",
        "Point Shadow"
      ],
      [
        "shadow-map-depth",
        "Did the caster reach the depth map?"
      ],
      [
        "spot-shadow",
        "Spot Shadow"
      ],
      [
        "shadow-uv",
        "How does the receiver map into a tile?"
      ],
      [
        "shadow-fields",
        "Projection and sampling controls"
      ],
      [
        "settings",
        "Settings"
      ],
      [
        "atlas-configuration",
        "Atlas configuration"
      ],
      [
        "atlas-example",
        "How tiles fit on a page"
      ],
      [
        "light-atlas-footprint",
        "Where are the faces allocated?"
      ],
      [
        "shadow-lod",
        "Adaptive resolution and culling"
      ],
      [
        "comparison-filtering",
        "Comparison and filtering"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "shadow-map-generation",
        "Shadow map generation"
      ],
      [
        "cascade-fitting",
        "Cascade splits and overlap"
      ],
      [
        "shadow-data-synchronization",
        "Shadow data synchronization"
      ],
      [
        "further-reading",
        "Further reading"
      ],
      [
        "shot-cascades",
        "Cascade Selection · Debug view"
      ],
      [
        "shot-shadows-face",
        "Shadow Map Depth · Debug view"
      ],
      [
        "shot-shadows-spot-uv",
        "Shadow UV · Debug view"
      ],
      [
        "shot-shadows-footprint",
        "Light Atlas Footprint · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-shadows-overview",
        "Render · Sponza · Contact and distant shadows"
      ],
      [
        "shot-shadows-caster-absent",
        "Render · Without Shadow Caster"
      ],
      [
        "shot-shadows-caster-present",
        "Render · With Shadow Caster"
      ],
      [
        "shot-shadows-splits",
        "Editor view · Directional Shadow · Split distribution"
      ],
      [
        "shot-cascades",
        "Debug view · Cascade Selection"
      ],
      [
        "shot-shadows-brazier-010",
        "Render · Brazier · Near Plane 0.1"
      ],
      [
        "shot-shadows-brazier-002",
        "Render · Brazier · Near Plane 0.02"
      ],
      [
        "shot-shadows-face",
        "Debug view · Shadow Map Depth"
      ],
      [
        "shot-shadows-spot-setup",
        "Editor view · Spot Shadow · Projection setup"
      ],
      [
        "shot-shadows-spot-uv",
        "Debug view · Shadow UV"
      ],
      [
        "shot-shadows-footprint",
        "Debug view · Light Atlas Footprint"
      ],
      [
        "shot-shadows-lod-state",
        "Editor view · Adaptive resolution · Requested and allocated sizes"
      ]
    ],
    "trail": [
      "Modules",
      "Shadows"
    ],
    "owner": "Shadows"
  },
  {
    "path": "graphics/render-features/shadow-map-generation.html",
    "group": "Graphics Plugins",
    "title": "Shadow Map Generation",
    "intro": "A shared, paged shadow-map system for directional, point and spot lights. Cascaded projections, adaptive punctual-light resolution and incremental metadata synchronization control quality and storage.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "representation",
        "1. Shadow representation"
      ],
      [
        "directional",
        "2. Directional shadows"
      ],
      [
        "adaptive",
        "3. Adaptive punctual shadows"
      ],
      [
        "atlas",
        "4. Paged shadow atlas"
      ],
      [
        "shared-data",
        "5. Shared shadow data"
      ],
      [
        "resources",
        "6. GPU resources and cost"
      ],
      [
        "sampling",
        "7. Shadow sampling"
      ],
      [
        "results",
        "8. Results and validation"
      ],
      [
        "limitations",
        "9. Limitations and future work"
      ],
      [
        "references",
        "10. References"
      ],
      [
        "shot-shadows-split-view",
        "Cascade Selection · Debug view"
      ],
      [
        "pending-6",
        "Light Atlas Footprint · Debug view"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-selected-face",
        "Shadow Map Depth · Debug view"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-selected-uv",
        "Shadow UV · Debug view"
      ]
    ],
    "gaps": [
      [
        "pending-2",
        "Render · Sponza · Shadows from several lights"
      ],
      [
        "pending-3",
        "Render · One receiver under three sources"
      ],
      [
        "pending-4",
        "Render · No overlap"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-cascade-blend",
        "Render · 10% overlap"
      ],
      [
        "pending-9",
        "Video · Crossing a split · Lit"
      ],
      [
        "shot-shadows-split-view",
        "Video · Crossing a split · Cascade Selection"
      ],
      [
        "pending-5",
        "Editor view · Fixed resolution"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-lod-adaptive",
        "Editor view · Adaptive resolution"
      ],
      [
        "shot-shadows-lod",
        "Video · Resolution changes during motion"
      ],
      [
        "pending-6",
        "Debug view · Light Atlas Footprint"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-selected-face",
        "Debug view · Shadow Map Depth"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-selected-uv",
        "Debug view · Shadow UV"
      ],
      [
        "pending-7",
        "Render · Hard · Raised caster"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-filter-pcf",
        "Render · PCF · Raised caster"
      ],
      [
        "shot-graphics-render-features-shadow-map-generation-captures-filter-pcss",
        "Render · PCSS · Raised caster"
      ],
      [
        "pending-8",
        "Chart · Shadow generation cost and atlas occupancy"
      ]
    ],
    "trail": [
      "Modules",
      "Shadows"
    ],
    "owner": "Shadows"
  },
  {
    "path": "graphics/foundations/shadow-mapping.html",
    "group": "Graphics Plugins",
    "title": "Shadow mapping",
    "intro": "Depth-based visibility, light projections and filtering.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "depth-comparison",
        "1. Depth comparison"
      ],
      [
        "light-projections",
        "2. Light projections"
      ],
      [
        "filtering",
        "3. Bias and filtering"
      ],
      [
        "references",
        "4. References"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Shadows"
    ],
    "owner": "Shadows"
  },
  {
    "path": "graphics/foundations/cascaded-shadow-maps.html",
    "group": "Graphics Plugins",
    "title": "Cascaded shadow maps",
    "intro": "Frustum splits, overlap, resolution distribution and stable orthographic projection fitting.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "splits",
        "1. Frustum partitioning"
      ],
      [
        "stability",
        "2. Stable projection fitting"
      ],
      [
        "references",
        "3. References"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Shadows"
    ],
    "owner": "Shadows"
  },
  {
    "path": "graphics/foundations/projected-light-bounds.html",
    "group": "Graphics Plugins",
    "title": "Projected light bounds",
    "intro": "Conservative screen-space estimates for punctual-light influence volumes.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "volumes",
        "1. Conservative light volumes"
      ],
      [
        "clipping",
        "2. Depth clipping"
      ],
      [
        "extent",
        "3. Equivalent square extent"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Shadows"
    ],
    "owner": "Shadows"
  },
  {
    "path": "pbr/opaque-material.html",
    "group": "Graphics Plugins",
    "title": "Opaque Material",
    "intro": "A leaf can have a rectangular mesh and a detailed silhouette. The Opaque material controls which parts contribute color, depth and shadow.",
    "sections": [
      [
        "opaque",
        "One color, two silhouettes"
      ],
      [
        "color-factor",
        "Color Factor"
      ],
      [
        "base-color-texture",
        "Base Color Texture"
      ],
      [
        "alpha-mask",
        "Alpha Mask"
      ],
      [
        "alpha-cutoff",
        "Alpha Cutoff"
      ],
      [
        "shot-materials-color-factor-white-base-color",
        "Base Color · Debug view"
      ],
      [
        "shot-opaque-material-cutout-depth",
        "Shadow Map Depth · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-opaque-material-overview",
        "Render · San Miguel · Cutout foliage"
      ],
      [
        "shot-opaque",
        "Material preview · Opaque · Controlled cutout preview"
      ],
      [
        "shot-materials-color-factor-white-preview",
        "Material preview · Color Factor · White · Preview"
      ],
      [
        "shot-materials-color-factor-white-lit",
        "Render · Color Factor · White · In scene"
      ],
      [
        "shot-materials-color-factor-white-base-color",
        "Debug view · Base Color · White"
      ],
      [
        "shot-materials-color-factor-warm-preview",
        "Material preview · Color Factor · Warm · Preview"
      ],
      [
        "shot-materials-color-factor-warm-lit",
        "Render · Color Factor · Warm · In scene"
      ],
      [
        "shot-materials-color-factor-warm-base-color",
        "Debug view · Base Color · Warm"
      ],
      [
        "shot-materials-color-factor-gray-preview",
        "Material preview · Color Factor · Half RGB · Preview"
      ],
      [
        "shot-materials-color-factor-gray-lit",
        "Render · Color Factor · Half RGB · In scene"
      ],
      [
        "shot-materials-color-factor-gray-base-color",
        "Debug view · Base Color · Half RGB"
      ],
      [
        "shot-materials-base-color-texture-none-preview",
        "Material preview · Base Color Texture · None · Preview"
      ],
      [
        "shot-materials-base-color-texture-none-lit",
        "Render · Base Color Texture · None · In scene"
      ],
      [
        "shot-materials-base-color-texture-none-base-color",
        "Debug view · Base Color · None"
      ],
      [
        "shot-materials-base-color-texture-pattern-preview",
        "Material preview · Base Color Texture · Color chart · Preview"
      ],
      [
        "shot-materials-base-color-texture-pattern-lit",
        "Render · Base Color Texture · Color chart · In scene"
      ],
      [
        "shot-materials-base-color-texture-pattern-base-color",
        "Debug view · Base Color · Color chart"
      ],
      [
        "shot-materials-alpha-mask-off-preview",
        "Material preview · Alpha Mask · Off · Preview"
      ],
      [
        "shot-materials-alpha-mask-off-lit",
        "Render · Alpha Mask · Off · In scene"
      ],
      [
        "shot-materials-alpha-mask-on-preview",
        "Material preview · Alpha Mask · On · Preview"
      ],
      [
        "shot-materials-alpha-mask-on-lit",
        "Render · Alpha Mask · On · In scene"
      ],
      [
        "shot-materials-alpha-cutoff-20-preview",
        "Material preview · Alpha Cutoff · 20% · Preview"
      ],
      [
        "shot-materials-alpha-cutoff-20-lit",
        "Render · Alpha Cutoff · 20% · In scene"
      ],
      [
        "shot-materials-alpha-cutoff-50-preview",
        "Material preview · Alpha Cutoff · 50% · Preview"
      ],
      [
        "shot-materials-alpha-cutoff-50-lit",
        "Render · Alpha Cutoff · 50% · In scene"
      ],
      [
        "shot-materials-alpha-cutoff-80-preview",
        "Material preview · Alpha Cutoff · 80% · Preview"
      ],
      [
        "shot-materials-alpha-cutoff-80-lit",
        "Render · Alpha Cutoff · 80% · In scene"
      ],
      [
        "shot-opaque-material-cutout-depth",
        "Debug view · Shadow Map Depth"
      ],
      [
        "shot-opaque-material-cutout-shadow",
        "Render · Shadow on the receiver"
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "pbr/opaque.html",
    "group": "Graphics Plugins",
    "title": "PBR Surfaces",
    "intro": "Surface shading combines the material response with direct light, incoming environment light and emission. Two material layers separate visible coverage from the optical response.",
    "sections": [
      [
        "components",
        "Components"
      ],
      [
        "pbr-opaque-renderable",
        "PBR Opaque Renderable"
      ],
      [
        "materials",
        "Materials"
      ],
      [
        "opaque",
        "Opaque"
      ],
      [
        "pbr-opaque",
        "PBR Opaque"
      ],
      [
        "settings",
        "Settings"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "material-channels",
        "Opaque surface shading"
      ],
      [
        "specular-anti-aliasing",
        "Specular anti-aliasing"
      ],
      [
        "surface-check",
        "Tracing a flickering highlight"
      ],
      [
        "direct-and-indirect-light",
        "Direct and indirect light"
      ],
      [
        "surface-brdf",
        "Which part of the reflection changes?"
      ],
      [
        "surface-lighting",
        "Which source lights the surface?"
      ],
      [
        "pipelines",
        "Editor previews"
      ],
      [
        "material-and-prefab-previews",
        "Material and prefab previews"
      ],
      [
        "shot-surfaces-variance",
        "Normal Map Variance · Debug view"
      ],
      [
        "shot-surfaces-delta",
        "Specular AA Delta · Debug view"
      ],
      [
        "shot-surfaces-fresnel-direct",
        "Direct Fresnel · Debug view"
      ],
      [
        "shot-surfaces-fresnel-sky",
        "Environment Fresnel · Debug view"
      ],
      [
        "shot-surfaces-ggx",
        "GGX Distribution · Debug view"
      ],
      [
        "shot-surfaces-smith",
        "Smith Geometry · Debug view"
      ],
      [
        "shot-surfaces-direct-diffuse",
        "Direct Diffuse · Debug view"
      ],
      [
        "shot-surfaces-direct-specular",
        "Direct Specular · Debug view"
      ],
      [
        "shot-surfaces-indirect-diffuse",
        "Indirect Diffuse · Debug view"
      ],
      [
        "shot-surfaces-indirect-specular",
        "Indirect Specular · Debug view"
      ],
      [
        "shot-surfaces-visibility",
        "Shadow Visibility · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-surfaces-overview",
        "Render · Sponza · Light on metal and stone"
      ],
      [
        "shot-surfaces-renderable",
        "Editor view · Selected PBR Opaque Renderable"
      ],
      [
        "shot-surfaces-renderable-lit",
        "Render · Assigned material in context"
      ],
      [
        "shot-surfaces-variance",
        "Debug view · Normal Map Variance"
      ],
      [
        "shot-surfaces-delta",
        "Debug view · Specular AA Delta"
      ],
      [
        "shot-surfaces-aa-off",
        "Video · Specular anti-aliasing off"
      ],
      [
        "shot-surfaces-aa-on",
        "Video · Specular anti-aliasing on"
      ],
      [
        "shot-surfaces-fresnel-direct",
        "Debug view · Direct Fresnel"
      ],
      [
        "shot-surfaces-fresnel-sky",
        "Debug view · Environment Fresnel"
      ],
      [
        "shot-surfaces-ggx",
        "Debug view · GGX Distribution"
      ],
      [
        "shot-surfaces-smith",
        "Debug view · Smith Geometry"
      ],
      [
        "shot-surfaces-direct-diffuse",
        "Debug view · Direct Diffuse"
      ],
      [
        "shot-surfaces-direct-specular",
        "Debug view · Direct Specular"
      ],
      [
        "shot-surfaces-indirect-diffuse",
        "Debug view · Indirect Diffuse"
      ],
      [
        "shot-surfaces-indirect-specular",
        "Debug view · Indirect Specular"
      ],
      [
        "shot-surfaces-visibility",
        "Debug view · Shadow Visibility"
      ],
      [
        "shot-surfaces-preview-rig",
        "Editor view · Material and prefab previews"
      ]
    ],
    "trail": [
      "Modules",
      "PBR Surfaces"
    ],
    "owner": "PBR Surfaces"
  },
  {
    "path": "pbr/pbr-opaque.html",
    "group": "Graphics Plugins",
    "title": "PBR Opaque",
    "intro": "A metallic-roughness material combines an Opaque base with surface response, normal detail and emission.",
    "sections": [
      [
        "opaque-material",
        "Opaque Material"
      ],
      [
        "metallic",
        "Metallic"
      ],
      [
        "roughness",
        "Roughness"
      ],
      [
        "metallic-roughness-texture",
        "Metallic Roughness Texture"
      ],
      [
        "normal-scale",
        "Normal Scale"
      ],
      [
        "normal-texture",
        "Normal Texture"
      ],
      [
        "occlusion-strength",
        "Occlusion Strength"
      ],
      [
        "occlusion-texture",
        "Occlusion Texture"
      ],
      [
        "emissive-factor",
        "Emissive Factor"
      ],
      [
        "emissive-texture",
        "Emissive Texture"
      ],
      [
        "shot-materials-opaque-material-stone-base-color",
        "Base Color · Debug view"
      ],
      [
        "shot-materials-metallic-0-metalness",
        "Metalness · Debug view"
      ],
      [
        "shot-materials-roughness-10-authored-roughness",
        "Authored Roughness · Debug view"
      ],
      [
        "shot-materials-roughness-10-effective-roughness",
        "Effective Roughness · Debug view"
      ],
      [
        "shot-materials-normal-scale-0-world-normal",
        "World Normal · Debug view"
      ],
      [
        "shot-materials-emissive-factor-0-emissive",
        "Emissive · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-pbr-opaque",
        "Material preview · PBR Opaque · Reference sphere"
      ],
      [
        "shot-materials-opaque-material-stone-preview",
        "Material preview · Opaque Material · Gray · Preview"
      ],
      [
        "shot-materials-opaque-material-stone-lit",
        "Render · Opaque Material · Gray · In scene"
      ],
      [
        "shot-materials-opaque-material-stone-base-color",
        "Debug view · Base Color · Gray"
      ],
      [
        "shot-materials-opaque-material-clay-preview",
        "Material preview · Opaque Material · Clay · Preview"
      ],
      [
        "shot-materials-opaque-material-clay-lit",
        "Render · Opaque Material · Clay · In scene"
      ],
      [
        "shot-materials-opaque-material-clay-base-color",
        "Debug view · Base Color · Clay"
      ],
      [
        "shot-materials-metallic-0-preview",
        "Material preview · Metallic · 0% · Preview"
      ],
      [
        "shot-materials-metallic-0-lit",
        "Render · Metallic · 0% · In scene"
      ],
      [
        "shot-materials-metallic-0-metalness",
        "Debug view · Metalness · 0%"
      ],
      [
        "shot-materials-metallic-50-preview",
        "Material preview · Metallic · 50% · Preview"
      ],
      [
        "shot-materials-metallic-50-lit",
        "Render · Metallic · 50% · In scene"
      ],
      [
        "shot-materials-metallic-50-metalness",
        "Debug view · Metalness · 50%"
      ],
      [
        "shot-materials-metallic-100-preview",
        "Material preview · Metallic · 100% · Preview"
      ],
      [
        "shot-materials-metallic-100-lit",
        "Render · Metallic · 100% · In scene"
      ],
      [
        "shot-materials-metallic-100-metalness",
        "Debug view · Metalness · 100%"
      ],
      [
        "shot-materials-roughness-10-preview",
        "Material preview · Roughness · 10% · Preview"
      ],
      [
        "shot-materials-roughness-10-lit",
        "Render · Roughness · 10% · In scene"
      ],
      [
        "shot-materials-roughness-10-authored-roughness",
        "Debug view · Authored Roughness · 10%"
      ],
      [
        "shot-materials-roughness-10-effective-roughness",
        "Debug view · Effective Roughness · 10%"
      ],
      [
        "shot-materials-roughness-40-preview",
        "Material preview · Roughness · 40% · Preview"
      ],
      [
        "shot-materials-roughness-40-lit",
        "Render · Roughness · 40% · In scene"
      ],
      [
        "shot-materials-roughness-40-authored-roughness",
        "Debug view · Authored Roughness · 40%"
      ],
      [
        "shot-materials-roughness-40-effective-roughness",
        "Debug view · Effective Roughness · 40%"
      ],
      [
        "shot-materials-roughness-80-preview",
        "Material preview · Roughness · 80% · Preview"
      ],
      [
        "shot-materials-roughness-80-lit",
        "Render · Roughness · 80% · In scene"
      ],
      [
        "shot-materials-roughness-80-authored-roughness",
        "Debug view · Authored Roughness · 80%"
      ],
      [
        "shot-materials-roughness-80-effective-roughness",
        "Debug view · Effective Roughness · 80%"
      ],
      [
        "shot-materials-roughness-100-preview",
        "Material preview · Roughness · 100% · Preview"
      ],
      [
        "shot-materials-roughness-100-lit",
        "Render · Roughness · 100% · In scene"
      ],
      [
        "shot-materials-roughness-100-authored-roughness",
        "Debug view · Authored Roughness · 100%"
      ],
      [
        "shot-materials-roughness-100-effective-roughness",
        "Debug view · Effective Roughness · 100%"
      ],
      [
        "shot-materials-metallic-roughness-texture-none-preview",
        "Material preview · Metallic Roughness Texture · None · Preview"
      ],
      [
        "shot-materials-metallic-roughness-texture-none-lit",
        "Render · Metallic Roughness Texture · None · In scene"
      ],
      [
        "shot-materials-metallic-roughness-texture-none-authored-roughness",
        "Debug view · Authored Roughness · None"
      ],
      [
        "shot-materials-metallic-roughness-texture-none-metalness",
        "Debug view · Metalness · None"
      ],
      [
        "shot-materials-metallic-roughness-texture-green-preview",
        "Material preview · Metallic Roughness Texture · Green ramp · Preview"
      ],
      [
        "shot-materials-metallic-roughness-texture-green-lit",
        "Render · Metallic Roughness Texture · Green ramp · In scene"
      ],
      [
        "shot-materials-metallic-roughness-texture-green-authored-roughness",
        "Debug view · Authored Roughness · Green ramp"
      ],
      [
        "shot-materials-metallic-roughness-texture-green-metalness",
        "Debug view · Metalness · Green ramp"
      ],
      [
        "shot-materials-metallic-roughness-texture-blue-preview",
        "Material preview · Metallic Roughness Texture · Blue ramp · Preview"
      ],
      [
        "shot-materials-metallic-roughness-texture-blue-lit",
        "Render · Metallic Roughness Texture · Blue ramp · In scene"
      ],
      [
        "shot-materials-metallic-roughness-texture-blue-authored-roughness",
        "Debug view · Authored Roughness · Blue ramp"
      ],
      [
        "shot-materials-metallic-roughness-texture-blue-metalness",
        "Debug view · Metalness · Blue ramp"
      ],
      [
        "shot-materials-normal-scale-0-preview",
        "Material preview · Normal Scale · 0 · Preview"
      ],
      [
        "shot-materials-normal-scale-0-lit",
        "Render · Normal Scale · 0 · In scene"
      ],
      [
        "shot-materials-normal-scale-0-world-normal",
        "Debug view · World Normal · 0"
      ],
      [
        "shot-materials-normal-scale-1-preview",
        "Material preview · Normal Scale · 1 · Preview"
      ],
      [
        "shot-materials-normal-scale-1-lit",
        "Render · Normal Scale · 1 · In scene"
      ],
      [
        "shot-materials-normal-scale-1-world-normal",
        "Debug view · World Normal · 1"
      ],
      [
        "shot-materials-normal-scale-2-preview",
        "Material preview · Normal Scale · 2 · Preview"
      ],
      [
        "shot-materials-normal-scale-2-lit",
        "Render · Normal Scale · 2 · In scene"
      ],
      [
        "shot-materials-normal-scale-2-world-normal",
        "Debug view · World Normal · 2"
      ],
      [
        "shot-materials-normal-texture-none-preview",
        "Material preview · Normal Texture · None · Preview"
      ],
      [
        "shot-materials-normal-texture-none-lit",
        "Render · Normal Texture · None · In scene"
      ],
      [
        "shot-materials-normal-texture-none-world-normal",
        "Debug view · World Normal · None"
      ],
      [
        "shot-materials-normal-texture-flat-preview",
        "Material preview · Normal Texture · Flat · Preview"
      ],
      [
        "shot-materials-normal-texture-flat-lit",
        "Render · Normal Texture · Flat · In scene"
      ],
      [
        "shot-materials-normal-texture-flat-world-normal",
        "Debug view · World Normal · Flat"
      ],
      [
        "shot-materials-normal-texture-grooves-preview",
        "Material preview · Normal Texture · Grooves · Preview"
      ],
      [
        "shot-materials-normal-texture-grooves-lit",
        "Render · Normal Texture · Grooves · In scene"
      ],
      [
        "shot-materials-normal-texture-grooves-world-normal",
        "Debug view · World Normal · Grooves"
      ],
      [
        "shot-materials-occlusion-strength-zero-preview",
        "Material preview · Occlusion Strength · 0% · Preview"
      ],
      [
        "shot-materials-occlusion-strength-zero-lit",
        "Render · Occlusion Strength · 0% · In scene"
      ],
      [
        "shot-materials-occlusion-strength-full-preview",
        "Material preview · Occlusion Strength · 100% · Preview"
      ],
      [
        "shot-materials-occlusion-strength-full-lit",
        "Render · Occlusion Strength · 100% · In scene"
      ],
      [
        "shot-materials-occlusion-texture-none-preview",
        "Material preview · Occlusion Texture · None · Preview"
      ],
      [
        "shot-materials-occlusion-texture-none-lit",
        "Render · Occlusion Texture · None · In scene"
      ],
      [
        "shot-materials-occlusion-texture-assigned-preview",
        "Material preview · Occlusion Texture · Assigned · Preview"
      ],
      [
        "shot-materials-occlusion-texture-assigned-lit",
        "Render · Occlusion Texture · Assigned · In scene"
      ],
      [
        "shot-materials-emissive-factor-0-preview",
        "Material preview · Emissive Factor · RGB × 0 · Preview"
      ],
      [
        "shot-materials-emissive-factor-0-lit",
        "Render · Emissive Factor · RGB × 0 · In scene"
      ],
      [
        "shot-materials-emissive-factor-0-emissive",
        "Debug view · Emissive · RGB × 0"
      ],
      [
        "shot-materials-emissive-factor-1-preview",
        "Material preview · Emissive Factor · RGB × 1 · Preview"
      ],
      [
        "shot-materials-emissive-factor-1-lit",
        "Render · Emissive Factor · RGB × 1 · In scene"
      ],
      [
        "shot-materials-emissive-factor-1-emissive",
        "Debug view · Emissive · RGB × 1"
      ],
      [
        "shot-materials-emissive-factor-4-preview",
        "Material preview · Emissive Factor · RGB × 4 · Preview"
      ],
      [
        "shot-materials-emissive-factor-4-lit",
        "Render · Emissive Factor · RGB × 4 · In scene"
      ],
      [
        "shot-materials-emissive-factor-4-emissive",
        "Debug view · Emissive · RGB × 4"
      ],
      [
        "shot-materials-emissive-texture-none-preview",
        "Material preview · Emissive Texture · None · Preview"
      ],
      [
        "shot-materials-emissive-texture-none-lit",
        "Render · Emissive Texture · None · In scene"
      ],
      [
        "shot-materials-emissive-texture-none-emissive",
        "Debug view · Emissive · None"
      ],
      [
        "shot-materials-emissive-texture-pattern-preview",
        "Material preview · Emissive Texture · Pattern · Preview"
      ],
      [
        "shot-materials-emissive-texture-pattern-lit",
        "Render · Emissive Texture · Pattern · In scene"
      ],
      [
        "shot-materials-emissive-texture-pattern-emissive",
        "Debug view · Emissive · Pattern"
      ]
    ],
    "trail": [
      "Modules",
      "PBR Surfaces"
    ],
    "owner": "PBR Surfaces"
  },
  {
    "path": "pbr/fog.html",
    "group": "Graphics Plugins",
    "title": "Volumetric Fog",
    "intro": "A camera-aligned grid divides the air into small volumes called froxels. Each stores the light scattered toward the camera and the rate at which light is removed.",
    "sections": [
      [
        "medium-and-sampling",
        "Medium and sampling"
      ],
      [
        "distance-example",
        "Light over distance"
      ],
      [
        "settings",
        "Settings"
      ],
      [
        "grid",
        "Froxel grid"
      ],
      [
        "optical-properties",
        "Optical properties and lighting"
      ],
      [
        "extinction",
        "Where is the medium dense?"
      ],
      [
        "reconstruction-settings",
        "Sampling and reconstruction"
      ],
      [
        "render-features",
        "Render features"
      ],
      [
        "volumetric-fog",
        "Volumetric Fog"
      ],
      [
        "light-injection",
        "Light injection"
      ],
      [
        "injected-scattering",
        "Which cells received light?"
      ],
      [
        "temporal-reconstruction",
        "Temporal reconstruction"
      ],
      [
        "temporal-scattering",
        "What survived from the previous frame?"
      ],
      [
        "temporal-difference",
        "Where did history change the result?"
      ],
      [
        "spatial-filtering-and-integration",
        "Spatial filtering and integration"
      ],
      [
        "spatially-filtered-scattering",
        "Did the filter widen the beam?"
      ],
      [
        "integrated-scattering",
        "How much light accumulated?"
      ],
      [
        "depth-composition",
        "Depth composition"
      ],
      [
        "transmittance",
        "How much of the background survives?"
      ],
      [
        "further-reading",
        "Further reading"
      ],
      [
        "shot-fog-height",
        "Extinction · Debug view"
      ],
      [
        "shot-fog-injected",
        "Injected Scattering · Debug view"
      ],
      [
        "shot-fog-temporal",
        "Temporal Scattering · Debug view"
      ],
      [
        "shot-fog-difference",
        "Temporal Difference · Debug view"
      ],
      [
        "shot-fog-filtered",
        "Spatially Filtered Scattering · Debug view"
      ],
      [
        "shot-fog-integrated",
        "Integrated Scattering · Debug view"
      ],
      [
        "shot-fog-transmittance",
        "Transmittance · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-fog-overview",
        "Render · Sponza · Light through an arch"
      ],
      [
        "shot-fog-clear",
        "Render · Fog disabled"
      ],
      [
        "shot-fog-medium",
        "Render · Homogeneous fog · Extinction 0.02"
      ],
      [
        "shot-fog-height",
        "Debug view · Extinction"
      ],
      [
        "shot-fog-injected",
        "Debug view · Injected Scattering"
      ],
      [
        "shot-fog-temporal",
        "Debug view · Temporal Scattering"
      ],
      [
        "shot-fog-difference",
        "Debug view · Temporal Difference"
      ],
      [
        "shot-fog-filtered",
        "Debug view · Spatially Filtered Scattering"
      ],
      [
        "shot-fog-integrated",
        "Debug view · Integrated Scattering"
      ],
      [
        "shot-fog-transmittance",
        "Debug view · Transmittance"
      ],
      [
        "shot-fog-walk",
        "Video · Crossing a shaft of sunlight"
      ]
    ],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/render-features/volumetric-fog.html",
    "group": "Graphics Plugins",
    "title": "Fog integration and reconstruction",
    "intro": "Volumetric fog simulates light scattering and extinction throughout the camera frustum. Directional, point and spot lights illuminate a height-dependent medium, producing shadowed light shafts and localized beams.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "1-participating-media",
        "1. Participating Media"
      ],
      [
        "single-scattering",
        "Single scattering"
      ],
      [
        "2-froxel-representation",
        "2. Froxel Representation"
      ],
      [
        "camera-aligned-volume",
        "Camera-aligned volume"
      ],
      [
        "3-rendering-pipeline",
        "3. Rendering Pipeline"
      ],
      [
        "31-injection",
        "3.1 Injection"
      ],
      [
        "32-temporal-reconstruction",
        "3.2 Temporal reconstruction"
      ],
      [
        "32-integration",
        "3.3 Integration"
      ],
      [
        "33-composition",
        "3.4 Composition"
      ],
      [
        "4-sampling-and-reconstruction",
        "4. Sampling and Reconstruction"
      ],
      [
        "41-spatiotemporal-sampling",
        "4.1 Spatiotemporal sampling"
      ],
      [
        "42-temporal-reprojection",
        "4.2 Temporal reprojection"
      ],
      [
        "43-variance-clipping",
        "4.3 Variance clipping"
      ],
      [
        "43-spatial-filtering",
        "4.4 Spatial filtering"
      ],
      [
        "5-punctual-light-filtering",
        "5. Punctual Light Filtering"
      ],
      [
        "51-near-source-attenuation",
        "5.1 Near-source attenuation"
      ],
      [
        "sampling-footprint",
        "Sampling footprint"
      ],
      [
        "52-narrow-spotlight-cones",
        "5.2 Narrow spotlight cones"
      ],
      [
        "spherical-footprint",
        "Spherical footprint"
      ],
      [
        "gausslegendre-quadrature",
        "Gauss–Legendre quadrature"
      ],
      [
        "adaptive-filtering",
        "Adaptive filtering"
      ],
      [
        "6-gpu-resources-and-cost",
        "6. GPU Resources and Cost"
      ],
      [
        "volume-storage",
        "Volume storage"
      ],
      [
        "execution-cost",
        "Execution cost"
      ],
      [
        "history-lifetime",
        "History lifetime"
      ],
      [
        "7-results",
        "7. Results"
      ],
      [
        "development-observations",
        "Development observations"
      ],
      [
        "performance-measurements",
        "Performance measurements"
      ],
      [
        "8-limitations-and-future-work",
        "8. Limitations and Future Work"
      ],
      [
        "light-transport",
        "Light transport"
      ],
      [
        "spatial-reconstruction",
        "Spatial reconstruction"
      ],
      [
        "temporal-reconstruction",
        "Temporal reconstruction"
      ],
      [
        "punctual-light-approximations",
        "Punctual light approximations"
      ],
      [
        "performance",
        "Performance"
      ],
      [
        "9-references",
        "9. References"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-extinction",
        "Extinction · Debug view"
      ],
      [
        "pending-7",
        "Injected Scattering · Debug view"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-history",
        "Temporal Scattering · Debug view"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-temporal-difference",
        "Temporal Difference · Debug view"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-spatial",
        "Spatially Filtered Scattering · Debug view"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-integrated",
        "Integrated Scattering · Debug view"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-transmittance",
        "Transmittance · Debug view"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Render · Fog between the camera and the surface"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-extinction",
        "Debug view · Extinction"
      ],
      [
        "pending-7",
        "Debug view · Injected Scattering"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-history",
        "Debug view · Temporal Scattering"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-temporal-difference",
        "Debug view · Temporal Difference"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-spatial",
        "Debug view · Spatially Filtered Scattering"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-integrated",
        "Debug view · Integrated Scattering"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-transmittance",
        "Debug view · Transmittance"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-composite",
        "Render · Fogged scene"
      ],
      [
        "pending-2",
        "Render · Original R3 · Reference"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-sampling-stratified",
        "Render · Stratified R3"
      ],
      [
        "pending-3",
        "Render · Variance clipping off"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-history-clipped",
        "Render · Variance clipping on"
      ],
      [
        "pending-8",
        "Video · Moving spotlight · Clipping off"
      ],
      [
        "shot-fog-clip-on",
        "Video · Moving spotlight · Clipping on"
      ],
      [
        "pending-4",
        "Render · Off"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-filter-xyz",
        "Render · XYZ"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-filter-xy",
        "Render · XY only"
      ],
      [
        "pending-5",
        "Render · Point light · Scale 0"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-0",
        "Render · Spot light · Scale 0"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-point-1",
        "Render · Point light · Scale 0.5"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-1",
        "Render · Spot light · Scale 0.5"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-point-2",
        "Render · Point light · Scale 1"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-2",
        "Render · Spot light · Scale 1"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-point-3",
        "Render · Point light · Scale 1.5"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-attenuation-spot-3",
        "Render · Spot light · Scale 1.5"
      ],
      [
        "pending-6",
        "Render · Narrow · Cone Filter Scale 0"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-cone-0-1",
        "Render · Narrow · Cone Filter Scale 1"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-cone-1-0",
        "Render · Wide · Cone Filter Scale 0"
      ],
      [
        "shot-graphics-render-features-volumetric-fog-captures-cone-1-1",
        "Render · Wide · Cone Filter Scale 1"
      ]
    ],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/participating-media.html",
    "group": "Graphics Plugins",
    "title": "Participating media",
    "intro": "Optical coefficients, height density, transmittance and scattering.",
    "sections": [
      [
        "optical-coefficients",
        "Optical coefficients"
      ],
      [
        "height-dependent-density",
        "Height-dependent density"
      ],
      [
        "transmittance",
        "Transmittance"
      ],
      [
        "scattering-phase-function",
        "Scattering phase function"
      ],
      [
        "single-scattering",
        "Single scattering"
      ],
      [
        "references",
        "References"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/froxel-grids.html",
    "group": "Graphics Plugins",
    "title": "Froxel grids",
    "intro": "Camera-aligned volume geometry and nonuniform depth slicing.",
    "sections": [
      [
        "camera-aligned-volume",
        "Camera-aligned volume"
      ],
      [
        "camera-space-depth-and-ray-length",
        "Camera-space depth and ray length"
      ],
      [
        "depth-distribution",
        "Depth distribution"
      ],
      [
        "references",
        "References"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/punctual-light-filtering.html",
    "group": "Graphics Plugins",
    "title": "Punctual light filtering",
    "intro": "Footprint-aware distance regularization and spotlight angular coverage.",
    "sections": [
      [
        "51-near-source-attenuation",
        "Near-source attenuation"
      ],
      [
        "sampling-footprint",
        "Sampling footprint"
      ],
      [
        "52-narrow-spotlight-cones",
        "Narrow spotlight cones"
      ],
      [
        "spherical-footprint",
        "Spherical footprint"
      ],
      [
        "cross-section-geometry",
        "Cross-section geometry"
      ],
      [
        "integrating-angular-falloff",
        "Integrating angular falloff"
      ],
      [
        "gausslegendre-quadrature",
        "Gauss–Legendre quadrature"
      ],
      [
        "worked-cone-example",
        "Worked example: six circle intersections"
      ],
      [
        "adaptive-filtering",
        "Adaptive filtering"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/spatial-filtering.html",
    "group": "Graphics Plugins",
    "title": "3D spatial filtering",
    "intro": "Separable binomial kernels and trilinear evaluation.",
    "sections": [
      [
        "hardware-filtering",
        "Hardware filtering"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/temporal-accumulation.html",
    "group": "Graphics Plugins",
    "title": "Temporal accumulation",
    "intro": "Exponential history weights, responsiveness and effective sample count.",
    "sections": [],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/history-rectification.html",
    "group": "Graphics Plugins",
    "title": "History rectification",
    "intro": "Current-frame neighborhood statistics constrain stale temporal estimates without changing the configured accumulation weight.",
    "sections": [
      [
        "why",
        "Why constrain history?"
      ],
      [
        "statistics",
        "Neighborhood statistics"
      ],
      [
        "uncertainty",
        "Minimum uncertainty"
      ],
      [
        "bounds",
        "Variance clipping"
      ],
      [
        "response",
        "Temporal response"
      ],
      [
        "limitations",
        "Limitations"
      ]
    ],
    "gaps": [],
    "trail": [
      "Modules",
      "Volumetric Fog"
    ],
    "owner": "Volumetric Fog"
  },
  {
    "path": "pbr/output.html",
    "group": "Graphics Plugins",
    "title": "Tone Mapping",
    "intro": "The display stage measures scene brightness, adapts the exposure and maps linear radiance into the limited range of the output image.",
    "sections": [
      [
        "render-features",
        "Render features"
      ],
      [
        "auto-exposure",
        "Auto Exposure"
      ],
      [
        "exposure-limits",
        "Can the meter reach middle gray?"
      ],
      [
        "tone-mapping",
        "Tone mapping"
      ],
      [
        "compare-highlights",
        "Compare highlights"
      ],
      [
        "before-after-aces",
        "What happened to the bright window?"
      ],
      [
        "output-transfer",
        "Output transfer"
      ],
      [
        "output-clipping",
        "Which channels reached a display limit?"
      ],
      [
        "inspector",
        "Inspector"
      ],
      [
        "shot-display-limits",
        "Exposure Limits · Debug view"
      ],
      [
        "shot-display-aces",
        "Before / After ACES · Debug view"
      ],
      [
        "shot-display-clipped",
        "Output Clipping · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-display-overview",
        "Render · Bistro Interior · Window and shadow detail"
      ],
      [
        "shot-display-limits",
        "Debug view · Exposure Limits"
      ],
      [
        "shot-display-aces",
        "Debug view · Before / After ACES"
      ],
      [
        "shot-display-clipped",
        "Debug view · Output Clipping"
      ],
      [
        "shot-display-minus-one",
        "Render · −1 EV compensation"
      ],
      [
        "shot-display-zero",
        "Render · 0 EV compensation"
      ],
      [
        "shot-display-plus-one",
        "Render · +1 EV compensation"
      ]
    ],
    "trail": [
      "Modules",
      "Tone Mapping"
    ],
    "owner": "Tone Mapping"
  },
  {
    "path": "pbr/exposure.html",
    "group": "Graphics Plugins",
    "title": "Automatic exposure",
    "intro": "A logarithmic meter treats a doubling of luminance as one stop, whether it occurs in a dim room or in direct sunlight.",
    "sections": [
      [
        "meter-the-image",
        "Meter the image"
      ],
      [
        "compute-the-target",
        "Compute the target"
      ],
      [
        "check-adaptation",
        "Check adaptation"
      ],
      [
        "meter-controls",
        "Auto Exposure inspector"
      ],
      [
        "advanced-metering",
        "Advanced metering"
      ]
    ],
    "gaps": [
      [
        "shot-display-doorway",
        "Render · Metering a high-contrast frame"
      ],
      [
        "shot-display-adapt-default",
        "Video · Adaptation · Default rates"
      ],
      [
        "shot-display-adapt-slow",
        "Video · Adaptation · Slower response"
      ]
    ],
    "trail": [
      "Modules",
      "Tone Mapping"
    ],
    "owner": "Tone Mapping"
  },
  {
    "path": "pbr/dithering.html",
    "group": "Graphics Plugins",
    "title": "Dithering",
    "intro": "Dithering reduces visible bands in smooth gradients by adding a small spatial variation before conversion to 8-bit color.",
    "sections": [
      [
        "render-features",
        "Render features"
      ],
      [
        "dithering",
        "Dithering"
      ],
      [
        "spatial-noise",
        "Interleaved gradient noise"
      ],
      [
        "noise-pattern",
        "Is the noise tied to the screen?"
      ],
      [
        "rounding",
        "How rounding changes"
      ],
      [
        "compare-banding",
        "Compare banding"
      ],
      [
        "dithering-compare",
        "Check the same gradient in the viewport"
      ],
      [
        "inspector",
        "Inspector"
      ],
      [
        "shot-dithering-pattern",
        "Noise Pattern · Debug view"
      ],
      [
        "shot-dithering-split",
        "Dithering Off / On · Debug view"
      ]
    ],
    "gaps": [
      [
        "shot-dithering-overview",
        "Render · Bistro Exterior · Clear gradient above the roofline"
      ],
      [
        "shot-dithering-pattern",
        "Debug view · Noise Pattern"
      ],
      [
        "shot-dithering-split",
        "Debug view · Dithering Off / On"
      ],
      [
        "shot-dithering-sky-off",
        "Render · Sky crop · Off"
      ],
      [
        "shot-dithering-sky-on",
        "Render · Sky crop · On"
      ]
    ],
    "trail": [
      "Modules"
    ],
    "owner": "Modules"
  },
  {
    "path": "graphics/index.html",
    "group": "Graphics Documentation",
    "title": "Graphics Documentation",
    "intro": "Explore reusable graphics plugins, follow the PBR pipeline through a frame, or study the mathematics behind rendering.",
    "sections": [
      [
        "plugins",
        "Graphics Plugins"
      ],
      [
        "pipelines",
        "Pipelines"
      ],
      [
        "modules",
        "Modules"
      ],
      [
        "systems",
        "Graphics Asset Management"
      ],
      [
        "math",
        "Mathematics"
      ]
    ],
    "gaps": []
  },
  {
    "path": "graphics/systems/graphics-asset-management.html",
    "group": "Graphics Documentation",
    "title": "Graphics Asset Management",
    "intro": "Graphics asset management determines when geometry and textures become available to rendering, how much memory they occupy, and when their storage can be reused. Omega uses a demand-driven asset registry with independent CPU and GPU residency, asynchronous range-based loading, batched transfers and completion-aware resource lifetime management.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "architecture",
        "1. Resource model"
      ],
      [
        "demand",
        "2. Demand and rendering readiness"
      ],
      [
        "sources",
        "3. Asset sources and processed storage"
      ],
      [
        "streaming",
        "4. Asynchronous streaming pipeline"
      ],
      [
        "gpu-transfers",
        "5. GPU storage and transfer execution"
      ],
      [
        "lifetime",
        "6. Synchronization and resource lifetime"
      ],
      [
        "memory",
        "7. Memory budgets and reclamation"
      ],
      [
        "integration",
        "8. Renderer and editor integration"
      ],
      [
        "scope",
        "9. Current scope and extensions"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Editor view · Scene and asset browser"
      ],
      [
        "pending-2",
        "Render · Early"
      ],
      [
        "shot-graphics-systems-graphics-asset-management-captures-loading-partial",
        "Render · Partial"
      ],
      [
        "shot-graphics-systems-graphics-asset-management-captures-loading-complete",
        "Render · Complete"
      ],
      [
        "pending-3",
        "Editor view · Streaming diagnostics"
      ],
      [
        "pending-4",
        "Editor view · Asset Settings"
      ]
    ]
  },
  {
    "path": "graphics/math/circle-intersection.html",
    "group": "Mathematics",
    "title": "Circle intersection",
    "intro": "Area of overlap between two circular cross-sections.",
    "sections": [
      [
        "geometric-cases",
        "Geometric cases"
      ],
      [
        "partial-intersection",
        "Partial intersection"
      ]
    ],
    "gaps": []
  },
  {
    "path": "graphics/math/gauss-legendre.html",
    "group": "Mathematics",
    "title": "Gauss–Legendre quadrature",
    "intro": "Deterministic integration using weighted function evaluations.",
    "sections": [
      [
        "quadrature-rule",
        "Quadrature rule"
      ],
      [
        "arbitrary-intervals",
        "Arbitrary intervals"
      ],
      [
        "higher-dimensions",
        "Higher dimensions"
      ],
      [
        "references",
        "References"
      ]
    ],
    "gaps": []
  },
  {
    "path": "graphics/math/quadtree-allocation.html",
    "group": "Mathematics",
    "title": "Quadtree allocation",
    "intro": "Hierarchical power-of-two square allocation and coalescing.",
    "sections": [
      [
        "contents",
        "Contents"
      ],
      [
        "subdivision",
        "1. Power-of-two allocation"
      ],
      [
        "allocation",
        "2. Allocation and coalescing"
      ],
      [
        "fragmentation",
        "3. Fragmentation"
      ]
    ],
    "gaps": []
  },
  {
    "path": "graphics/math/spatiotemporal-sampling.html",
    "group": "Mathematics",
    "title": "Spatiotemporal sampling",
    "intro": "Procedural spatial phases, R3 sequences and octant stratification.",
    "sections": [
      [
        "spatial-noise",
        "Spatial noise"
      ],
      [
        "original-r3-sequence",
        "Original R3 sequence"
      ],
      [
        "stratified-r3",
        "Stratified R3"
      ],
      [
        "references",
        "References"
      ]
    ],
    "gaps": []
  }
];
