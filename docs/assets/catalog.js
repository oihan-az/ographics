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
    "group": "Rendering Modules",
    "title": "Rendering Modules",
    "intro": "Graphics modules add specific rendering techniques to Omega. Each module packages its runtime features with the tools used to edit and inspect them.",
    "sections": [
      [
        "modules",
        "Available modules"
      ]
    ],
    "gaps": []
  },
  {
    "path": "pbr/index.html",
    "group": "Rendering Modules",
    "title": "Omega PBR",
    "intro": "Omega PBR combines physically based materials, direct and indirect lighting, volumetric effects and HDR output. Its editor companion supplies material previews, import adapters and inspectors.",
    "sections": [
      [
        "features",
        "Rendering features"
      ],
      [
        "runtime-registration",
        "Runtime registration"
      ]
    ],
    "gaps": []
  },
  {
    "path": "pbr/environment.html",
    "group": "Rendering Modules",
    "title": "Atmosphere and sky",
    "intro": "A generated cubemap provides a common lighting source for surfaces and the visible sky. The scene pipeline selects the atmosphere before it constructs the environment feature.",
    "sections": [
      [
        "environment-map-generation",
        "Environment map generation"
      ],
      [
        "skybox",
        "Skybox"
      ],
      [
        "inspect-the-result",
        "Inspect the result"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing image · Atmosphere and illumination"
      ]
    ]
  },
  {
    "path": "pbr/ibl.html",
    "group": "Rendering Modules",
    "title": "Image-based lighting",
    "intro": "The diffuse and specular terms use different filtered representations of the same environment. A two-channel BRDF lookup accounts for view angle and roughness.",
    "sections": [
      [
        "diffuse-irradiance",
        "Diffuse irradiance"
      ],
      [
        "specular-prefilter",
        "Specular prefilter"
      ],
      [
        "brdf-lookup",
        "BRDF lookup"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing image · Filtered environment maps"
      ]
    ]
  },
  {
    "path": "pbr/lights.html",
    "group": "Rendering Modules",
    "title": "Light and shadow data",
    "intro": "The pipeline keeps light parameters and shadow lookups in separate features so opaque shading and volumetric injection can share the same scene data.",
    "sections": [
      [
        "light-synchronization",
        "Light synchronization"
      ],
      [
        "resolve-a-shadow",
        "Resolve a shadow"
      ],
      [
        "consumers",
        "Consumers"
      ]
    ],
    "gaps": [
      [
        "pending-2",
        "Missing video · Point light and moving occluder"
      ]
    ]
  },
  {
    "path": "graphics/render-features/shadow-map-generation.html",
    "group": "Rendering Modules",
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
    ]
  },
  {
    "path": "pbr/opaque.html",
    "group": "Rendering Modules",
    "title": "Opaque shading",
    "intro": "The fragment shader builds a surface from material factors and textures. It combines direct lighting, diffuse and specular environment lighting and emission into one HDR color.",
    "sections": [
      [
        "material-channels",
        "Material channels"
      ],
      [
        "specular-anti-aliasing",
        "Specular anti-aliasing"
      ],
      [
        "direct-and-indirect-light",
        "Direct and indirect light"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing image · Material response"
      ]
    ]
  },
  {
    "path": "graphics/render-features/volumetric-fog.html",
    "group": "Rendering Modules",
    "title": "Volumetric Fog",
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
    ]
  },
  {
    "path": "pbr/exposure.html",
    "group": "Rendering Modules",
    "title": "Automatic exposure",
    "intro": "The exposure pass meters the HDR image after fog composition. A histogram reduces the image to a distribution of luminance values, and a second pass updates the exposure buffer.",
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
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "In progress · Exposure inspector"
      ],
      [
        "pending-2",
        "Missing video · Bright to dark transition"
      ]
    ]
  },
  {
    "path": "pbr/output.html",
    "group": "Rendering Modules",
    "title": "Tone mapping and dithering",
    "intro": "Two compute features convert the fogged HDR scene to the final eight-bit image. Their order matters because dithering operates on the encoded display values.",
    "sections": [
      [
        "tone-mapping",
        "Tone mapping"
      ],
      [
        "dithering",
        "Dithering"
      ]
    ],
    "gaps": [
      [
        "pending-1",
        "Missing image · Dithering comparison"
      ]
    ]
  },
  {
    "path": "graphics/index.html",
    "group": "Graphics Documentation",
    "title": "Graphics Documentation",
    "intro": "Explore the foundations of real-time rendering, the mathematics behind the algorithms and how Omega streams graphics assets.",
    "sections": [
      [
        "systems",
        "Graphics Asset Management"
      ],
      [
        "foundations",
        "Foundations"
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
    "path": "graphics/foundations/cascaded-shadow-maps.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/froxel-grids.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/history-rectification.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/participating-media.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/projected-light-bounds.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/punctual-light-filtering.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/shadow-mapping.html",
    "group": "Graphics Documentation",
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
    "gaps": []
  },
  {
    "path": "graphics/foundations/spatial-filtering.html",
    "group": "Graphics Documentation",
    "title": "3D spatial filtering",
    "intro": "Separable binomial kernels and trilinear evaluation.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "graphics/foundations/temporal-accumulation.html",
    "group": "Graphics Documentation",
    "title": "Temporal accumulation",
    "intro": "Exponential history weights, responsiveness and effective sample count.",
    "sections": [],
    "gaps": []
  },
  {
    "path": "graphics/math/circle-intersection.html",
    "group": "Graphics Documentation",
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
    "group": "Graphics Documentation",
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
    "group": "Graphics Documentation",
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
    "group": "Graphics Documentation",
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
