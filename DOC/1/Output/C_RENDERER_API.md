# LongMarch Engine - Rendering System API Reference

## Table of Contents

1. [Renderer Subsystem Overview](#1-renderer-subsystem-overview)
2. [RendererAPI Interface](#2-rendererapi-interface)
3. [Texturing System](#3-texturing-system)
4. [Shaders](#4-shaders)
5. [Buffers and Vertex Data](#6-buffers-and-vertex-data)
6. [Framebuffers and Render Targets](#7-framebuffers-and-render-targets)
7. [Render Command Layer](#8-render-command-layer)
8. [Renderer 2D/3D](#9-renderer-2d3d)

---

## 1. Renderer Subsystem Overview

The rendering system in LongMarch Engine uses a plugin-based architecture supporting both OpenGL 4.5 and Vulkan backends through a unified `RendererAPI` interface. Core components include texturing, shading, buffers, framebuffers, and rendering pipelines.

### Architecture

```mermaid
graph TB
    subgraph "Application Layer"
        App[Game/Application]
        Editor[Editor Application]
    end
    
    subgraph "High-Level APIs"
        R2D[Renderer2D]
        R3D[Renderer3D]
        Deferred[DeferredRenderer3D]
        Forward[ForwardRenderer3D]
        Shadow[ShadowRenderer3D]
    end
    
    subgraph "Render Commands"
        RC[RenderCommand Layer]
    end
    
    subgraph "RendererAPI (Abstract)"
        RA[RendererAPI]
    end
    
    RA --> GLBackend
    RA --> VKBackend
    
    subgraph "OpenGL Backend"
        GLBackend[OpenGLRendererAPI]
        GLTexture[OpenGLTexture]
        GLShader[OpenGLShader]
        GLBuf[OpenGLBuffer]
        GLVA[OpenGLVertexArray]
    end
    
    subgraph "Vulkan Backend"
        VKBackend[VulkanRendererAPI]
        VKTexture[VulkanTexture]
        VKContext[VulkanContext]
    end
    
    App --> RC
    Editor --> RC
    
    RC --> GLBackend
    RC --> VKBackend
```

---

## 2. RendererAPI Interface

**Location**: `engine/source/engine/renderer/RendererAPI.h`

### Overview

Abstract base class that defines the unified rendering API surface. Backends implement these methods to target specific GPU APIs.

### Enum Types

| Type | Values | Description |
|------|--------|-------------|
| `API` | `None`, `OpenGL = 1`, `Vulkan = 2` | Active graphics API selection |
| `PolyMode` | `NONE`, `FILL`, `LINE` | Polygon fill mode |
| `CompareEnum` | `LESS`, `LEQUAL`, `EQUAL`, `NEQUAL`, `GEQUAL`, `GREATER`, `ALWAYS`, `NEVER` | Depth/stencil comparison operations |
| `DataTypeEnum` | `UNSIGNED_INT`, `UNSIGNED_SHORT` | Index data types |
| `BlendFuncEnum` | `ADDITION`, `MULTIPLICATION`, `ALPHA_BLEND_1`, `ALPHA_BLEND_2` | Blending function modes |
| `MemoryBarrierBitEnum` | `SHADER_STORAGE_BUFFER_BARRIER`, `SHADER_IMAGE_ACCESS_BARRIER`, `SHADER_TEXTURE_FETCH_BARRIER` | Memory barrier types |

### Pure Virtual Methods

#### Initialization & Cleanup

```cpp
virtual void Init() = 0;                                    // Initialize renderer context
```

#### Viewport Management

```cpp
virtual void SetViewport(uint32_t x, uint32_t y, 
                         uint32_t width, uint32_t height) = 0;
```

Sets the render viewport area. Coordinates are specified in framebuffer pixels.

#### Clearing

```cpp
virtual void SetClearColor(const glm::vec4& color) = 0;     // Configure clear color (ABGR order typically)
virtual void ClearColorOnly() = 0;                          // Clear color buffer only
virtual void ClearDepthOnly() = 0;                          // Clear depth buffer only
virtual void Clear() = 0;                                   // Clear all buffers
```

#### Drawing Primitives

```cpp
virtual void DrawTriangleIndexed(const std::shared_ptr<VertexArray>& vertexArray) = 0;
virtual void DrawLineIndexed(const std::shared_ptr<VertexArray>& vertexArray) = 0;
virtual void DrawTriangleIndexedInstanced(const std::shared_ptr<VertexArray>& vertexArray, uint32_t count) = 0;
virtual void DrawLineIndexedInstanced(const std::shared_ptr<VertexArray>& vertexArray, uint32_t count) = 0;

virtual void MultiDrawTriangleIndexedIndirect(
    const std::shared_ptr<VertexArray>& vertexArray,
    const std::shared_ptr<IndexedIndirectCommandBuffer>& commandBuffer
) = 0;      // Indirect draw from command buffer on GPU
```

#### Compute Shaders

```cpp
virtual void DispatchCompute(uint32_t num_groups_x, uint32_t num_groups_y, uint32_t num_groups_z) = 0;

// Place memory barriers between shader stages
virtual void PlaceMemoryBarrier(MemoryBarrierBitEnum e) = 0;
```

#### Polygon Modes

```cpp
virtual void PolyModeFill() = 0;                // Wireframe -> solid
virtual void PolyModeLine() = 0;                // Solid -> wireframe  
virtual void PolyLineWidth(uint32_t width) = 0;             // Set line thickness (for LINE mode)

virtual void PolyOffset(bool enabled, float factor, float units) = 0;  // Polygon offset bias
```

#### Framebuffer Manipulation

```cpp
virtual void BindDefaultFrameBuffer() = 0;      // Reset to window framebuffer
        
// Copy rendered data between framebuffers/textures
virtual void TransferColorBit(uint32_t src, uint32_t src_w, uint32_t src_h, 
                              uint32_t dest, uint32_t dest_w, uint32_t dest_h) = 0;

virtual void TransferColorBit(uint32_t src, uint32_t src_tex, uint32_t src_w, uint32_t src_h,
                              uint32_t dest, uint32_t dest_tex, uint32_t dest_w, uint32_t dest_h) = 0;

virtual void TransferDepthBit(uint32_t src, uint32_t src_w, uint32_t src_h,
                              uint32_t dest, uint32_t dest_w, uint32_t dest_h) = 0;

virtual void TransferStencilBit(uint32_t src, uint32_t src_w, uint32_t src_h,
                                uint32_t dest, uint32_t dest_w, uint32_t dest_h) = 0;
```

#### Reverse-Z Configuration

```cpp
virtual void Reverse_Z(bool b) = 0;             // Enable/disable reverse Z-depth buffering
```

Reverse-Z improves depth precision for large world spaces by mapping +infinity near zero.

#### Depth Testing

```cpp
virtual void DepthTest(bool enabled, bool write) = 0;   // Enable/disable depth test/writing
virtual void DepthFunc(CompareEnum e) = 0;              // Set comparison function
virtual void DepthClamp(bool enabled) = 0;              // Clamp fragment z to [-1, 1]
```

#### Stencil Testing

```cpp
virtual void StencilTest(bool enabled, bool write) = 0;     // Enable/disable stencil test
virtual void StencilFunc(CompareEnum e) = 0;                 // Stencil comparison function
```

#### Culling & Blending

```cpp
virtual void CullFace(bool enabled, bool front) = 0;    // Back/front/both-face culling
virtual void Blend(bool enabled) = 0;                    // Enable/disable alpha blending
virtual void BlendFunc(BlendFuncEnum e) = 0;             // Set blend operation mode
```

#### Debug Markers

```cpp
virtual void PushDebugMarker(const char* msg) = 0;       // Start labeled region for profilers
virtual void PopDebugMarker() = 0;                       // End debug region
```

### Static Accessors

```cpp
inline static API WhichAPI() { return s_eAPI; }           // Check which backend is active
```

---

## 3. Texturing System

**Location**: `engine/source/engine/renderer/Texture.h`

### Abstract Base: Texture

Abstract class defining texture interface. Backend-specific implementations handle GPU upload/comparison.

```cpp
class ENGINE_API Texture {
public:
    virtual ~Texture() = default;
    
    // Status queries
    virtual bool IsFloatType() const = 0;                   // HDR texture flag
    virtual uint32_t GetWidth() const = 0;                  // Texture dimensions
    virtual uint32_t GetHeight() const = 0;
    virtual uint32_t GetRenderTargetID() const = 0;         // FBO attachment ID
    virtual uint32_t GetMaxMipMapLevel() const = 0;         // Number of mip levels
    virtual uint32_t GetTextureRowCount() const = 0;        // Array layer count
    
    // Binding
    virtual void BindTexture(uint32_t slot) const = 0;      // Bind to sampler unit
    
    // Readback & export
    virtual void AttachToFrameBuffer() const = 0;           // Set as FBO texture target
    virtual void WriteToPNG(const fs::path& path) const = 0;    // Export as PNG
    virtual void WriteToHDR(const fs::path& path) const = 0;    // Export as OpenEXR
    virtual void ReadTexture(void* tex) const = 0;          // CPU readback
};
```

### Concrete Implementation: Texture2D

Singleton factory pattern for creating managed textures.

```cpp
class ENGINE_API Texture2D : public Texture {
public:
    struct Setting {
        uint32_t width = 1;
        uint32_t height = 1;
        uint32_t channels = 4;            // RGBA channels
        uint32_t mipmap_level = 0;
        bool has_mipmap = false;          // Auto-generate mipmaps?
        bool linear_filter = false;       // Linear sampling vs point sampling
        bool float_type = false;          // Use floating point format?
        void* input_data = nullptr;       // Initial pixel data (optional)
        int rows = 1;                      // For array textures
    };
    
    // Factory method: Create from parameter settings
    static std::shared_ptr<Texture2D> Create(Texture::Setting data);
    
    // Factory: Load image file using SOIL2 or internal loader
    static std::shared_ptr<Texture2D> LoadFromFile(const fs::path& path);
};
```

### Usage Example

```cpp
// Load from disk
auto diffuseTex = Texture2D::LoadFromFile("textures/diffuse.png");

// Create empty offscreen texture
Texture::Setting setting;
setting.width = 512;
setting.height = 512;
setting.channels = 4;
setting.linear_filter = true;
setting.has_mipmap = false;

auto fboTex = Texture2D::Create(setting);

// Later, attach to G-buffer during deferred pass
fboTex->AttachToFrameBuffer();

// Bind for shader
renderer->BindTexture(fboTex, 0);  // Slot 0 sampler
```

---

## 4. Shaders

**Location**: `engine/source/engine/renderer/Shader.h`

### Abstract Shader Class

Interface for programmable pipeline stages. Supports vertex+fragment or compute-only configurations.

```cpp
class ENGINE_API Shader {
public:
    virtual ~Shader() = default;
    
    // Pipeline binding
    virtual void Bind() const = 0;                    // Set as active shader program
    virtual void Unbind() const = 0;                  // Unset current shader
    
    // Uniform setting – type-specific variants
    virtual void SetInt(const std::string& name, int value) = 0;
    virtual void SetFloat(const std::string& name, float value) = 0;
    virtual void SetFloat2(const std::string& name, const glm::vec2& value) = 0;
    virtual void SetFloat3(const std::string& name, const Vec3f& value) = 0;
    virtual void SetFloat4(const std::string& name, const glm::vec4& value) = 0;
    virtual void SetMat3(const std::string& name, const glm::mat3& matrix) = 0;
    virtual void SetMat4(const std::string& name, const Mat4& matrix) = 0;
    
    // Array uniforms
    virtual void SetIntV(const std::string& name, int count, const int* value) = 0;
    virtual void SetFloat3V(const std::string& name, int count, const Vec3f* value) = 0;
    
    // Get compiled shader ID for inspection/validation
    virtual uint32_t GetShaderID() = 0;
    
    // Factories
    static std::shared_ptr<Shader> Create(
        const std::string& vertexShaderPath, 
        const std::string& fragmentShaderPath, 
        const std::string& geomtryShaderPath = "");     // Optional GS
    
    static std::shared_ptr<Shader> Create(const std::string& computeShaderPath);  // CS-only
};
```

### Compile-Time Considerations

- **GLSL shaders**: Compiled via OpenGL driver at runtime
- **SPIR-V shaders**: Pre-compiled Vulkan shaders loaded directly
- **Path parameters**: Automatically resolved via FileSystem protocols

### Uniform Naming Notes

Uniform names must match exactly what's declared in shader source:
```glsl
// GLSL vertex shader
layout(std140) uniform TransformUBO {
    mat4 model;
    mat4 view;
    mat4 projection;
} transforms;
    
// C++ code
shader->SetMat4("transforms.model", transformMatrix);
```

---

## 5. Buffers and Vertex Data

**Location**: `engine/source/engine/renderer/Buffer.h`

### Vertex Data Types

```cpp
enum class VertexDataType {
    None = 0, Float, Float2, Float3, Float4, Int, Int2, Int3, Int4, uInt, Bool,
    HFloat, HFloat2, HFloat3, HFloat4,  // Half-float formats (fp16 storage)
    NUM
};
```

### Vertex Buffer Element

Configurable element within vertex layout specifying:

```cpp
struct VertexBufferElement {
    std::string Name;                     // Human-readable identifier (e.g., "position")
    VertexDataType Type;                  // Data type enum
    uint32_t Diviser;                     // Instancing divisor (-1 for per-vertex)
    uint32_t Size;                        // Bytes per component
    uint32_t Offset;                      // Byte offset from start (auto-calculated)
    bool Normalized;                      // Integer→float normalization
};
```

### VertexBufferLayout

Container defining how vertices are laid out in GPU memory:

```cpp
class VertexBufferLayout {
public:
    VertexBufferLayout() {}
    VertexBufferLayout(const std::initializer_list<VertexBufferElement>& elements);
    
    inline uint32_t GetStride() const;                           // Stride per vertex (bytes)
    inline const std::vector<VertexBufferElement>& GetElements() const;  // Element definitions
    
    // Range-based iteration
    std::vector<VertexBufferElement>::iterator begin();
    std::vector<VertexBufferElement>::iterator end();
    std::vector<VertexBufferElement>::const_iterator begin() const;
    std::vector<VertexBufferElement>::const_iterator end() const;
    
private:
    void CalculateOffsetsAndStride();                            // Internal stride setup
    std::vector<VertexBufferElement> m_Elements;
    uint32_t m_Stride = 0;
};
```

**Usage:**
```cpp
VertexBufferLayout layout;
layout.m_elements.push_back({VertexDataType::Float3, "position"});  // xyz position
layout.m_elements.push_back({VertexDataType::Float3, "normal"});    // Surface normal
layout.m_elements.push_back({VertexDataType::Float2, "texcoord"});  // UV coordinates
// auto-offset calculation happens on construction

unsigned int stride = layout.GetStride();  // Now 3*4 + 3*4 + 2*4 = 32 bytes
```

### VertexBuffer (Index Buffer)

GPU-managed storage for vertex/index data streams:

```cpp
class VertexBuffer : public BaseDataBuffer {
public:
    // Upload/update data
    virtual void UpdateBufferData(const void* data, size_t count) = 0;
    virtual void UpdateBufferSubData(const void* data, size_t count, size_t write_offset) = 0;
    
    // Append/add more data without overwriting
    virtual void AppendBufferData(const std::shared_ptr<VertexBuffer>& read_buffer) = 0;
    virtual void AppendBufferData(const void* data, size_t count) = 0;
    
    // Copy data between buffers
    virtual void CopyBufferData(size_t write_offset, 
                               const std::shared_ptr<VertexBuffer>& read_buffer, 
                               size_t read_offset) = 0;
    
    // Access metadata
    virtual size_t GetCount() const = 0;          // Number of vertices stored
    virtual size_t GetCapacity() const = 0;       // Allocated capacity
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout& layout) = 0;
    
    // Binding
    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;
    
    static std::shared_ptr<VertexBuffer> Create(const void* data, size_t count);
};
```

### IndexBuffer

Unsigned integer buffer storing triangle indices:

```cpp
class IndexBuffer : public BaseDataBuffer {
public:
    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;
    
    virtual size_t GetCount() const = 0;          // Number of indices
    virtual size_t GetCapacity() const = 0;       // Capacity (elements)
    
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual void UpdateBufferSubData(const void* data, size_t count, size_t write_offset) = 0;
    
    virtual void AppendBufferData(const std::shared_ptr<IndexBuffer>& read_buffer) = 0;
    virtual void AppendBufferData(const void* data, size_t count) = 0;
    
    virtual void CopyBufferData(size_t write_offset,
                               const std::shared_ptr<IndexBuffer>& read_buffer,
                               size_t read_offset) = 0;
    
    inline void SetElementSize(size_t s);           // 4=uint32_t, 2=uint16_t
    inline size_t GetElementSize() const;
    
    static std::shared_ptr<IndexBuffer> Create(const void* data, size_t size, size_t elementSize);
};
```

### UniformBuffer (Push Constant替代)

Structured block for mutable data accessed from shaders (transform matrices, etc):

```cpp
class UniformBuffer : public BaseDataBuffer {
public:
    virtual void Bind(uint32_t slot) const = 0;     // UBO binding point N
    virtual void Unbind() const = 0;
    
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout& layout) = 0;
    
    // Direct GPU pointer for zero-copy access (end with End*Mapping)
    static void* GetUniformBufferMapping(size_t size, size_t offset);
    static void EndUniformBufferMapping();
    
    static std::shared_ptr<UniformBuffer> Create(const void* data, size_t size);
};
```

**Typical use case: Transform matrices in animation loop**

```cpp
struct PerMaterialCB {
    alignas(16) Mat4 world;         // 16 bytes
    alignas(16) Mat4 normalMatrix;  // 16 bytes padded
};

auto ubo = UniformBuffer::Create(nullptr, sizeof(PerMaterialCB));

// Zero-copy update inside render loop
while (gameRunning) {
    auto* pModel = reinterpret_cast<Mat4*>(UniformBuffer::GetUniformBufferMapping(sizeof(Mat4), 0));
    *pModel = characterNode.worldTransform;
    UniformBuffer::EndUniformBufferMapping();
    
    // Same frame, bind before draw
    ubo->Bind(0);
    glDrawArrays(...);
}
```

### ShaderStorageBuffer (SSBO)

Write-back buffer for compute shaders / geometry processing:

```cpp
class ShaderStorageBuffer : public BaseDataBuffer {
public:
    virtual void Bind(uint32_t slot) const = 0;     // SSBO binding point
    virtual void Unbind() const = 0;
    
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout& layout) = 0;
    
    // Mapped direct access for bulk GPU-to-GPU operations
    static void* GetShaderStorageBufferMapping(size_t size, size_t offset);
    static void EndShaderStorageBufferMapping();
    
    static std::shared_ptr<ShaderStorageBuffer> Create(const void* data, size_t size);
};
```

### Draw Indirect Commands

Buffer storing multiple draw calls on GPU for efficiency:

```cpp
struct DrawIndexedIndirectCommand {
    uint32_t indexCount;           // # vertices to fetch from IBO
    uint32_t instanceCount;        // How many copies to draw  
    uint32_t firstIndex;           // First index for this draw
    uint32_t baseVertex;           // Vertex offset in VBO
    uint32_t baseInstance;         // First instance ID for multi-instance draw
};

class IndexedIndirectCommandBuffer : public BaseDataBuffer {
public:
    virtual void Bind() const = 0;                    // Bind indirect buffer
    virtual void Unbind() const = 0;
    
    virtual size_t GetCapacity() const = 0;           // Num commands
    virtual size_t GetCount() const = 0;              // Currently filled count
    virtual size_t GetElementSize() const = 0;        // sizeof(DrawIndexedIndirectCommand)
    
    virtual void UpdateBufferData(const void* data, size_t size) = 0;  // CPU write command list
    
    static std::shared_ptr<IndexedIndirectCommandBuffer> Create(const void* data, size_t size);
};
```

---

## 6. Framebuffers and Render Targets

**Location**: `engine/source/engine/renderer/Buffer.h` (BaseTextureBuffer hierarchy)

### Render Target Interfaces

All render targets inherit from `BaseTextureBuffer`:

```cpp
class BaseTextureBuffer {
protected:
    uint32_t m_RendererID;           // GPU buffer/texture ID
    uint32_t m_RenderTargetID;       // FBO/render target ID
    uint32_t m_width;
    uint32_t m_height;
    
public:
    virtual void Bind() const;                // Default not-implemented
    virtual void Unbind() const;
    virtual void BindTexture(uint32_t slot);
    
    // Image access patterns for compute/shader reads
    virtual void BindImage(uint32_t slot, IMAGE_BIND_MODE mode) const;
    
    enum class IMAGE_BIND_MODE : uint32_t {
        EMPTY = 0,
        READ_ONLY,
        WRITE_ONLY,
        READ_WRITE,
        NUM
    };
    
    // Mipmap/array specific bindings
    virtual void BindMipMapLevel(uint32_t level) const;
    virtual void GenerateMipMapLevel() const;
    virtual void BindLayer(uint32_t slot) const;
    
    inline uint32_t GetRenderTargetID() const;
    inline Vec2u GetBufferSize() const;
};
```

### FrameBuffer (Offscreen Rendering)

Standard multi-input render target supporting multiple attachments:

```cpp
class FrameBuffer : public virtual BaseTextureBuffer {
public:
    enum class BUFFER_FORMAT {
        EMPTY = 0,
        UINT_R8,            // Single byte red → stencil
        UINT_RGBA8,         // Full-color 8-bit/schannel
        FLOAT_RGB16,        // RGB half-float
        FLOAT_RGBA16,       // RGBA16F FP16
        FLOAT32_R,          // 32-bit float depth/r
        NUM
    };
    
    static std::shared_ptr<FrameBuffer> Create(uint32_t width, uint32_t height, BUFFER_FORMAT format);
    
protected:
    BUFFER_FORMAT m_format;
};
```

**Use Case: Shadow Maps**
```cpp
auto shadowFB = FrameBuffer::Create(2048, 2048, FrameBuffer::UINT_R8);
shadowFB->AttachToFrameBuffer();  // Render to it
// After rendering depth-only scene
shadowFB->WriteToPNG("shadow_debug.png");  // Visualization
```

### ShadowBuffer (Shadow Map Specialization)

Optimized dual-purpose resource serving as light-space shadow map and PCF filter support:

```cpp
class ShadowBuffer : public virtual BaseTextureBuffer {
public:
    enum class SHADOW_MAP_TYPE {
        EMPTY = 0,
        BASIC,                          // Raw depth values (no filtering)
        BASIC_COMPARE,                  // Compare against fragment depth
        
        MOMENT4,                        // Variance shadows (PCSS approximation)
        MOMENT4_CUBE,
        
        ARRAY_BASIC,                    // Cascade CSM support
        ARRAY_COMPARE,
        ARRAY_MOMENT4,
        NUM
    };
    
    // Single cascade shadow map
    static std::shared_ptr<ShadowBuffer> Create(uint32_t width, uint32_t height, SHADOW_MAP_TYPE type);
    
    // PCF cascade support
    static std::shared_ptr<ShadowBuffer> CreateArray(
        uint32_t width, 
        uint32_t height, 
        uint32_t depth,   // Number cascades (2-6 typical)
        SHADOW_MAP_TYPE type);
    
    inline Vec3u GetArrayBufferSize() const;
    inline SHADOW_MAP_TYPE GetType() const;
    
protected:
    uint32_t m_depth;     // Cascade count or array layers
    SHADOW_MAP_TYPE m_type;
};
```

### SkyBoxBuffer

Cube map texture storage for environment mapping:

```cpp
class SkyBoxBuffer : public virtual BaseTextureBuffer {
public:
    enum class BUFFER_FORMAT {
        EMPTY = 0,
        FLOAT_RGB16,        // Compressed cube maps
        FLOAT32_RGB,        // Full-res HDR environment
        NUM
    };
    
    static std::shared_ptr<SkyBoxBuffer> Create(uint32_t width, uint32_t height, BUFFER_FORMAT type);
    
    inline uint32_t GetMaxMipMapLevel() const;
    inline BUFFER_FORMAT GetBufferFormat() const;
    
protected:
    uint32_t m_max_level;           // Mipmap chain depth
    BUFFER_FORMAT m_buffer_format;
};
```

### GBuffer (Deferred Lighting Target)

Multi-attachment render target for deferred shading pipelines:

```cpp
class GBuffer : public virtual BaseTextureBuffer {
public:
    enum class GBUFFER_TYPE : uint32_t {
        EMPTY = 0,
        DEFAULT,                        // Standard: depth, normal, albedo+emission, metalness+roughness
        THIN,                           // Simplified variant
        NUM
    };
    
    enum class GBUFFER_TEXTURE_TYPE : uint32_t {
        EMPTY = 0,
        DEPTH,                           // Depth buffer
        NORMAL,                          // Tangent-space normals
        VELOCITY,                        // Screen space velocity AA
        ALBEDO_EMSSIVE,                  // Color packed with emissive intensity
        BAKEDAO_METALLIC_ROUGHNESS,      // Ambient occlusion + metal/rough
        NUM
    };
    
    virtual uint32_t GetGBufferTexutureID(GBUFFER_TEXTURE_TYPE tex) const = 0;
    virtual void BindTextures(const std::vector<GBUFFER_TEXTURE_TYPE>& texToBind, uint32_t offset) const = 0;
    
    static std::shared_ptr<GBuffer> Create(uint32_t width, uint32_t height, GBUFFER_TYPE type);
};
```

**Accessing GBuffer:**
```cpp
auto gbuf = GBuffer::Create(1920, 1080, GBuffer::DEFAULT);

// In deferred pass
std::vector<GBuffer::GBUFFER_TEXTURE_TYPE> toBind = {
    GBuffer::DEPTH, 
    GBuffer::NORMAL, 
    GBuffer::ALBEDO_EMSSIVE
};
gbuf->BindTextures(toBind, 0);  // Bind slots starting at 0
```

### ComputeBuffer, VoxelBuffer

Specialized compute shader output targets:

```cpp
// General purpose compute shader output
class ComputeBuffer : public virtual BaseTextureBuffer {
public:
    enum class BUFFER_FORMAT : uint32_t {
        EMPTY = 0,
        FLOAT_RGBA16,
        FLOAT_RGBA32,
        NUM
    };
    static std::shared_ptr<ComputeBuffer> Create(uint32_t w, uint32_t h, BUFFER_FORMAT format);
};

// Voxel grid for voxel-based GI/pathfinding
class VoxelBuffer : public virtual BaseTextureBuffer {
public:
    enum class BUFFER_FORMAT {
        EMPTY = 0, UINT_R8, UINT_RGBA8, UINT_RGB10A2, UINT_RG16, UINT_R32UI, NUM
    };
    
    enum class BUFFER_TYPE {
        EMPTY = 0, STATIC_FLAG, ALBEDO, NORMAL, EMISSIVE, RADIANCE, RADIANCE_MIPMAP, NUM
    };
    
    virtual void BindImage(uint32_t slot, IMAGE_BIND_MODE mode, BUFFER_FORMAT format) const = 0;
    static std::shared_ptr<VoxelBuffer> Create(uint32_t w, uint32_t h, uint32_t d, BUFFER_TYPE type);
};
```

---

## 7. Render Command Layer

**Location**: `engine/source/engine/renderer/RenderCommand.h`

### Overview

Helper facade wrapping RendererAPI calls for ergonomic access. All state changes flow through here, avoiding backend-dependent code in application logic.

### Debug Scope Macros

Automatic scoped markers for profiling tools (Remotery/Nsight):

```cpp
#define GPU_DEBUG_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{x}
#define GPU_NAMED_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{#x}

struct ScopedDebugMarker {
    explicit ScopedDebugMarker(const char* msg) { s_RendererAPI->PushDebugMarker(msg); }
    ~ScopedDebugMarker() { s_RendererAPI->PopDebugMarker(); }
};
```

**Usage:**
```cpp
GPU_NAMED_SCOPE(shadow_pass_render)
renderShadowPass(lightViewProjection);
GPU_DEBUG_SCOPE("draw_all_voxels")
renderer->DrawAllVoxels();
```

### Render State Methods

Initialize renderer with specified API implementation:

```cpp
inline static void SetAPI(RendererAPI* api) { s_RendererAPI = api; }
inline static void Init();                              // Call once at startup
```

### Clear Operations

```cpp
inline static void SetClearColor(const glm::vec4& color) {
    s_RendererAPI->SetClearColor(color);
}

inline static void ClearColorOnly() {
    s_RendererAPI->ClearColorOnly();
}

inline static void ClearDepthOnly() {
    s_RendererAPI->ClearDepthOnly();
}

inline static void Clear() {
    s_RendererAPI->Clear();
}
```

### Drawing Commands

```cpp
inline static void DrawTriangleIndexed(const std::shared_ptr<VertexArray>& vertexArray);
inline static void DrawLineIndexed(const std::shared_ptr<VertexArray>& vertexArray);
inline static void DrawTriangleIndexedInstanced(const std::shared_ptr<VertexArray>& vertexArray, uint32_t count);
inline static void DrawLineIndexedInstanced(const std::shared_ptr<VertexArray>& vertexArray, uint32_t count);
inline static void MultiDrawTriangleIndexedIndirect(...);
```

### Compute Dispatch

```cpp
inline static void DispatchCompute(uint32_t num_groups_x, uint32_t num_groups_y, uint32_t num_groups_z) {
    s_RendererAPI->DispatchCompute(num_groups_x, num_groups_y, num_groups_z);
}
```

### Poly Mode & Offset

```cpp
inline static void PolyModeFill() { s_RendererAPI->PolyModeFill(); }
inline static void PolyModeLine() { s_RendererAPI->PolyModeLine(); }
inline static void PolyLineWidth(uint32_t width) { s_RendererAPI->PolyLineWidth(width); }
inline static void PolyOffset(bool enabled, float factor, float units) {
    s_RendererAPI->PolyOffset(enabled, factor, units);
}
```

### Framebuffer Transfer

```cpp
inline static void TransferColorBit(uint32_t src, uint32_t src_w, uint32_t src_h, uint32_t dest, uint32_t dest_w, uint32_t dest_h);
inline static void TransferDepthBit(uint32_t src, uint32_t src_w, uint32_t src_h, uint32_t dest, uint32_t dest_w, uint32_t dest_h);
inline static void TransferStencilBit(uint32_t src, uint32_t src_w, uint32_t src_h, uint32_t dest, uint32_t dest_w, uint32_t dest_h);
```

### Culling & Blending

```cpp
inline static void CullFace(bool enabled, bool front) = 0;
inline static void Blend(bool enabled);
inline static void BlendFunc(longmarch::RendererAPI::BlendFuncEnum e);
```

### Depth/Stencil Control

```cpp
inline static void DepthTest(bool test, bool write);
inline static void DepthFunc(CompareEnum e);
inline static void DepthClamp(bool enabled);
inline static void StencilTest(bool test, bool write);
inline static void StencilFunc(CompareEnum e);
```

---

## 8. Renderer 2D/3D

**Location**: `engine/source/engine/renderer/renderer/`

While individual implementations exist (`Renderer2D.h`, `Renderer3D.h`, `DeferredRenderer3D.h`, etc.), they follow consistent patterns implementing high-level rendering abstractions.

### Common Methods Across Renderers

```cpp
class Renderer2D : public BaseRenderer {
public:
    virtual void BeginScene(const Camera& camera) = 0;     // Setup 2D projection
    virtual void EndScene() = 0;
    
    virtual void Submit(const Quad& quad) = 0;           // Send primitives to GPU
    virtual void Submit(const Mesh& mesh) = 0;
    virtual void Submit(const SpriteBatch& batch) = 0;
    
    virtual void Flush() = 0;                             // Force immediate draw call
protected:
    std::unique_ptr<RendererAPI> m_api;
};
```

For detailed implementation references, see corresponding `.h` files in `renderer/renderer/`.

---

*Rendering System API Documentation - LongMarch Engine v1.0*
