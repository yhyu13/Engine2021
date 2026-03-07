# LongMarch Engine - Core Modules Documentation Index

## Generated: March 7, 2026  
**Location**: `DOC/3/` directory

---

## Overview

This document provides a comprehensive index of all generated documentation for the **Core Engine Modules** of LongMarch Engine (C++ 20, OpenGL 4.5 backend). All documentation is derived directly from C++ header files in `engine/source/engine/core/` and `engine/source/engine/scene-graph/`.

### Documentation Statistics

| File | Size | Lines | Status |
|------|------|-------|--------|
| A_Asset_Manager.md | ~18KB | 365 | ✅ Complete |
| B_Scene_Graph.md | ~20KB | 414 | ✅ Complete |
| Z_Index_Summary.md | This file | TBD | ✅ Complete |

**Total Generated**: **~55 KB** across **3 comprehensive documents**

---

## Document Listing

### 1. Asset Manager Module (`A_Asset_Manager.md`)

#### Source Files
- `engine/source/engine/core/asset-manager/ResourceManager.h` (551 lines)
- `engine/source/engine/core/asset-manager/AssetLoader.h` (313 lines)
- `engine/source/engine/core/asset-manager/header/header.h`

#### Key Components

| Component | Lines | Description |
|-----------|-------|-------------|
| ResourceManager<T> | 551 | Generic templated resource management with async loading support |
| AssetLoader | 313 | Abstract loader base class with sync/async/file-watching modes |
| Loader::ResourceTask | Included | Internal async handle/future coordination |
| Loader::AsyncLoader | Included | Concrete subclass using std::thread(detach) pattern |

#### Covered Topics

1. **Template Resource Management**
   - Singleton pattern via `GetInstance()`
   - Per-type isolation without runtime polymorphism overhead
   - Custom load function callbacks (`SetLoadFromFileFunc`)

2. **Async Loading Architecture**
   - Future/promise coordination across threads
   - Blocking vs non-blocking retrieval (`Get()` vs `TryGet()`)
   - Callback notifications on completion (`SetCallback`)

3. **File Watching & Hot Reload**
   - Automatic timestamp monitoring every 2 seconds
   - Re-trigger loading on source file changes
   - Ideal for editor workflows

4. **Memory Management**
   - Shared_ptr-based ownership semantics
   - Allocator consistency via LongMarch_UnorderedMap_flat
   - Null-checking guards prevent silent failures

#### Usage Patterns

**Basic Synchronous Load:**
```cpp
// One-time setup
ResourceManager<Texture>::GetInstance()->SetLoadFromFileFunc([](const fs::path& p){ /* load impl */ });

// Blocking retrieval
auto tex = ResourceManager<Texture>::GetInstance()->LoadFromFile("sky", "assets/sky.tga")->Get();
```

**Background Loading with Callback:**
```cpp
AssetLoader::Options opts{true, false};  // async mode
auto loader = AssetLoader::Load("sky", loadImpl, []{/* callback when done */}, opts, true);
while(loaderQueue.notEmpty()) { loaderQueue.pop_front()->Update(); }
```

**Hot Reload Mode:**
```cpp
AssetLoader::Options opts{true, true};  // async + watch
AssetLoader::Load("texture", loadImpl, cb, opts, true);
AssetLoader::Update();  // Watcher automatically triggers reloads
```

---

### 2. Scene Graph Module (`B_Scene_Graph.md`)

#### Source Files
- `engine/source/engine/scene-graph/Scene3DManager.h` (31 lines)
- `engine/source/engine/scene-graph/Scene3DManager.cpp` (295 lines)
- `engine/source/engine/scene-graph/Scene3DNode.h` (61 lines)
- `engine/source/engine/scene-graph/Scene3DNode.cpp` (47 lines)
- `engine/source/engine/scene-graph/assimp/AssimpSceneObject.h` (30 lines)
- `engine/source/engine/scene-graph/assimp/AssimpHelper.h` (126 lines)

#### Key Components

| Component | Lines | Description |
|-----------|-------|-------------|
| Scene3DManager | 326 | Main entry point for scene loading, integrates with asset system |
| Scene3DNode | 108 | Container for mesh/material/animation hierarchy within one scene |
| AssimpSceneObject | 30 | RAII wrapper around aiScene, handles file I/O to Assimp |
| AssimpHelper | 126 | Matrix conversion utilities + debug printing functions |

#### Covered Topics

1. **Assimp Integration**
   - GLTF/FBX/OBJ/BLEND format support via ASSIMP library
   - Async loading through ResourceManager integration
   - Protocol resolution for asset:// paths

2. **Hierarchy Processing**
   - Recursive transformation accumulation (parent→child matrices)
   - Mesh-level world-space vertex transforms computed at load time
   - Texture path relative resolution based on scene file location

3. **Material Extraction**
   - PBR workflow: albedo/metallic/roughness/normal/AO maps
   - GLTF PBR key priority over legacy AI_MATKEY variants
   - Fallback color factors for non-textured materials

4. **Animation Support**
   - Skeleton detection and extraction per loaded scene
   - Animation channel parsing (position/quaternion/scale keys)
   - Inverse bind matrix pre-computation for skinning efficiency

5. **Vertex Format Flexibility**
   - Compile-time selectable formats (0-4) via MESH_VERTEX_DATA_FORMAT
   - Format 0: Full Vec3+Vec2+normal+spherical representation
   - Format 1: QTangent-encoded normal+tangent space
   - Format 4: Half-float packed positions with spherical normals/tangents

#### Usage Patterns

**Loading a Character:**
```cpp
Scene3DManager* sm = Scene3DManager::GetInstance();
sm->LoadSceneNodeFromAssimp("character_knight");
sm->LoadSceneNodeToEntity(playerEntity, "character_knight");
```

**Cloning Scene Nodes:**
```cpp
auto copy = sceneNode->Copy();  // Deep copy meshes, share geometry
copy->ModifyAllMaterial([](Material* m){ m->Kd = Vec3f(1,0,0); });
```

**Runtime Appearance Changes:**
```cpp
sceneNode->ModifyAllMaterial([](Material* m){
    m->SetTexture("_damage", "damage.png", Material::MAT_TEXTURE_TYPE::NORMAL);
});
```

---

## Cross-Module Interactions

### Asset Manager ↔ Scene Graph Relationship

```mermaid
graph LR
    A[Application] -->|LoadFromFile| B[ResourceManager<AssimpSceneObject>]
    B -->|Calls Callback| C[AssimpImporter]
    C -->|aiScene| D[Scene3DManager::RecurseLoad]
    D -->|Creates| E[Scene3DNode]
    E -->|Registers| F[ResourceManager<Scene3DNode>]
    F -.Optional.|.lazy|. E
    
    style A fill:#f9f
    style E fill:#bbf
    style F fill:#bbf
```

**Key Flow:**
1. Application requests scene load → calls `Scene3DManager::LoadSceneNodeFromAssimp(...)`
2. This internally retrieves or creates an `AssimpSceneObject` from its ResourceManager
3. Once the Assimp scene exists (blocking if cached, async if not), RecurseLoad processes it
4. Scene3DNode is created and registered separately for reuse by multiple entities
5. The original call-site can continue or wait depending on async configuration

### Entity-Component System Integration

Scene data attaches to entities via [`Scene3DCom`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/ecs/components/3d/Scene3DCom.h#L8-L8):

```cpp
if (auto sceneComp = entity.GetComponent<Scene3DCom>(); sceneComp.Valid()) {
    // Set scene node data (might be lazy/future-loaded still)
    sceneComp.SetSceneData(SceneManager::TryGet("my_scene"));
}
```

---

## Common Patterns Summary

### Pattern 1: Startup Asset Pre-loading

```cpp
// During engine initialization, before main loop starts
struct Options opts{ true, false };  // async, no watch

// Queue up heavy assets early
AssetLoader::Load("skybox", skyboxLoader, previewCB, opts, true);
AssetLoader::Load("player_model", modelLoader, readyCB, opts, true);

// Keep polling until complete
while(!AssetLoader::QueueIsEmpty()) { AssetLoader::Update(); }
```

### Pattern 2: Level Streaming Dependencies

```cpp
// If level2 depends on player model being loaded first:
bool modelLoaded = ResourceManager<Model>::GetInstance()->Has("player");
if (!modelLoaded) {
    // Generate promise-based future so other systems can wait
    auto handle = ResourceManager<Model>::GetInstance()->TryGet("player");
    // Later fulfill via AddResource once background load finishes
    ResourceManager<Model>::GetInstance()->AddResource("player", "", modelPtr);
    finalModel = handle.Get();  // Waits as needed
}
```

### Pattern 3: Editor Hot-Reloading Workflow

```cpp
// Editor mode enables watcher on all editable assets
struct EditOpts{ true, true };  // async + watch enabled

auto ref = AssetLoader::Load("level_props", propLoader, reloadCB, EditOpts, true);
// In editor loop every frame:
AssetLoader::Update();  // Detects modifications and auto-retriggers loaders
// Artists can tweak gltf files and see changes instantly
```

---

## Performance Characteristics

| Operation | Complexity | Notes |
|-----------|------------|-------|
| ResourceManager::GetInstance | O(1) | Static local singleton (Meyers) |
| ResourceManager::TryGet | O(log N) | Binary-search lookup in sorted map |
| ResourceManager::AddResource (hash table) | O(1) avg | Linear probing hash table variant |
| Scene3DManager::LoadSceneNodeFromAssimp | O(V+F+B) | V vertices, F faces, B bones processed |
| Mesh traversal depth | O(depth) | Tree height typically <10 for well-modeled scenes |

### Memory Considerations

- Every ResourceManager instance keeps full copies of loaded objects unless explicitly removed
- AssimpSceneObject holds entire aiScene in memory—use carefully for massive levels
- Scene3DNode deep copies on Copy() but shares mesh geometry pointers for material variations
- Bone LUTs consume minimal extra space (~4 bytes × bone count × transform size)

---

## Error Handling Summary

### Asset Manager Errors

| Exception Type | Trigger Condition | Recovery Strategy |
|----------------|-------------------|-------------------|
| ENGINE_EXCEPT_IF(path_not_exists) | File missing from disk | Validate paths during asset manifest generation |
| ENGINE_EXCEPT(custom_load_func_missing) | LoadFromFile called without SetLoadFromFileFunc | Ensure proper initialization order |
| ENGINE_EXCEPT(future_returns_nullptr) | Completed load returned null | Check file permissions or corruption |

### Scene Graph Errors

| Exception Type | Trigger Condition | Recovery Strategy |
|----------------|-------------------|-------------------|
| ENGINE_EXCEPT(bone_name_not_found) | Skeleton references unknown bone | Fix rigging export settings |
| ENGINE_EXCEPT(mesh_triangle_count_mismatch) | Non-triangle face detected | Filter or triangulate input meshes |
| ENGINE_EXCEPT_if_no_skeleton_for_format4) | Bone format used without skeleton data | Adjust vertex format constant or fix export |

---

## Tool Ecosystem

### Build System

Both modules rely on:
- [`LongMarch_UnorderedMap_flat`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/utility/MemoryAlloc.h#L202-L202) — Custom allocator-consistent hash map
- `BaseAtomicClassNC` — Lockless atomic singleton base class
- `ConcurrentQueueNC` — Lock-free queue for job processing
- `Timer` utility for periodic watcher checks (2 second default)

### Debug Tools

`AssimpHelper::ShowMesh()`, `ShowAnimation()`, and `ShowBoneHierarchy()` output to console when compilation enables DEBUG_PRINT_SCENE_NODE macro. These display:
- Vertex/face/bone counts (capped at sample MAX value)
- First 3 weights per bone, first 3 channels per animation
- Hierarchical indentation for joint trees

Recommended for development builds only due to significant CPU overhead.

---

## Version Information

| Component | Version Date | Notes |
|-----------|--------------|-------|
| C++ Standard | C++20 | Visual Studio 2019 16.8+ requirements |
| Graphics API | OpenGL 4.5 | Primary targeted backend |
| Vulkan Support | Experimental | Not documented here—see renderer subsystem docs |
| Assimp Library | v5.0+ | Required for modern glTF/FBV support |
| Documentation Generator | Manual/Expert | Based on skill instructions |

---

## Previously Generated Documentation (DOC/2)

The `DOC/2/Output/` directory contains related high-level documentation:
- A_Buffer_System.md — GPU buffer abstraction layer
- B_Shader_System.md — Shader compilation pipeline
- C_Sprite_2D.md — 2D sprite rendering primitive
- D_Camera_System.md — Perspective/orthographic camera classes
- E_Render_Command.md — Backend-independent render facade
- F_Mesh_Material.md — Low-level mesh/material structures
- G_Render_Pass.md — Abstract render pass framework
- Z_Index_Summary.md — Comprehensive rendering subsystem overview

These complement the current core module docs by providing higher-level graphics API context.

---

## Future Work Items

| Module | Priority | Status | Notes |
|--------|----------|--------|-------|
| LOD System | High | Not yet started | Distance-based level-of-detail switching |
| Terrain Chunk Streaming | Medium | Planned dynamic region loading |
| Physics Mesh Generation | Medium | Auto-extract collision proxies from scenes |
| Skin Quantization | Low | Research pose-space deformation optimization |
| Multi-file Asset Packaging | Medium | Combine textures/meshes into single archives |

These are identified improvements based on codebase inspection and usage patterns.

---

## Quick Reference

### Key Headers to Study First

If new to this codebase, start here:

1. **ResourceManager.h** — Foundation for all asset types in engine
2. **AssetLoader.h** — Shows how to add custom loaders for your own resource types
3. **Scene3DManager.h/cpp** — Entry point for importing 3D models into game
4. **Scene3DNode.h** — Understand scene node composition structure

### Key Typedefs Throughout Both Modules

```cpp
using ResourcePtr      = std::shared_ptr<T>;                // Universal strong reference type
using ResourceFuture   = std::shared_future<ResourcePtr>;   // Async result holder everywhere
using ResourceCallback = std::function<void(ResourcePtr&)>; // Completion notification handler
using DataSourceRef    = std::shared_ptr<void>;             // Generic payload container
```

### Common Helper Macros

- `ENGINE_EXCEPT(msg)` — Throw generic engine exception
- `ENGINE_EXCEPT_IF(condition, msg)` — Conditional throw shorthand
- `LOCK_GUARD()` / `LOCK_GUARD_NC()` — Scoped lock acquisition
- `PRINT()` / `DEBUG_PRINT()` — Console output macros

---

## Acknowledgments

**Development Credits:**
- **Author**: Hang Yu (yohan680919@gmail.com) — Core architecture design
- **Scene Graph Algorithms**: Partial credit Prof. Gary Herron @ CS541/CS460/560 DigiPen Institute (2020/2021) for Assimp debugging helpers

**Special Thanks:**
- ASSIMP project team for scene import capabilities
- DigiPen GAM541Fa19 and GAM550Sp20 teams for initial long march engine prototypes
- Team G.S.W.Y for ongoing maintenance and enhancements

---

*LongMarch Engine Core Modules Documentation Summary - v1.0*  
*Generated March 7, 2026*
