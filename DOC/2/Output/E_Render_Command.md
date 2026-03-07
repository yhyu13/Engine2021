# LongMarch Engine - Render Command System Documentation

**Location**: `engine/source/engine/renderer/RenderCommand.h`  
**Line Count**: 204 lines

---

## Table of Contents

1. [Overview](#overview)
2. [Architecture & Purpose](#architecture--purpose)
3. [Debug Marker API](#debug-marker-api)
4. [Renderer Initialization](#renderer-initialization)
5. [Clear Operations](#clear-operations)
6. [Drawing Primitives](#drawing-primitives)
7. [State Management](#state-management)
8. [Framebuffer Transfers](#framebuffer-transfers)
9. [Usage Patterns](#usage-patterns)

---

## Overview

`RenderCommand` is a **static facade class** providing centralized access to all graphics pipeline operations. It delegates directly to the active `RendererAPI` implementation (OpenGL or Vulkan), eliminating backend-specific code in application and renderer layers.

### Design Pattern

```mermaid
graph LR
    App[Application Code] --> RC[RenderCommand Static Facade]
    RC --> RA[RendererAPI Interface]
    RA --> GL[OpenGLBackend]
    RA --> VK[VulkanBackend]
    
    subgraph "Benefits"
        B1[No runtime backend conditionals]
        B2[Single initialization point]
        B3[Consistent API across platforms]
    end
```

---

## Architecture & Purpose

The render command system exists to:

1. **Decouple rendering logic from backend details**: All renderers call `RenderCommand::Draw()` regardless of OpenGL/Vulkan choice
2. **Prevent direct API usage**: Forces state changes through controlled entry points
3. **Enable profiling integration**: Debug markers automatically wrap operations
4. **Simplify initialization**: Single static accessor pattern

### Singleton Backing

Private static pointer tracks active renderer API implementation:
```cpp
inline static RendererAPI* s_RendererAPI{nullptr};  // Set once via SetAPI()
```

### NonCopyable/NonInstantiable Pattern

Ensures `RenderCommand` cannot be instantiated or multiplied, used only as pure static utility:
```cpp
NONINSTANTIABLE(RenderCommand);  // Prevents construction/inheritance
```

---

## Debug Marker API

Scoped markers enable profiler visualization (Remotery, NvNSight, RenderDoc). Automatically start/end labeled regions using C++ scope semantics.

```cpp
struct ScopedDebugMarker {
    // Delete default constructor (must always provide message)
    ScopedDebugMarker() = delete;
    
    explicit ScopedDebugMarker(const char* msg);  // On enter: PushDebugMarker(msg)
    ~ScopedDebugMarker();                          // On exit: PopDebugMarker()
};
```

### Convenience Macros

Two macros are provided for automatic variable naming and stringification:

```cpp
// Standard: user-provided name (runtime value)
#define GPU_DEBUG_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{x}

// Stringified: compile-time name literal (#x)
#define GPU_NAMED_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{#x}
```

#### Usage Examples

```cpp
void MainFrameLoop() {
    // Named scopes use preprocessor to include function/class name automatically
    GPU_NAMED_SCOPE(shadow_pass_render)
    {
        RenderShadowPass(shadowCamera);
        DrawShadowMapGeometry(geometries);
    }  // Auto-pop debug marker
    
    // Manual message (useful for dynamic context like entity names)
    GPU_DEBUG_SCOPE("draw_character_mesh_#" + std::to_string(entityId));
    DrawCharacterMesh(characterModel);
    
    GPU_NAMED_SCOPE(postprocess_bloom)
    {
        ExtractBloomColors(gBuffer->GetAlbedo());
        GaussianBlur(bloomBuffer, iterations=3);
        CompositeBloomFinal();
    }
}
```

#### Profiler Output Example

Profiling tools will display hierarchical timing charts:
```
Main Loop (16.67ms @ 60FPS)
├─ [shadow_pass_render] (2.3ms)
│  ├─ RenderShadowMap (1.8ms) 
│  └─ DrawShadowGeometry (0.5ms)
├─ [draw_character_mesh_#42] (3.1ms)
├─ [postprocess_bloom] (1.2ms)
└─ [ui_render] (0.9ms)
```

---

## Renderer Initialization

Initialize graphics subsystem on application startup:

```cpp
// Step 1: Provide concrete backend implementation
RenderCommand::SetAPI(new OpenGLRendererAPI());   // or new VulkanRendererAPI()

// Step 2: Call Init() after creation
RenderCommand::Init();   // Delegates to RendererAPI->Init()
```

This setup must precede any other rendering calls. Failing to initialize results in null-pointer dereference when calling static methods.

---

## Clear Operations

Control framebuffer clearing behavior at frame start. Supports selective clears for performance optimization.

### Full Clear

```cpp
inline static void Clear();
// Clears color, depth, and stencil buffers simultaneously
```

### Selective Cleares

```cpp
// Configure clear color before invoking
inline static void SetClearColor(const glm::vec4& color);

// Color-only clear (keeps previous depth/stencil data - useful for transparency)
inline static void ClearColorOnly();  

// Depth-only clear (common in deferred shading G-buffer pass)
inline static void ClearDepthOnly();

// Stencil buffer control (for shadow map PCF filtering, decal placement)
inline static void StencilTest(bool test, bool write);
inline static void StencilFunc(longmarch::RendererAPI::CompareEnum e);
```

---

## Drawing Primitives

High-level indexed draw call submission with backend abstraction.

### Triangle Mesh Rendering

```cpp
// Basic triangle list (triangulated mesh)
inline static void DrawTriangleIndexed(const std::shared_ptr<VertexArray>& va);

// Instanced triangle drawing (same mesh multiple transforms)
inline static void DrawTriangleIndexedInstanced(
    const std::shared_ptr<VertexArray>& va,
    uint32_t count);    // Number of instances to submit
```

### Line Strip Rendering

```cpp
// Wireframe/debug drawing
inline static void DrawLineIndexed(const std::shared_ptr<VertexArray>& va);

// Instanced line strips (particle trails, skeleton bone outlines)
inline static void DrawLineIndexedInstanced(
    const std::shared_ptr<VertexArray>& va,
    uint32_t count);
```

### Indirect Multi-Draw (Advanced)

For thousands of draw calls without CPU overhead:

```cpp
inline static void MultiDrawTriangleIndexedIndirect(
    const std::shared_ptr<VertexArray>& va,             // Geometry source  
    const std::shared_ptr<IndexedIndirectCommandBuffer>& cmdBuffer);
    // Buffer containing hundreds/thousands of draw commands stored entirely on GPU
```

**Typical workflow:**
1. CPU builds `draw_count` commands into indirect buffer (via `UpdateBufferData`)
2. GPU executes all draws in parallel batch (`DispatchIndirect` → VK, `glMultiDrawElementsIndirect` → GL)

---

## Compute Shader Dispatch

GPU compute pipelines (geometry processing, particle physics, GI):

```cpp
inline static void DispatchCompute(uint32_t num_groups_x, 
                                   uint32_t num_groups_y, 
                                   uint32_t num_groups_z)
```

**Work group sizing guidance:**
- Typical X/Y values: `(width+7)/8`, `(height+7)/8` (8×8 workgroup common)
- Z dimension: 1 for 2D textures, `depth_value` for volumetric volumes

---

## State Management

Graphics pipeline state configuration (polygon modes, culling, blending, etc.)

### Polygon Rasterization Control

```cpp
// Switch between solid/wireframe debugging modes
inline static void PolyModeFill();          // Solid fill
inline static void PolyModeLine();          // Outline wireframe

inline static void PolyLineWidth(uint32_t width);       // Line thickness (typically 1-3 pixels)
inline static void PolyOffset(bool enabled, float factor, float units); // PolyOffset bias for z-fighting
```

### Viewport Configuration

```cpp
// Multi-viewport support (split-screen rendering, fisheye lens effects)
inline static void SetViewport(uint32_t x, uint32_t y, 
                               uint32_t width, uint32_t height);

// Reset to window/client area
inline static void BindDefaultFrameBuffer();
```

### Depth/Stencil Workflow

```cpp
// Depth testing control
inline static void DepthTest(bool enabled, bool write);     // Enable/disable depth compare/write
inline static void DepthFunc(longmarch::RendererAPI::CompareEnum e);
                                                        // LESS, LEQUAL, GREATER, NEVER, etc.
inline static void DepthClamp(bool enabled);                // Clamp z∈[−1,+1] instead of clipping
inline static void Reverse_Z(bool b);                       // Flip depth precision (recommended)
```

```cpp
// Stencil mask control (for shadow maps, silhouettes, decals)
inline static void StencilTest(bool test, bool write);
inline static void StencilFunc(longmarch::RendererAPI::CompareEnum e);
```

### Face Culling

Front/back face culling for front-face rendering, transparent objects, or visual debugging:

```cpp
inline static void CullFace(bool enabled, bool front = false);
// If front=true, cull FRONT faces instead of BACK (reverse normals)
```

### Blending Control

Alpha compositing for transparent/multi-layer effects:

```cpp
inline static void Blend(bool enabled);                    // Simple toggle
inline static void BlendFunc(longmarch::RendererAPI::BlendFuncEnum e);
/* enum Addition, Multiplication, ALPHA_BLEND_1, ALPHA_BLEND_2 */
```

---

## Framebuffer Transfers

Copy/render target swapping between offscreen framebuffers or screen surfaces. Used for post-processing, cascades shadow maps, temporal anti-aliasing buffers.

### Color Buffer Copy

```cpp
// Simple texture-to-texture copy (both RGB buffers)
inline static void TransferColorBit(uint32_t src_tex_id, uint32_t src_w, uint32_t src_h,
                                    uint32_t dest_tex_id, uint32_t dest_w, uint32_t dest_h);

// With optional sampler unit specification
inline static void TransferColorBit(uint32_t src, uint32_t src_tex, uint32_t src_w, uint32_t src_h,
                                    uint32_t dest, uint32_t dest_tex, uint32_t dest_w, uint32_t dest_h);
```

### Depth/Stencilmirror transfers

```cpp
inline static void TransferDepthBit(uint32_t src, uint32_t src_w, uint32_t src_h,
                                    uint32_t dest, uint32_t dest_w, uint32_t dest_h);

inline static void TransferStencilBit(uint32_t src, uint32_t src_w, uint32_t src_h,
                                      uint32_t dest, uint32_t dest_w, uint32_t dest_h);
```

### Combined Transfer

Transfer all channels atomically:

```cpp
inline static void TransferAllBit(uint32_t src, uint32_t src_w, uint32_t src_h, 
                                  uint32_t dest, uint32_t dest_w, uint32_t dest_h);
// Internally: color → depth → stencil chain
```

---

## Memory Barriers

GPU pipeline synchronization primitives for compute shaders or inter-stage dependencies:

```cpp
inline static void PlaceMemoryBarrier(longmarch::RendererAPI::MemoryBarrierBitEnum e)

/* Bit masks */
SHADER_STORAGE_BUFFER_BARRIER      // SSBO coherence
SHADER_IMAGE_ACCESS_BARRIER        // Texture image memory barriers
SHADER_TEXTURE_FETCH_BARRIER       // Sample/load synchronization
```

**Important sequence:**
```cpp
PlaceMemoryBarrier(SHADER_STORAGE_BUFFER_BARRIER);
DispatchCompute(numGroupsX, numGroupsY, numGroupsZ);
PlaceMemoryBarrier(SHADER_IMAGE_ACCESS_BARRIER);  
// Ensure compute shader writes visible to fragment stage
```

---

## Usage Patterns

### Standard Rendering Pipeline

```cpp
void RenderScene(PerspectiveCamera& cam, const Scene& scene) {
    // Begin frame setup
    RenderCommand::SetViewport(0, 0, screenWidth, screenHeight);
    RenderCommand::SetClearColor(glm::vec4(0.1f, 0.15f, 0.2f, 1.0f));
    RenderCommand::Reverse_Z(true);
    RenderCommand::DepthTest(true, true);
    
    GPU_NAMED_SCOPE(frame_cleanup)
    RenderCommand::Clear();            // Clear buffers
    
    // Enable back-face culling for opaque geometry
    RenderCommand::CullFace(true);
    RenderCommand::PolyModeFill();
    
    GPU_NAMED_SCOPE(render_opaque)
    for (const auto& mesh : scene.opaqueMeshes) {
        RenderCommand::BindVA(mesh.vertexArray);
        mesh.shader->Bind();
        mesh.material->BindTextures(uniformSlots);
        RenderCommand::DrawTriangleIndexed(mesh.vertexArray);
    }
    
    // Transparent layer (disable culling, alpha blending ON)
    RenderCommand::CullFace(false);
    RenderCommand::Blend(true);
    RenderCommand::BlendFunc(RenderCommand::ALPHA_BLEND_1);
    
    GPU_NAMED_SCOPE(render_transparent)
    for (const auto& mesh : scene.transparentMeshes) {
        // Sort by distance
        GPU_NAMED_SCOPE(transparency_draw)
        mesh.shader->Bind();
        RenderCommand::DrawTriangleIndexed(mesh.vertexArray);
    }
    
    GPU_NAMED_SCOPE(swap_buffers)
    RenderCommand::EndFrame();   // Present frame (VulkanPresent / SwapBuffers)
}
```

### Post-Processing Chain

```cpp
class BloomPostProcess {
public:
    void Process(FrameBuffer& mainFB, FrameBuffer& bloomIntermediate, 
                 FrameBuffer& finalOutput) {
        
        GPU_NAMED_SCOPE(bloom_extract)
        {
            mainFB->AttachToFrameBuffer();
            RenderCommand::BindVA(fullscreenQuadVA);
            bloomShader->Bind();
            bloomShader->SetInt("bloomThreshold", 2.5f);
            RenderCommand::DrawQuadIndexed(fullscreenQuadVA);
            
            FinalizeRenderPass();
        }
        
        GPU_NAMED_SCOPE(bloom_blur_horizontal)
        blurShader->Bind();
        blurShader->SetTexture("inputTexture", 0);
        RenderCommand::TransferColorBit(blownIntermediate->ID(), screenWidth>>1, screenHeight>>1,
                                        tempHorizontalFB->ID(), screenWidth>>1, screenHeight>>1);
        
        GPU_NAMED_SCOPE(bloom_blur_vertical)
        RenderCommand::TransferColorBit(horizontalTempFB->..., ... , verticalResultFB->...);
        
        GPU_NAMED_SCOPE(composite_bloom)
        compositeShader->Bind();
        RenderCommand::TransferColorBit(mainFB->ID(), screenWidth, screenHeight, finalOutput->ID(), ...);
    }
};
```

---

*Render Command System Documentation - LongMarch Engine v1.0*
