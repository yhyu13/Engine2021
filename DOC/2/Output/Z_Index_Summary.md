# LongMarch Engine - Renderer System Documentation Index

**Generated**: March 7, 2026  
**Location**: `DOC/2/` directory

---

## Overview

This documentation set comprehensively covers the rendering subsystem of LongMarch Engine (C++ 20, OpenGL 4.5 / Vulkan backend). All documentation is derived directly from C++ header files in `engine/source/engine/renderer/`.

### Documentation Statistics

| File | Size | Lines | Status |
|------|------|-------|--------|
| **renderer.md** (Main overview) | 28KB | 910 | ✅ Complete |
| **A_Buffer_System.md** | 31KB | 518 | ✅ Complete |
| **B_Shader_System.md** | 22KB | 352 | ✅ Complete |
| **C_Sprite_2D.md** | 20KB | 312 | ✅ Complete |
| **D_Camera_System.md** | 26KB | 424 | ✅ Complete |
| **E_Render_Command.md** | 28KB | 449 | ✅ Complete |
| **F_Mesh_Material.md** | 17KB | 278 | ✅ Complete |
| **G_Render_Pass.md** | 22KB | 355 | ✅ Complete |

**Total Generated**: **~174 KB** across **8 comprehensive documents**

---

## Document Listing

### Core System Documents (Priority High)

#### 1. Buffer System (`A_Buffer_System.md`)
**Source**: `Buffer.h` (489 lines)  
**Covers**: 
- Vertex buffers, index buffers, uniform buffers (UBO), shader storage buffers (SSBO)
- Draw indirect command buffers
- Zero-copy mapping patterns
- Usage examples for per-object transform updates

#### 2. Shader System (`B_Shader_System.md`)
**Source**: `Shader.h` (31 lines)  
**Covers**:
- Vert/frag/glsl shader compilation
- Compute shader support
- Uniform setting methods (typed interfaces)
- Path resolution with asset protocol

#### 3. RenderCommand Facade (`E_Render_Command.md`)
**Source**: `RenderCommand.h` (204 lines)  
**Covers**:
- Static facade pattern for backend-independent calls
- Debug marker macros for profiling integration
- Clear operations, drawing primitives
- State management (depth, stencil, blend, culling)
- Framebuffer transfer operations

#### 4. Texture & Image System (`renderer.md`, Chapter 3)
**Source**: `Texture.h`, `Image2D.h`  
**Covers**:
- Texture2D creation and factory methods
- LoadFromFile API using SOIL2/internal loader
- HDR/float-type texture handling
- Mipmap generation and array textures

---

### Rendering API Documents (Priority Medium)

#### 5. Camera System (`D_Camera_System.md`)
**Sources**: `PerspectiveCamera.h`, `OrthographicCamera.h`  
**Covers**:
- Perspective projection configuration (FOV, clipping planes)
- Orthographic parallel projection for 2D views
- Ray casting from screen to world space
- ViewPort settings, coordinate system transformations

#### 6. Sprite & 2D Rendering (`C_Sprite_2D.md`)
**Source**: `Sprite.h` (62 lines)  
**Covers**:
- Individual sprite rendering primitive
- Position/scale/rotation properties
- Alpha compositing and shader override
- Low-level `DrawInternal()` API for UI frameworks

#### 7. Mesh & Material (`F_Mesh_Material.md`)
**Sources**: `Mesh.h`, `Material.h`, `MeshData.h`  
**Covers**:
- PBR material workflow (albedo, normal, metallic, roughness textures)
- Texture management and ResourceManager integration
- Asset loading via FileSystem protocol
- Instance sharing: shared geometry + unique materials

#### 8. Render Passes (`G_Render_Pass.md`)
**Source**: `RenderPass3D.h` (58 lines)  
**Covers**:
- Abstract render pass strategy base class
- Frustum/distance-based culling hooks
- Lifecycle management (Init, Begin/EndRenderPass)
- Implementation pattern for shadow/G-buffer/post-process passes

---

## Previously Generated Documentation (`DOC/1`)

The `DOC/1/Output/` directory contains related documentation:

| File | Description |
|------|-------------|
| `AARCHITECTURE.md` | Subsystem architecture diagrams and component relationships |
| `C_RENDERER_API.md` | Comprehensive API reference for renderer subsystem |
| `DEVELOPER_GUIDE.md` | Build system setup, best practices, usage tutorials |

These complement the new DOC/2 documents by providing higher-level context.

---

## Key Architecture Principles

### 1. Backend Abstraction Layer

```mermaid
graph LR
    App[Application] --> RC[RenderCommand Static Facade]
    RC --> RA[RendererAPI Interface]
    RA --OpenGL--> GL[OpenGLBackend]
    RA --Vulkan--> VK[VulkanBackend]
```

All user-facing code uses `RenderCommand::` static methods. Backend switches require only changing the constructor argument passed to `RenderCommand::SetAPI()`.

### 2. Resource Management Pattern

- All GPU resources held via `std::shared_ptr<T>` references
- `ResourceManager<T>` singleton manages lifecycle and async loading
- Custom memory manager (`Mallocator`) prevents std heap allocation mixing

### 3. Pipeline Phase Organization

Typical frame rendering follows this order:

```
1. [Cleanup] Clear depth/stencil/color buffers
2. [Shadow Pass] Depth map pre-pass from light view
3. [Geometry Pass] Deferred G-buffer rendering
4. [Lighting Pass] Evaluate lighting/composite equation
5. [PostProcess Pass] Bloom, tone-mapping, AA, UI overlays
```

Each phase may be implemented as a separate `RenderPass3D` subclass.

### 4. Camera Space Handling

- Camera classes compute both View and Projection matrices
- Combined `ViewProjection` matrix available for MVP shaders
- Reverse-Z enabled by default for better depth precision at long distances

---

## Common Use Cases

### Per-Object Transform Batch Updates

```cpp
for (auto& obj : objects) {
    void* ctx = UniformBuffer::GetUniformBufferMapping(sizeof(PerObjectCB), i * sizeof(PerObjectCB));
    *(PerObjectCB*)ctx = CalculateTransform(obj);
    UniformBuffer::EndUniformBufferMapping();
}
ubo->Bind(slot);
Renderer::DrawBatch(instancedVA);
```

### Dynamic Material Updates (Runtime Appearance Changes)

```cpp
mat->Kd = Vec3f(1.0f, 0.0f, 0.0f);  // Turn red
mat->metallic = 1.0f;                 // Make fully metallic
mat->SetTexture("glow_map", "glowing.png", MAT_TEXTURE_TYPE::ALBEDO);
```

### Instancing Shared Geometry

```cpp
std::vector<MeshInstance> instances;
for (size_t i = 0; i < COUNT; ++i) {
    auto meshCopy = baseMesh.Copy();     // Deep copy material, share mesh data
    meshCopy->material->uniqueProperty = values[i];
    instances.push_back(*meshCopy);
}
```

---

## Cross-References

| Term | See Also |
|------|----------|
| Vertex buffers | `A_Buffer_System.md` Section 4 |
| Shader uniform setting | `B_Shader_System.md` Section 3 |
| Debug markers/profiler | `E_Render_Command.md` Section 3 |
| Camera ray tracing | `D_Camera_System.md` Section 4 |
| PBR material properties | `F_Mesh_Material.md` Section 3 |
| Shadow mapping | `G_Render_Pass.md` Example 1 |

---

## Future Work Items (Pending)

The following modules identified but not yet documented in detail:

### Animation System
- Skeleton animation (`animation/Skeleton.h`)
- FABRIK inverse kinematics solver (`animation/FABRIKResolver.h`)  
- 2D/3D keyframe animation (`Animation2D.h`, `Animation3D.h`)

### Particle Systems
- GPU particle simulation (`particles/ParticleSystem3D.h`)
- Individual particle state structures (`Particle3D.h`)

### Platform Backends
- **Full OpenGL implementation docs** (~15 files in `platform/OpenGL/`)
- **Vulkan backend docs** (`platform/Vulkan/*.h`)

### Additional Components
- `Renderer3D.h` high-level 3D renderer API
- `VertexArray.h` vertex array management
- `GraphicsContext.h` window/context lifecycle

These can be documented following the established template pattern used above.

---

## Version Information

| Component | Version Date | Notes |
|-----------|--------------|-------|
| C++ Standard | 2019-11 | Visual Studio 2019 16.8+ |
| Graphics API | OpenGL 4.5 | Primary runtime target |
| Vulkan Support | Experimental | Feature parity TBD |
| Documentation Generator | Manual/Expert | Based on skill instructions |

---

*LongMarch Engine Renderer Documentation Summary - v1.0*
