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
    "path": "pbr/index.html",
    "group": "Graphics Pipelines",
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
      ]
    ],
    "gaps": []
  },
  {
    "path": "rendering/modules.html",
    "group": "Graphics Plugins",
    "title": "Graphics Plugins",
    "intro": "Graphics plugins provide reusable scene components, materials and rendering operations. A graphics pipeline selects these capabilities and decides how their results form a frame.",
    "sections": [
      [
        "modules",
        "Available plugins"
      ],
      [
        "pipelines",
        "Graphics Pipelines"
      ]
    ],
    "gaps": []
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
        "angular-scattering",
        "Rayleigh phase function"
      ],
      [
        "mie-phase",
        "Mie phase function"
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
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "rayleigh-scattering",
        "Rayleigh Scattering"
      ],
      [
        "mie-scattering",
        "Mie Scattering"
      ],
      [
        "view-transmittance",
        "View Transmittance"
      ]
    ],
    "gaps": []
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
        "specular-prefilter",
        "Specular prefilter"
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
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "debug-irradiance",
        "Diffuse Irradiance"
      ],
      [
        "debug-prefilter",
        "Prefiltered Environment"
      ],
      [
        "debug-brdf",
        "BRDF Integration LUT"
      ]
    ],
    "gaps": []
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
    "gaps": []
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
      ]
    ],
    "gaps": []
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
        "point-shadow",
        "Point Shadow"
      ],
      [
        "spot-shadow",
        "Spot Shadow"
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
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "cascade-selection",
        "Cascade Selection"
      ],
      [
        "shadow-uv",
        "Shadow UV"
      ],
      [
        "shadow-map-depth",
        "Shadow Map Depth"
      ],
      [
        "light-atlas-footprint",
        "Light Atlas Footprint"
      ],
      [
        "further-reading",
        "Further reading"
      ]
    ],
    "gaps": [],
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
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "In progress · Cascade transitions"
      ],
      [
        "pending-2",
        "Missing image · Shadow map generation in Omega"
      ],
      [
        "pending-3",
        "Missing image · Directional, spot and point shadows"
      ],
      [
        "pending-4",
        "Missing image · Cascade transitions and stability"
      ],
      [
        "pending-5",
        "Missing image · Adaptive resolution and culling over camera motion"
      ],
      [
        "pending-6",
        "Missing image · Live atlas page occupancy"
      ],
      [
        "pending-7",
        "Missing image · Hard shadows, PCF and PCSS"
      ],
      [
        "pending-8",
        "Missing image · Shadow generation performance and memory"
      ],
      [
        "pending-9",
        "Missing video · Cascade boundaries in motion"
      ]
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
    "owner": "Shadows"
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
        "direct-and-indirect-light",
        "Direct and indirect light"
      ],
      [
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "surface-material",
        "Material"
      ],
      [
        "surface-brdf",
        "BRDF"
      ],
      [
        "surface-lighting",
        "Lighting"
      ],
      [
        "surface-check",
        "Tracing a flickering highlight"
      ],
      [
        "pipelines",
        "Editor previews"
      ],
      [
        "material-and-prefab-previews",
        "Material and prefab previews"
      ]
    ],
    "gaps": []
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
        "temporal-reconstruction",
        "Temporal reconstruction"
      ],
      [
        "spatial-filtering-and-integration",
        "Spatial filtering and integration"
      ],
      [
        "depth-composition",
        "Depth composition"
      ],
      [
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "extinction",
        "Extinction"
      ],
      [
        "injected-scattering",
        "Injected Scattering"
      ],
      [
        "temporal-scattering",
        "Temporal Scattering"
      ],
      [
        "temporal-difference",
        "Temporal Difference"
      ],
      [
        "spatially-filtered-scattering",
        "Spatially Filtered Scattering"
      ],
      [
        "integrated-scattering",
        "Integrated Scattering"
      ],
      [
        "transmittance",
        "Transmittance"
      ],
      [
        "further-reading",
        "Further reading"
      ]
    ],
    "gaps": [],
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
        "2-froxel-representation",
        "2. Froxel Representation"
      ],
      [
        "3-rendering-pipeline",
        "3. Rendering Pipeline"
      ],
      [
        "4-sampling-and-reconstruction",
        "4. Sampling and Reconstruction"
      ],
      [
        "5-punctual-light-filtering",
        "5. Punctual Light Filtering"
      ],
      [
        "6-gpu-resources-and-cost",
        "6. GPU Resources and Cost"
      ],
      [
        "7-results",
        "7. Results"
      ],
      [
        "8-limitations-and-future-work",
        "8. Limitations and Future Work"
      ],
      [
        "9-references",
        "9. References"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing image · Volumetric fog in Omega"
      ],
      [
        "pending-2",
        "Missing image · Short-history rendered comparison"
      ],
      [
        "pending-3",
        "Missing image · Moving-light ghosting comparison"
      ],
      [
        "pending-4",
        "Missing image · Spatial filtering rendered comparison"
      ],
      [
        "pending-5",
        "Missing image · Punctual attenuation rendered comparison"
      ],
      [
        "pending-6",
        "Missing image · Spotlight cone filtering rendered comparison"
      ],
      [
        "pending-7",
        "Missing image · Intermediate GPU volumes"
      ],
      [
        "pending-8",
        "Missing video · Temporal response in motion"
      ]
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
        "52-narrow-spotlight-cones",
        "Narrow spotlight cones"
      ]
    ],
    "gaps": [],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/spatial-filtering.html",
    "group": "Graphics Plugins",
    "title": "3D spatial filtering",
    "intro": "Separable binomial kernels and trilinear evaluation.",
    "sections": [],
    "gaps": [],
    "owner": "Volumetric Fog"
  },
  {
    "path": "graphics/foundations/temporal-accumulation.html",
    "group": "Graphics Plugins",
    "title": "Temporal accumulation",
    "intro": "Exponential history weights, responsiveness and effective sample count.",
    "sections": [],
    "gaps": [],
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
        "tone-mapping",
        "Tone mapping"
      ],
      [
        "compare-highlights",
        "Compare highlights"
      ],
      [
        "output-transfer",
        "Output transfer"
      ],
      [
        "inspector",
        "Inspector"
      ],
      [
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "exposure-limits",
        "Exposure Limits"
      ],
      [
        "before-after-aces",
        "Before / After ACES"
      ],
      [
        "output-clipping",
        "Output Clipping"
      ]
    ],
    "gaps": [],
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
    "gaps": [],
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
        "rounding",
        "How rounding changes"
      ],
      [
        "compare-banding",
        "Compare banding"
      ],
      [
        "inspector",
        "Inspector"
      ],
      [
        "debug-visualizations",
        "Debug visualizations"
      ],
      [
        "noise-pattern",
        "Noise Pattern"
      ],
      [
        "dithering-compare",
        "Dithering Off / On"
      ]
    ],
    "gaps": [],
    "owner": "Dithering"
  },
  {
    "path": "graphics/index.html",
    "group": "Graphics Documentation",
    "title": "Graphics Documentation",
    "intro": "Explore reusable graphics plugins, follow the PBR pipeline through a frame, or study the mathematics behind rendering.",
    "sections": [
      [
        "pipelines",
        "Graphics Pipelines"
      ],
      [
        "plugins",
        "Graphics Plugins"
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
        "Missing image · Scene and asset browser"
      ],
      [
        "pending-2",
        "Missing image · Availability during scene streaming"
      ],
      [
        "pending-3",
        "Missing image · Streaming diagnostics"
      ],
      [
        "pending-4",
        "Missing image · Asset configuration"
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
        "references",
        "References"
      ]
    ],
    "gaps": []
  }
];
