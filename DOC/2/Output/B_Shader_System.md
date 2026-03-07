# LongMarch Engine - Shader System Documentation

**Location**: `engine/source/engine/renderer/Shader.h`  
**Line Count**: 31 lines (interface definition)

---

## Table of Contents

1. [Overview](#overview)
2. [Shader Interface](#shader-interface)
3. [Uniform Setting Methods](#uniform-setting-methods)
4. [Factory Methods](#factory-methods)
5. [Backend Implementations](#backend-implementations)
6. [Usage Examples](#usage-examples)

---

## Overview

The Shader class provides a unified abstraction for GPU programmable pipeline stages. Supports both OpenGL GLSL shaders and Vulkan SPIR-V compiled shaders through backend-specific implementations (`OpenGLShader`, `VulkanShader`).

### Key Features
- **Dual-pipeline support**: Vertex+Fragment shader pipelines or Compute-only operations
- **Optional Geometry Shaders**: Optional GS stage for tessellation/post-processing
- **Strongly-typed uniforms**: Type-safe matrix/vector/int uniform setting
- **Path-based loading**: Automatic shader file resolution with asset protocol prefixes

---

## Shader Interface

```cpp
class ENGINE_API Shader {
public:
    virtual ~Shader() = default;
    
    /**
     * @brief Bind shader program as active
     */
    virtual void Bind() const = 0;
    
    /**
     * @brief Unset current shader program
     */
    virtual void Unbind() const = 0;
    
    // --- Uniform Setting Methods (see below) ---
    
    /**
     * @brief Get compiled shader program ID (for validation/debugging)
     */
    virtual uint32_t GetShaderID() = 0;
    
    // --- Factory Methods (see below) ---
};
```

---

## Uniform Setting Methods

All uniforms must match exactly what's declared in shader source code. Names are case-sensitive.

### Scalar Integers

```cpp
virtual void SetInt(const std::string& name, int value) = 0;
// Example: shader->SetInt("isDynamic", 1);
```

### Floating Point Values

```cpp
virtual void SetFloat(const std::string& name, float value) = 0;
virtual void SetFloat2(const std::string& name, const glm::vec2& value) = 0;
virtual void SetFloat3(const std::string& name, const Vec3f& value) = 0;
virtual void SetFloat4(const std::string& name, const glm::vec4& value) = 0;

// Usage examples:
shader->SetFloat("exposure", 1.75f);
shader->SetFloat3("lightDirection", glm::normalize(vec3(1.0f, -0.5f, 0.3f)));
shader->SetFloat4("fogColor", vec4(0.8f, 0.8f, 0.9f, 1.0f));
```

### Matrix Transforms

```cpp
virtual void SetMat3(const std::string& name, const glm::mat3& matrix) = 0;
virtual void SetMat4(const std::string& name, const Mat4& matrix) = 0;

// Typical use: transform matrices
shader->SetMat4("model", worldTransform);
shader->SetMat4("viewProjection", camera.viewProjection);
shader->SetMat3("normalMatrix", transpose(inverse(model))[[...GLM syntax omitted]]);
```

### Array Uniforms

For shader arrays like `uniform float values[5];`:

```cpp
/**
 * @param name Uniform array name
 * @param count Number of consecutive elements to set
 * @param value Pointer to contiguous C-array
 */
virtual void SetIntV(const std::string& name, int count, const int* value) = 0;
virtual void SetFloat3V(const std::string& name, int count, const Vec3f* value) = 0;

// Example C++ code
int lightIndices[] = {0, 1, 2, 3, 4};
shader->SetIntV("activeLightSlots", 5, lightIndices);

glm::vec3 colors[10] = {...};
shader->SetFloat3V("ambientColors", 10, colors);
```

---

## Factory Methods

Two overloaded factory methods for different shader configurations.

### Standard Pipeline (Vertex + Fragment + Optional Geometry)

```cpp
static std::shared_ptr<Shader> Create(
    const std::string& vertexShaderPath,      // Required
    const std::string& fragmentShaderPath,     // Required
    const std::string& geometryShaderPath = "" // Optional (empty string = no GS)
);

// Usage:
auto basicShader = Shader::Create(
    "shaders/basic.vert",
    "shaders/basic.frag"
);

auto tesselatedShader = Shader::Create(
    "shaders/tess.vert",
    "shaders/tess.geom",
    "shaders/tess.frag"
);
```

### Compute Shader Only

```cpp
static std::shared_ptr<Shader> Create(const std::string& computeShaderPath);

// Usage:
auto giCS = Shader::Create("kernels/gi_raytrace.comp");
auto particleCS = Shader::Create("kernels/particle_sim.comp.spv");  // Pre-compiled SPIRV
```

---

## Path Resolution & Compilation

### File Extensions Supported

| Backend | Extension Format | Source |
|---------|-----------------|--------|
| OpenGL | `.vert.glsl`, `.frag.glsl`, `.geom.glsl` | Human-readable GLSL ES/text |
| Vulkan | `.comp.spv`, `.vert.spv`, `.frag.spv` | Compiled SPIR-V binary |
| Both | `.vert`, `.frag`, `.comp` | Auto-detect by extension |

### Asset Protocol Prefix

Shaders can be loaded using engine's file protocol:

```cpp
// Absolute path style (works)
auto s1 = Shader::Create("$assets:shaders/lighting.vert", "$assets:shaders/lighting.frag");

// Relative to project root
auto s2 = Shader::Create("shaders/postprocess.vs.glsl", "shaders/postprocess.fs.glsl");
```

### Compilation Flow (OpenGL Backend)

1. Read shader source from filesystem
2. Parse extensions/profile directives (e.g., `#version 330 core`)
3. Compile via OpenGL API (`glCreateShader`, `glShaderSource`, `glCompileShader`)
4. Link into program object (`glCreateProgram`, `glAttachShader`, `glLinkProgram`)
5. Cache program ID for future binding

### SPIRV Loading (Vulkan Backend)

1. Read pre-compiled SPIR-V binary (`vkCreateShaderModule`)
2. Validate bytecode against capabilities
3. Create shader entry point descriptors
4. Combine modules into pipeline layout

---

## Implementation Classes

### OpenGLShader

Located at `platform/OpenGL/OpenGLShader.h/cpp` (~51 lines).

**Key Responsibilities:**
- GLSL/GLSL ES compilation and error diagnostics
- Uniform location caching (`glGetUniformLocation()` memoization)
- Program object management (`glUseProgram`)
- Support for geometry shaders, Tessellation shaders

### VulkanShader (Implied)

Located at `platform/Vulkan/VulkanShader.h` (structure only visible).

**Key Responsibilities:**
- SPIR-V binary loading and validation
- Descriptor set mapping for uniforms
- Pipeline layout generation
- Multiple shader stages combined into single pipeline

---

## Usage Examples

### Basic Rendering Shader

```cpp
// Load standard forward rendering shader
auto diffuseShader = Shader::Create(
    "$assets:shaders/diffuse_forward.vert.glsl",
    "$assets:shaders/diffuse_forward.frag.glsl"
);

diffuseShader->Bind();

// Set view/projection transforms (standard per-frame uniforms)
diffuseShader->SetMat4("u_Projection", camera.projection);
diffuseShader->SetMat4("u_View", camera.view);

// Per-object parameters
diffuseShader->SetMat4("u_Model", character.worldMatrix);

// Material properties
diffuseShader->SetInt("material.diffuseMapEnabled", 1);
diffiveShader->SetFloat("material.shininess", 32.0f);
diffuseShader->SetFloat3("material.specularColor", vec3(1.0f, 1.0f, 1.0f));

// Bind textures bound elsewhere
texture->BindTexture(0);  // Texture slot 0
diffuseShader->SetInt("u_DiffuseTexture", 0);  // Tell shader which slot

// Submit draw call
renderer->DrawMesh(character.mesh, character.vertexArray);
```

### Compute Shader for Particle Simulation

```cpp
// Load pre-compiled compute shader
auto simCS = Shader::Create("shaders/particle_sim.comp.spv");

simCS->Bind();

// Bind storage buffers for read/write
ssboPositions->Bind(0);  // SSBO slot 0
ssboVelocities->Bind(1);

// Dispatch computation
RendererAPI::DispatchCompute(
    numParticles / 64,   // X groups
    1,                   // Y (1D grid assumed)
    1                    // Z
);
```

### Multi-Light Setup with Array Uniforms

```glsl
// GLSL declaration
layout(std140) uniform LightBlock {
    mat4 lightViews[8];
    mat4 lightProjs[8];
    vec3 lightDirections[8];
    float intensities[8];
};
```

```cpp
// Set up to 8 lights in batch
std::array<mat4, MAX_LIGHTS> views;
std::array<mat4, MAX_LIGHTS> projs;
std::array<Vec3f, MAX_LIGHTS> dirs;
std::array<float, MAX_LIGHTS> ints;

// Populate light data
for (int i = 0; i < activeLights.size(); i++) {
    light = activeLights[i];
    views[i] = light.view;
    projs[i] = light.projection;
    dirs[i] = normalize(light.position);  // Simplified directional
    ints[i] = light.intensity;
}

lightShader->SetMat4V("lightViews", MAX_LIGHTS, views.data());
lightShader->SetMat4V("lightProjs", MAX_LIGHTS, projs.data());
lightShader->SetFloat3V("lightDirections", MAX_LIGHTS, dirs.data());
lightShader->SetFloatV("intensities", MAX_LIGHTS, ints.data());
```

---

## Error Handling

### Shader Compilation Errors

Both backends report compilation errors during `Create()` call:

```cpp
try {
    auto invalidShader = Shader::Create("shaders/broken.vert", "shaders/broken.frag");
    // ... load will throw exception if compilation fails
} catch (const ShaderCompilationException& e) {
    ERROR_PRINT("Shader compile failed: %s", e.what());
    // Recover: use fallback shader or skip rendering
}
```

### Validation Tips
- Always check return value of `Create()` (will be nullptr on failure)
- Use `GetShaderID()` to verify successful load (0 indicates error)
- Enable GL debug output before runtime for verbose GLSL diagnostics

---

## Performance Notes

### Binding Frequency
- Call `Bind()` once per frame before submitting all draw calls
- Group draws by shader material to minimize state changes

### Uniform Updates
- Prefer UBOs over individual `SetFloat` calls for per-object matrices
- Avoid calling setters after `Bind()` unless changing multiple uniforms together
- `GetIntV/setFloatV` efficient for array uniforms (single call vs N separate calls)

### Caching Strategy
- Keep active shader references instead of re-loading each frame
- Consider material system: cache `(ShaderID + UniformValues)` to determine draw grouping

---

*Shader System Documentation - LongMarch Engine v1.0*
