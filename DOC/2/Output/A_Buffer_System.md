# LongMarch Engine - Buffer System Documentation

**Location**: `engine/source/engine/renderer/Buffer.h`  
**Line Count**: 489 lines

---

## Table of Contents

1. [Overview](#overview)
2. [Vertex Data Types](#vertex-data-types)
3. [VertexBufferLayout](#vertexbufferlayout)
4. [VertexBuffer](#vertexbuffer)
5. [IndexBuffer](#indexbuffer)
6. [UniformBuffer (UBO)](#uniformbuffer-ubo)
7. [ShaderStorageBuffer (SSBO)](#shaderstoragebuffer-ssbo)
8. [Draw Indirect Commands](#draw-indirect-commands)
9. [Usage Patterns](#usage-patterns)

---

## Overview

The Buffer system provides GPU-managed memory resources for rendering data streams. All buffer classes inherit from `BaseDataBuffer`, which stores the GPU resource handle (`m_RendererID`). The system supports:

- **Vertex buffers**: Per-vertex attribute streams (positions, normals, UVs)
- **Index buffers**: Triangle index lists
- **Uniform buffers**: Constant shader parameters (matrices, flags)
- **Shader storage buffers**: Large read/write blocks for compute shaders
- **Indirect command buffers**: Batch draw calls stored on GPU

---

## Vertex Data Types

```cpp
enum class VertexDataType {
    None = 0, 
    // Single-precision floating point
    Float,           // 4 bytes  (1 component)
    Float2,          // 8 bytes  (2 components)
    Float3,          // 12 bytes (3 components)
    Float4,          // 16 bytes (4 components)
    
    // Signed integers
    Int,             // 4 bytes
    Int2,            // 8 bytes
    Int3,            // 12 bytes
    Int4,            // 16 bytes
    
    // Unsigned integers
    uInt,            // 4 bytes
    
    // Booleans
    Bool,            // 1 byte
    
    // Half-float (fp16 storage)
    HFloat,          // 2 bytes
    HFloat2,         // 4 bytes
    HFloat3,         // 6 bytes
    HFloat4,         // 8 bytes
    
    NUM              // Total count
};
```

**Component Sizes:**
| Type | Size per Component | Total Size | Use Case |
|------|-------------------|------------|----------|
| Float | 4 bytes | 4-16B | Position, normal vectors |
| HFloat | 2 bytes | 2-8B | Tangent, color packed |
| Int/uInt | 4 bytes | 4-16B | Integer IDs, bone indices |
| Bool | 1 byte | 1B | Flags, masks |

---

## VertexBufferLayout

Defines vertex attribute layout for interleaved or unrolled vertex streams. Automatically calculates offsets and stride when constructed with an initializer list.

```cpp
struct VertexBufferElement {
    std::string Name;        // Human-readable identifier
                             // Examples: "position", "normal", "texcoord"
    VertexDataType Type;     // Data type enum
    uint32_t Diviser;        // Instancing divisor (-1 = per-vertex, >=0 = instanced)
    uint32_t Size;           // Bytes per component (auto-calculated)
    uint32_t Offset;         // Byte offset from start (auto-calculated)
    bool Normalized;         // Integer→float normalization flag
};
```

### VertexBufferLayout Class

```cpp
class VertexBufferLayout {
public:
    VertexBufferLayout() {}
    VertexBufferLayout(std::initializer_list<VertexBufferElement> elements);
    
    // Accessor methods
    inline uint32_t GetStride() const;                    // Total bytes per vertex
    inline const std::vector<VertexBufferElement>& GetElements() const;
    
    // Iterators for direct element access
    std::vector<VertexBufferElement>::iterator begin();
    std::vector<VertexBufferElement>::iterator end();
    std::vector<VertexBufferElement>::const_iterator begin() const;
    std::vector<VertexBufferElement>::const_iterator end() const;

private:
    void CalculateOffsetsAndStride();  // Internal helper after construction
    std::vector<VertexBufferElement> m_Elements;
    uint32_t m_Stride = 0;
};
```

### Layout Construction Example

```cpp
// Define vertex attributes in order
VertexBufferLayout layout;
layout.AddElement(VertexDataType::Float3, "a_Position");   // xyz position (12 bytes)
layout.AddElement(VertexDataType::Float3, "a_Normal");     // Surface normal (12 bytes)
layout.AddElement(VertexDataType::Float2, "a_TexCoord");   // UV coordinates (8 bytes)
layout.AddElement(VertexDataType::Float4, "a_Tangent");    // Tangent vector (16 bytes)

// After construction, auto-calculate:
// - a_Position: offset=0
// - a_Normal: offset=12
// - a_TexCoord: offset=24
// - a_Tangent: offset=32
// - Total stride: 48 bytes
unsigned int stride = layout.GetStride();  // Returns 48
```

---

## VertexBuffer

Uploadable GPU-managed stream buffer for vertex attributes. Supports full update and partial sub-data modifications.

```cpp
class VertexBuffer : public BaseDataBuffer {
public:
    virtual ~VertexBuffer() = default;
    
    /**
     * @brief Upload/update entire buffer contents
     * @param data Raw pointer to vertex data (CPU RAM)
     * @param count Number of vertices
     */
    virtual void UpdateBufferData(const void* data, size_t count) = 0;
    
    /**
     * @brief Partial buffer update (efficient for small changes)
     * @param data Pointer to modification data
     * @param count Number of vertices being modified
     * @param write_offset Starting vertex index
     */
    virtual void UpdateBufferSubData(const void* data, size_t count, 
                                     size_t write_offset) = 0;
    
    /**
     * @brief Append new vertices to buffer tail
     */
    virtual void AppendBufferData(const void* data, size_t count) = 0;
    virtual void AppendBufferData(const std::shared_ptr<VertexBuffer>& src) = 0;
    
    /**
     * @brief Copy data between buffers (zero-copy optimization)
     */
    virtual void CopyBufferData(size_t dst_offset,
                                const std::shared_ptr<VertexBuffer>& src,
                                size_t src_offset) = 0;
    
    // Metadata accessors
    virtual size_t GetCount() const = 0;           // Number of vertices stored
    virtual size_t GetCapacity() const = 0;        // Allocated capacity
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout&) = 0;
    
    // Binding state
    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;
    
    // Element size for indexing (default: 4 bytes = uint32_t)
    inline void SetElementSize(size_t s);
    inline size_t GetElementSize() const;
    
    // Factory method
    static std::shared_ptr<VertexBuffer> Create(const void* data, size_t count);
};
```

---

## IndexBuffer

Unsigned integer stream storing triangle/facet indices. Supports both 16-bit (uint16_t) and 32-bit (uint32_t) indexing modes.

```cpp
class IndexBuffer : public BaseDataBuffer {
public:
    virtual ~IndexBuffer() = default;
    
    // Binding control
    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;
    
    // Data management
    virtual size_t GetCount() const = 0;           // Number of indices
    virtual size_t GetCapacity() const = 0;        
    
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual void UpdateBufferSubData(const void* data, size_t count, 
                                     size_t write_offset) = 0;
    
    // Append/copy operations
    virtual void AppendBufferData(const std::shared_ptr<IndexBuffer>& src) = 0;
    virtual void AppendBufferData(const void* data, size_t count) = 0;
    virtual void CopyBufferData(size_t dst_offset,
                                const std::shared_ptr<IndexBuffer>& src,
                                size_t src_offset) = 0;
    
    // Element size control
    void SetElementSize(size_t s);                  // 2=16-bit, 4=32-bit
    size_t GetElementSize() const;
    
    // Factory
    static std::shared_ptr<IndexBuffer> Create(const void* data, size_t size,
                                                size_t elementSize);
};
```

---

## UniformBuffer (UBO)

Structured block for constant/shader-mutable parameters. Uses GLSL `uniform` blocks or SPIR-V push constants. Optimized for frequent updates (per-object transforms, light views).

```cpp
class UniformBuffer : public BaseDataBuffer {
public:
    /**
     * @brief Bind to UBO binding point N
     * @param slot Binding point index (0-NUBOSlots-1)
     */
    virtual void Bind(uint32_t slot) const = 0;
    virtual void Unbind() const = 0;
    
    // Standard buffer operations
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout&) = 0;
    
    /**
     * @brief Zero-copy mapping for immediate GPU modification
     * @warning Data invalidated until EndUniformBufferMapping() called
     * @param size Bytes to map
     * @param offset Start offset within buffer
     */
    static void* GetUniformBufferMapping(size_t size, size_t offset);
    static void EndUniformBufferMapping();           // Commit changes
    
    static std::shared_ptr<UniformBuffer> Create(
        const void* data,                           // Initial data (optional)
        size_t size                                 // Total buffer size
    );
};
```

### Typical Transform Matrix Use Case

```cpp
// Structure matching GLSL std140 alignment
struct PerMaterialCB {
    alignas(16) glm::mat4 world;             // Model matrix (16 bytes)
    alignas(16) glm::mat4 normalMatrix;      // Transpose inverse (16 bytes padded)
                                            // Total = 32 bytes
};

// Create uniform buffer
auto ubo = UniformBuffer::Create(nullptr, sizeof(PerMaterialCB));

// Zero-copy update pattern inside main loop
while (running) {
    // Map CPU-accessible range
    auto* pWorld = reinterpret_cast<glm::mat4*>(
        UniformBuffer::GetUniformBufferMapping(sizeof(glm::mat4), 0)
    );
    
    *pWorld = character.worldTransform;       // Write transform
    UniformBuffer::EndUniformBufferMapping(); // Commit to GPU
    
    // Bind before draw call
    ubo->Bind(0);                             // UBO slot 0
    renderer->DrawMesh(character.mesh);
}
```

---

## ShaderStorageBuffer (SSBO)

Write-back storage for compute shaders and geometry processing. Provides read/write GPU-to-GPU access without host round-trips.

```cpp
class ShaderStorageBuffer : public BaseDataBuffer {
public:
    virtual ~ShaderStorageBuffer() = default;
    
    // Standard interface
    virtual void Bind(uint32_t slot) const = 0;      // SSBO binding point
    virtual void Unbind() const = 0;
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    virtual const VertexBufferLayout& GetLayout() const = 0;
    virtual void SetLayout(const VertexBufferLayout&) = 0;
    
    // Mapped direct access
    static void* GetShaderStorageBufferMapping(size_t size, size_t offset);
    static void EndShaderStorageBufferMapping();
    
    static std::shared_ptr<ShaderStorageBuffer> Create(
        const void* data, size_t size
    );
};
```

### Compute Shader Integration

```glsl
// Compute shader example
layout(std430, binding = 0) buffer ParticleData {
    float positions[];    // Read/write particle state
    float velocities[];
};

// C++ code
auto ssbo = ShaderStorageBuffer::Create(
    particleData.data(),
    numParticles * sizeof(float) * 3
);

// Dispatch compute kernel
ComputeShader->Bind();
ssbo->Bind(0);
renderer->DispatchCompute(numGroupsX, numGroupsY, numGroupsZ);
```

---

## Draw Indirect Commands

Batch multi-draw operations stored entirely on GPU. Eliminates CPU-to-GPU command queue overhead for instanced draws.

```cpp
struct DrawIndexedIndirectCommand {
    uint32_t indexCount;          // # vertices to fetch from IBO
    uint32_t instanceCount;       // How many copies to draw  
    uint32_t firstIndex;          // First index for this draw in entire IBO
    uint32_t baseVertex;          // Vertex offset in VBO
    uint32_t baseInstance;        // First instance ID for multi-instance draw
};
```

### IndexedIndirectCommandBuffer

```cpp
class IndexedIndirectCommandBuffer : public BaseDataBuffer {
public:
    virtual ~IndexedIndirectCommandBuffer() = default;
    
    // Command binding
    virtual void Bind() const = 0;
    virtual void Unbind() const = 0;
    
    // Capacity management
    virtual size_t GetCapacity() const = 0;           // Maximum commands stored
    virtual size_t GetCount() const = 0;              // Currently active commands
    virtual size_t GetElementSize() const = 0;        // sizeof(DrawIndexedIndirectCommand)
    
    // CPU-write command buffer
    virtual void UpdateBufferData(const void* data, size_t size) = 0;
    
    static std::shared_ptr<IndexedIndirectCommandBuffer> Create(
        const void* data, size_t size
    );
};
```

### Multi-Draw Execution Flow

```cpp
// Create indirect command buffer (holds up to 1000 draw calls)
auto indirectBuf = IndexedIndirectCommandBuffer::Create(nullptr, 1000 * sizeof(DrawIndexedIndirectCommand));

// Fill on CPU (batch setup)
std::vector<DrawIndexedIndirectCommand> cmds;
for (int i = 0; i < 500; i++) {
    cmds.push_back({
        .indexCount = 36,
        .instanceCount = 1,
        .firstIndex = i * 36,
        .baseVertex = 0,
        .baseInstance = i
    });
}
indirectBuf->UpdateBufferData(cmds.data(), cmds.size() * sizeof(cmds[0]));

// Execute indirect draw
RendererAPI::MultiDrawTriangleIndexedIndirect(meshVA, indirectBuf);
```

---

## Usage Patterns

### Pattern 1: Mesh Creation

```cpp
// Define vertex format
// Position (x,y,z), Normal (x,y,z), Color (r,g,b,a)
std::vector<float> meshData{
    // Position     Normal       Color
    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 1.0f,
     // ... more vertices
};

// Create layout
VertexBufferLayout layout;
layout.AddElement(Float3, "a_Position");
layout.AddElement(Float3, "a_Normal");
layout.AddElement(Float4, "a_Color");

// Allocate GPU buffer
auto vbo = VertexBuffer::Create(meshData.data(), meshData.size() / 10);
vbo->SetLayout(layout);

// Create index buffer
std::vector<uint32_t> indices{
    0, 1, 2, 2, 3, 0  // Two triangles
};
auto ibo = IndexBuffer::Create(indices.data(), indices.size() * sizeof(uint32_t), 4);

// Create vertex array (binds VBO+IBO together)
auto va = VertexArray::Create();
va->AddVertexBuffer(vbo);
va->SetIndexBuffer(ibo);
```

### Pattern 2: Per-Object Transform Updates

```cpp
// Pre-create UBO pool for all objects (avoid allocation in runtime)
struct PerObjectBlock {
    alignas(16) glm::mat4 model;
    alignas(16) glm::mat4 normalMat;
};

std::vector<std::shared_ptr<UniformBuffer>> uboPool;
for (size_t i = 0; i < MAX_INSTANCES; i++) {
    uboPool.push_back(UniformBuffer::Create(nullptr, sizeof(PerObjectBlock)));
}

// In render loop
for (size_t i = 0; i < objects.size(); i++) {
    auto& obj = objects[i];
    
    // Zero-copy modify UBO content
    void* ctx = UniformBuffer::GetUniformBufferMapping(sizeof(PerObjectBlock), i * sizeof(PerObjectBlock));
    PerObjectBlock* block = reinterpret_cast<PerObjectBlock*>(ctx);
    
    block->model = obj.transform;
    block->normalMat = glm::transpose(glm::inverse(obj.transform));
    
    UniformBuffer::EndUniformBufferMapping();
    
    // Bind and draw
    uboPool[i]->Bind(i % MAX_UBO_SLOTS);
    shader->SetMat4("material.matrix", identity);  // Additional uniforms
    renderer->DrawMesh(obj.mesh, obj.vertexArray);
}
```

### Pattern 3: Dynamic Geometry (Instancing)

```cpp
// Create high-capacity vertex buffer
auto vbo = VertexBuffer::Create(nullptr, MAX_GEOMETRY_COUNT * 64);  // Empty initially
vbo->SetLayout(layout);

// Append chunks of new geometry
size_t currentCount = vbo->GetCount();
vbo->AppendBufferData(newVertices.data(), newVertexCount);

// Update vertex count metadata
unsigned int totalVerts = vbo->GetCount();

// Draw all geometry
RendererAPI::DrawTriangleIndexed(vertexArray);  // Draws 0..totalVerts-1
```

---

## Implementation Note

All buffer classes are implemented by backend-specific subclasses:
- **OpenGL**: OpenGLBuffer.cpp implements vertex/index/uniform/SSBO buffers using glBufferStorage()
- **Vulkan**: Vulkan-specific implementations use vkCreateBuffer/vkBindBufferMemory

The factory methods (`VertexBuffer::Create`, etc.) return polymorphic `std::shared_ptr<VertexBuffer>` that dispatches to the correct implementation based on active `RendererAPI`.

---

*Buffer System Documentation - LongMarch Engine v1.0*
