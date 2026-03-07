# LongMarch Engine - Mesh & Material System Documentation

**Locations**: 
- `mesh/Mesh.h` (38 lines)
- `mesh/MeshData.h` (153 lines)
- `material/Material.h` (55 lines)

---

## Table of Contents

1. [Overview](#overview)
2. [Mesh Structure](#mesh-structure)
3. [Material System](#material-system)
4. [Texture Management](#texture-management)
5. [Usage Examples](#usage-examples)

---

## Overview

The mesh and material subsystem separates geometry data from surface appearance properties for efficient rendering and asset management. The `Mesh` class bundles vertex buffers with associated material definition, while `Material` manages texturing parameters and PBR properties.

### Relationship Diagram

```mermaid
graph LR
    A[AssetLoader] --> B[Mesh]
    C[AssetLoader] --> D[Material]
    E[ResourceManager] --> F[Texture2D]
    
    Mesh -->|contains| G[MeshData]
    Mesh -->|contains| H[Material]
    Material -->|references| F
    
    subgraph "PBR Workflow"
        F -->|albedo| H
        F -->|normal| H
        F -->|metallic| H
        F -->|roughness| H
        F -->|AO| H
    end
```

---

## Mesh Structure

The `Mesh` struct is a lightweight container combining geometry and material reference without owning deep copies by default.

```cpp
struct Mesh {
    std::string meshName{ "None" };  // Optional debug/identification name
    
    // Shared ownership via smart pointers
    std::shared_ptr<MeshData> meshData;     // Vertex/index buffer container
    std::shared_ptr<Material> material;     // Surface appearance definition
    
    // --- Constructors ---
    Mesh();                                                    // Empty mesh
    explicitMesh(const std::string& _name);                    // Named mesh
    
    /**
     * @brief Copy method: duplicates meshData but creates independent material copy
     * @note Typical use case: shared geometry across multiple entities with unique materials
     */
    inline std::shared_ptr<Mesh> Copy() const;
    
    /**
     * @brief Submit draw call using internal meshData and material state
     */
    inline void Draw();
};
```

### Copy Semantics

When copying a `Mesh`:
- `meshData` pointer is **shallow copied** (both points to same GPU resource)
- `material` structure is **deep copied** (`MemoryManager::Make_shared<Material>(*material)`)
- Rationale: Multiple entities reuse the same mesh geometry efficiently, but may have distinct visual properties

---

## Material System

The `Material` class defines surface appearance for physically-based rendering (PBR) workflows. Supports albedo/diffuse color, normal mapping, metallic-roughness workflow, and ambient occlusion textures.

### Texture Types (PBR Workflow)

```cpp
enum class MAT_TEXTURE_TYPE : uint32_t {
    EMPTY = 0,              // Indicates no texture assigned
    ALBEDO,                 // Diffuse/color map (sRGB typically)
    NORMAL,                 // Tangent-space normal map (linear RGB)
    METALLIC,               // Metallic factor map (grayscale)
    ROUGHNESS,              // Roughness factor map (grayscale)
    BACKEDAO,              // Baked ambient occlusion
    NUM                     // Sentinel value
};
```

### Public API Interface

```cpp
class Material {
public:
    /**
     * @brief Initialize static placeholder texture (for null checks)
     */
    inline static void Init();
    
    /**
     * @brief Load entire material definition from file path (.mat or .json)
     */
    static std::shared_ptr<Material> LoadFromFile(const fs::path& path);
    
    /**
     * @brief Validate if texture handle contains valid non-null pointer
     */
    static bool IsTextureValid(const std::shared_ptr<Texture2D>& tex);

    /**
     * @brief Assign image file path to specific texture slot
     */
    void SetTexture(const std::string& name, const fs::path& filepath, 
                    Material::MAT_TEXTURE_TYPE type);
    
    /**
     * @brief Remove texture from specified slot
     */
    void UnsetTexture(Material::MAT_TEXTURE_TYPE type);
    
    /**
     * @brief Bind all configured textures to shader sampler units
     * @param textures_to_bind List of (slot_ID, texture_type) pairs
     */
    void BindAllTexture(std::initializer_list<std::pair<uint32_t, MAT_TEXTURE_TYPE>> textures_to_bind);
    void BindAllTexture(const LongMarch_Vector<std::pair<uint32_t, MAT_TEXTURE_TYPE>>& textures_to_bind);
};
```

### Texture Properties Container

Internal storage uses `ResourceManager` handles for async loading support:

```cpp
struct Textures {
    ResourceManager<Texture2D>::ResourceHandle albedo_texture;
    ResourceManager<Texture2D>::ResourceHandle normal_texture;  
    ResourceManager<Texture2D>::ResourceHandle metallic_texture;
    ResourceManager<Texture2D>::ResourceHandle roughness_texture;
    ResourceManager<Texture2D>::ResourceHandle ao_texture;      // Ambient Occlusion

    // Property checking helpers
    inline bool is_albedo_srgb() const;            // Returns true if albedo is not float format
    inline bool has_albedo() const;                // Checks if Albedo texture is loaded
    inline bool has_normal() const;                
    inline bool has_metallic() const;
    inline bool has_roughness() const;
    inline bool has_ao() const;
};
Textures;  // Member variable in Material class
```

### PBR Scalar Parameters

```cpp
Vec3f Kd{ Vec3f(.65) };       // Base diffuse color (default dark gray)
float alpha{ 1.0f };          // Opacity/transparent threshold
float metallic{ 0.5f };       // Metalness intensity (0=dielectric, 1=full metal)
float roughness{ .5f };       // Surface microfacet scatter (0=glossy, 1=matte)
bool emissive{ false };       // Self-luminous flag (ignores lighting)
```

---

## Usage Examples

### Loading Standard PBR Mesh

```cpp
// Asset loader resolves path via Filesystem protocol
fs::path assetPath = "$assets:modes/character/hero_mesh.mesh";

auto mesh = Mesh::LoadFromFile(assetPath);
std::string meshName = "Hero Character Body";

// Assign to scene entity
entity->SetMesh(mesh);
```

### Dynamic Material Updates at Runtime

```cpp
// Reference existing material from entity
auto mat = entity->GetMesh()->material;

// Update material properties on-the-fly
mat->Kd = Vec3f(1.0f, 0.0f, 0.0f);           // Turn red
mat->metallic = 1.0f;                         // Make fully metallic
mat->roughness = 0.1f;                        // Polished surface
mat->emissive = true;                         // Enable glowing effect

// Change texture dynamically
if (nightTime) {
    mat->SetTexture("glow_map", "$assets:textures/decorative_glow.png", 
                   MAT_TEXTURE_TYPE::ALBEDO);
} else {
    mat->UnsetTexture(MAT_TEXTURE_TYPE::ALBEDO);  // Disable glowing overlay
}
```

### Batch Binding in Shader Setup

```cpp
// Prepare uniform binding list matching shader expectations
std::vector<std::pair<uint32_t, MAT_TEXTURE_TYPE>> binds = {
    {0, MAT_TEXTURE_TYPE::ALBEDO},
    {1, MAT_TEXTURE_TYPE::NORMAL},
    {2, MAT_TEXTURE_TYPE::METALLIC},
    {3, MAT_TEXTURE_TYPE::ROUGHNESS},
    {4, MAT_TEXTURE_TYPE::BACKEDAO}
};

// Material handles binding internally
material->BindAllTexture(binds);

// In shader uniform block:
// layout(binding = 0) uniform sampler2D albedoTex;
// layout(binding = 1) uniform sampler2D normalTex;
// etc.
shader->Bind();
DrawScene();
```

### Instancing with Shared Geometry

```cpp
// Create shared mesh and individualized materials
MeshDataRef baseGeometry = MeshData::CreateFromFBX("$assets:base_model.fbx");

std::vector<std::shared_ptr<Material>> instanceMaterials;
for (int i = 0; i < COUNT; i++) {
    auto sharedMat = MemoryManager::Make_shared<Material>(*baseMaterial);
    sharedMat->SetUniqueID(i);  // Custom property per instance
    
    instanceMaterials.push_back(sharedMat);
}

// Create individual meshes reusing shared geo + per-material
std::vector<Mesh> instances;
for (size_t i = 0; i < COUNT; i++) {
    Mesh newMesh;
    newMesh.meshData = baseGeometry;                    // Shared!
    newMesh.material = instanceMaterials[i];            // Unique!
    instances.push_back(newMesh);
}
```

---

## Implementation Notes

### Texture Format Handling

- **Albedo maps**: Typically sRGB color space (gamma-correct)
- **Normal/metallic/roughness/AO**: Linear RGB (no gamma correction)
- Float-type textures indicated by `IsFloatType()` flag (HDR formats for GI/bloom pipelines)

### Placeholder Texture

Static single-instance `s_placeholder_Texture2D` ensures every `Material` has a fallback when querying properties. Initialized once via `Material::Init()` before any runtime use.

---

*Mesh & Material Documentation - LongMarch Engine v1.0*
