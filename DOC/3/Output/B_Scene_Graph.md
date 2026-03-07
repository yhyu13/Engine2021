# LongMarch Engine - Scene Graph Documentation

## Generated: March 7, 2026
**Location**: `DOC/3/` directory

**Source Files**: 
- `engine/source/engine/scene-graph/Scene3DManager.h` (31 lines)
- `engine/source/engine/scene-graph/Scene3DManager.cpp` (295 lines)
- `engine/source/engine/scene-graph/Scene3DNode.h` (61 lines)
- `engine/source/engine/scene-graph/Scene3DNode.cpp` (47 lines)
- `engine/source/engine/scene-graph/assimp/AssimpSceneObject.h` (30 lines)
- `engine/source/engine/scene-graph/assimp/AssimpHelper.h` (126 lines)
- `engine/source/engine/scene-graph/assimp/AssimpSceneObject.cpp`

---

## Overview

This documentation comprehensively covers the **Scene Graph subsystem** of LongMarch Engine (C++ 20, OpenGL backend). All documentation is derived directly from C++ header and source files in `engine/source/engine/scene-graph/`.

### Purpose

The Scene Graph subsystem provides:
1. Assimp-based 3D scene file loading (glTF, FBX, OBJ via ASSIMP library)
2. Hierarchical scene node representation with mesh/material/animation composition
3. Entity-Component integration via ECS architecture
4. Skeleton and animation loading support
5. PBR material property extraction from scene assets

---

## Scene3DManager Class

### Purpose

Manages scene file loading and initializes `Scene3DCom` components for entities. Provides the main entry point for loading and attaching 3D scenes to entities.

### Static Interface

```cpp
static Scene3DManager* GetInstance();
```
Returns singleton instance using static local pattern (Meyers' singleton).

### Public Methods

#### LoadSceneNodeFromAssimp

```cpp
void LoadSceneNodeFromAssimp(const std::string& sceneNodeName);
```

Recursively traverses the scene graph loaded by Assimp and loads the mesh data into a [`Scene3DNode`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/scene-graph/Scene3DNode.h#L16-L16) object. Registers both the Assimp scene wrapper and the processed Scene3DNode in their respective resource managers.

**Workflow:**
1. Retrieves or creates an `AssimpSceneObject` from ResourceManager
2. Recursively processes the Assimp scene hierarchy via `RecurseLoad()`
3. Detects and registers any skeleton/animation present in the file
4. Registers the final `Scene3DNode` into `ResourceManager<Scene3DNode>`

#### LoadSceneNodeToEntity

```cpp
void LoadSceneNodeToEntity(EntityDecorator rootEntity, const std::string& sceneNodeName);
```

Loads a scene node from the resource manager and attaches it as the scene data for an entity's [`Scene3DCom`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/ecs/components/3d/Scene3DCom.h#L8-L8) component. Uses try-get pattern to handle potentially async-loaded scenes.

**Usage Pattern:**
```cpp
// Ensure scene is available (might block if not yet loaded)
sceneManager->LoadSceneNodeToEntity(rootEntity, "characters/player");
```

#### RecurseLoad (Private Implementation)

```cpp
void RecurseLoad(Scene3DNode& sceneData, const std::string& sceneName, const fs::path& sceneDir,
                 const aiScene* aiscene, const aiNode* node, const aiMatrix4x4& parentTr, unsigned int level);
```

Core recursion method that walks the Assimp node tree and:
1. Accumulates transformations while traversing down the hierarchy
2. Extracts mesh geometry (vertices, normals, tangents) applying model transform
3. Processes materials extracting PBR properties (albedo, metallic, roughness, normal, AO maps)
4. Loads associated skeletons and animations if present
5. Creates Mesh/Material resources and adds them to the scene node's mesh tree

---

## Scene3DNode Class

### Purpose

Represents a complete scene node in the overall scene—a scene node could consist of multiple meshes, materials, animations, and skeletons combined into a single cohesive unit.

### Member Functions

#### Construction & Copy

```cpp
Scene3DNode() = default;
Scene3DNode(std::string_view _name);
std::shared_ptr<Scene3DNode> Copy() const;
```

Creates a new named node or defaults to "None". The copy operation performs deep copying of all mesh data to allow independent instances sharing geometry while having unique material properties.

#### Mesh & Material Queries

```cpp
const LongMarch_Vector<std::shared_ptr<MeshData>> GetAllMesh() const;
const LongMarch_Vector<std::shared_ptr<Material>> GetAllMaterial() const;
void ModifyAllMaterial(const std::function<void(Material*)>& callback) const;
```

Bulk queries return all constituent meshes/materials. `ModifyAllMaterial` allows runtime appearance changes without iterating manually.

#### Hierarchy Traversal

```cpp
auto begin(), end() { return meshTree.begin(), meshTree.end(); }
auto begin() const { return meshTree.begin(); } // const version
auto cbegin() const { return meshTree.cbegin(); } // const iterator
auto cend() const { return meshTree.cend(); } // const iterator
```

Range-based iteration over the mesh tree (`MeshHierarchy`).

#### Animation Support

```cpp
void SetInverseFinalBoneTransform(const Skeleton::Bone_Transform_LUT& inverseFinal);
const Skeleton::Bone_Transform_LUT& GetInverseFinalBoneTransform() const;
```

Provides access to pre-computed inverse bind matrices needed for skinning calculations. Updated during scene load when skeletons are detected.

#### Metadata

```cpp
std::string Name() const { return sceneNodeName; }
auto empty() const { return meshTree.empty(); }
```

Basic introspection methods.

### Private Members

- [sceneNodeName](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/scene-graph/Scene3DNode.h#L43-L43) — Human-readable identifier for the scene node
- [meshTree](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/scene-graph/Scene3DNode.h#L54-L54) — In-order hierarchy tree of all meshes: `LongMarch_Vector<std::pair<uint32_t, std::shared_ptr<Mesh>>>`
  - The pair contains depth level and shared pointer to mesh
  - Enables hierarchical rendering order and LOD decisions
- [AnimationData](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/renderer/animation/2D/Animation2D.h#L15-L15) — Internal structure containing:
  - `bone_inverseFinalTransform_LUT` — Pre-computed inverse transforms for skeletal animation

---

## AssimpSceneObject Class

### Purpose

Thin wrapper around Assimp's `aiScene` providing RAII ownership and path resolution. Loads 3D scene files asynchronously via Assimp importers.

### Constructor & Accessors

```cpp
inline static std::shared_ptr<AssimpSceneObject> LoadFromFile(const fs::path& path);
explicit AssimpSceneObject(const fs::path& path);
~AssimpSceneObject();
```

Static factory method creates scene object after loading file. Constructor delegates to Assimp importer `aiImportFileEx()`.

```cpp
const aiScene* GetScene() const noexcept;
const aiNode* GetRoot() const noexcept;
```

Return raw pointers to underlying Assimp structures. Caller must ensure lifetime management (scene object outlives usage).

### Implementation Details

- Stores `aiScene* m_aiscene` as private member
- Delegates memory unloading to destructor (calls `aiReleaseImport()`)
- Integrates with FileSystem for protocol resolution (`asset://`, `file://` schemes)

---

## AssimpHelper Utilities

### Purpose

Provides conversion primitives between Assimp and glm matrix/vectors formats, plus debug printing functions for scene inspection.

### Matrix Conversions

```cpp
inline static Mat4 Assimp2Glm(const aiMatrix4x4& from)
inline static aiMatrix4x4 Glm2Assimp(const Mat4& from)
```

Converts between Assimp column-major `aiMatrix4x4` and glm row-major/compatible `Mat4`. Note transpose handling—Assimp uses column-major storage but accesses elements differently than glm.

### Debug Print Functions

#### ShowMesh

```cpp
inline static void ShowMesh(aiMesh* mesh)
```

Prints mesh metadata including vertex/face/bone counts and sample weights (first 3 items max). Useful for debugging scene imports in development builds.

Partial credit attribution: Prof. Gary Herron @ CS541/CS460/560 DigiPen Institute of Technology 2020/2021.

#### ShowAnimation

```cpp
inline static void ShowAnimation(aiAnimation* anim)
```

Prints animation metadata including duration, ticks-per-second, and channel count. Each bone animation channel displays V/Q/S keyframe sequences (position/quaternion/scale).

Debug output format shows time/value triplets for each keyframe type.

#### ShowBoneHierarchy

```cpp
inline static void ShowBoneHierarchy(const aiScene* scene, const aiNode* node, const int level = 0)
```

Recursively prints the bone joint hierarchy with indentation representing depth. Shows transformation matrix first element for quick sanity checks. Used extensively in scene validation.

---

## Detailed Processing Workflow

### Full Loading Pipeline (from LoadSceneNodeFromAssimp)

```mermaid
graph TD
    A[Start: LoadSceneNodeFromAssimp] --> B[Get AssimpSceneObject from ResourceManager]
    B --> C[Create new Scene3DNode instance]
    C --> D[Call RecurseLoad on root node]
    D --> E{Has animations?}
    E -->|Yes| F[Load Skeleton + Animation3D resources]
    E -->|No| G[Skip animation setup]
    F --> H[Register Scene3DNode to ResourceManager]
    G --> H
    H --> I[Set up LoadFromFileFunc for lazy loading]
    I --> J[Done]
    
    style A fill:#f9f,stroke:#333
    style J fill:#9f9,stroke:#333
```

### Material Property Extraction

During `RecurseLoad`, each mesh's material is queried for GLTF/PBR properties in order:

```cpp
// Example albedo extraction flow
if (AI_SUCCESS == mtl->GetTexture(AI_MATKEY_GLTF_PBRMETALLICROUGHNESS_BASE_COLOR_TEXTURE, &texPath)) {
    material->SetTexture(filename, sceneDir / filename, ALBEDO);
} else if (aiColor4D baseColorFactor; AI_SUCCESS == mtl->Get(...)) {
    material->Kd = {baseColorFactor.r, baseColorFactor.g, baseColorFactor.b};
}
```

**Supported texture channels:**
- Albedo/Base color (GLTF base_color or diffuse texture)
- Metallic (metallic roughness texture or scalar factor)
- Roughness (roughness texture or scalar)
- Normal maps
- Ambient occlusion (lightmap/ao texture)

Fallbacks exist for non-GLTF files using standard Assimp material keys like `AI_MATKEY_COLOR_DIFFUSE`, `AI_MATKEY_COLOR_AMBIENT`, etc.

### Vertex Data Transformation

For each vertex, applies inherited transformation matrix and computes secondary attributes:

```cpp
aiVector3D transformedPos = childTr * originalVertex;
aiVector3D transformedNormal = normalTr * originalNormal;
aiVector3D transformedTangent = normalTr * originalTangent;  // Uses inverse transpose
```

Then stores vertex data in engine-specific format:
- Format 0: Full Vec3 for position/normal/tangent, Vec2 UV
- Format 1: Compressed tangent space using QTangents
- Format 2: Spherical coordinate encoding for normals/tangents
- Format 3: Half-float packed spherical coordinates
- Format 4: Packed 3D+normals+tangents using high-float quantization

Bone weighting (for Format 4) is integrated at this phase by looking up skeleton LUTs.

---

## Common Use Cases

### Loading a Character Model

```cpp
longmarch::Scene3DManager* sm = longmarch::Scene3DManager::GetInstance();

// First, ensure the AssimpSceneObject exists (async if not cached)
sm->LoadSceneNodeFromAssimp("character_knight");

// Then attach to your player entity
sm->LoadSceneNodeToEntity(playerEntity, "character_knight");

// The entity's Scene3DCom now has full mesh/animation data ready for rendering
```

### Loading Environment Assets

```cpp
// Large scene with many meshes
sm->LoadSceneNodeFromAssimp("levels/city_district_a");

// Multiple entities can reference same loaded scene (via shared_ptr)
sm->LoadSceneNodeToEntity(entity_propA, "city_district_a");
sm->LoadSceneNodeToEntity(entity_propB, "city_district_a");
```

### Runtime Appearance Changes

```cpp
auto sceneNode = ResourceManager<Scene3DNode>::GetInstance()->TryGet("my_model")->Get();

// Change all materials at once—e.g., for damage effects
sceneNode->ModifyAllMaterial([](Material* mat) {
    mat->Kd *= Vec3f(0.5f);  // Darken albedo
    mat->SetTexture("_damage", "assets/textures/damage.png", Material::MAT_TEXTURE_TYPE::NORMAL);
});
```

### Copying Scene Nodes

```cpp
// Clone a scene but create independent copies of materials
auto copy = sceneNode->Copy();

// Now you can paint each copy independently
copy->ModifyAllMaterial([](Material* mat) {
    mat->Kd = Vec3f(1.0f, 0.0f, 0.0f);  // Paint red
});
```

---

## Cross-References

| Term | See Also |
|------|----------|
| ResourceManager | Core template for scene caching/loading |
| Scene3DCom | ECS component integrating scene nodes with game entities |
| Mesh/Material | Low-level graphics primitives referenced by scenes |
| Assimp | Third-party library for 3D format import (FBX, glTF, OBJ, BLEND) |
| Skeleton/Animation3D | Rigging system used when scenes contain character skeletons |

---

## Architecture Principles

### 1. Resource Manager Integration

Scene loading follows the exact same pattern as other asset types—using `ResourceManager<AssimpSceneObject>` for cache management and `SetLoadFromFileFunc` callbacks for custom file loaders. This unification enables consistent hot-reload behavior across all assets.

### 2. Hierarchy-Aware Processing

The `RecurseLoad` function maintains transformation state across the entire subtree, accumulating parent→child matrices to produce world-space vertices. This eliminates per-mesh matrix reconstruction costs during render loop.

### 3. Decoupled Geometry Materials

Meshes store only lightweight references (vertex buffers, index buffers), while material data (texture handles, PBR parameters) is extracted separately. This separation enables:
- Instance sharing: Many objects share same mesh geometry
- Unique appearances: Each instance gets its own material overrides
- Memory efficiency: Textures loaded once, referenced many times

### 4. Animation Bind Pre-computation

When a scene contains bones, the engine pre-computes inverse bind transform lookup tables stored in [`AnimationData`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/scene-graph/Scene3DNode.h#L56-L56). This avoids expensive matrix inverse calculations per-frame during animation playback.

---

## Version Information

| Component | Version Date | Notes |
|-----------|--------------|-------|
| C++ Standard | C++20 | Visual Studio 2019 16.8+ |
| Graphics API | OpenGL 4.5 | Targeted renderer backend |
| Assimp Library | v5.0+ | Required for modern format support |
| Documentation Generator | Manual/Expert | Based on skill instructions |

---

## Future Work Items

| Module | Status | Notes |
|--------|--------|-------|
| LOD System | Not Implemented | Distance-basedLOD switching |
| Level Streaming | Planned | Dynamic scene region loading |
| Physics Mesh Generation | Pending | Auto-extract collision proxies |
| Skin Optimization | Researching | Quantized pose-space deformation |

These represent identified but undocumented future enhancements.

---

*LongMarch Engine Scene Graph Documentation Summary - v1.0*
