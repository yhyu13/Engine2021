

I need to summarize this LongMarch Engine scene graph documentation. Let me extract the key technical concepts, architecture, and usage patterns.

## Summary

### **Architecture Overview**

**Scene Graph Subsystem** provides hierarchical 3D scene management, integrating:
- **Assimp-based** format imports (glTF, FBX, OBJ, BLEND)
- **Entity-Component System** (ECS) integration
- **Skeleton/animation** support for character rigs
- **PBR material** property extraction

---

### **Core Classes & Responsibilities**

| Component | Purpose | Key Data Structures |
|-----------|---------|---------------------|
| **Scene3DManager** | Scene loading orchestration | ResourceManager<Scene3DNode> |
| **Scene3DNode** | Scene node encapsulation | `meshTree` (hierarchical), `AnimationData` |
| **AssimpSceneObject** | Assimp file wrapper | `aiScene*` internal pointer |
| **AssimpHelper** | Format conversions | `Glm2Assimp`, `Assimp2Glm` |

---

### **Key Processing Pipeline**

```
Assimp Scene File
    ↓
AssimpSceneObject (async loading)
    ↓
Scene3DNode (RecurseLoad)
    ↓
Mesh/Material Creation + Transform
    ↓
Skeleton/Animation Detection
    ↓
ResourceManager Registration
```

**Transform Accumulation:** Inherited matrices are multiplied from parent to child during recursion—eliminating per-mesh reconstruction.

---

### **Material PBR Extraction Flow**

The subsystem extracts materials in this priority order:
1. GLTF PBR texture channels (albedo, metallic, roughness, normal, AO)
2. Default Assimp material properties (color diffuse, ambient, etc.)

---

### **Common Use Cases**

1. **Character Loading:** Load scene → attach to entity with `Scene3DCom`
2. **Instance Sharing:** Same scene loaded multiple times with shared meshes, different materials
3. **Runtime Modifications:** Batch material changes via `ModifyAllMaterial()`
4. **Scene Copying:** Deep-copy mesh data while material properties remain shared

---

### **Architecture Principles**

1. **Single Instance Management:** Singleton via static pattern
2. **Hierarchy-Aware Processing:** Maintains transformation state across tree
3. **Decoupled Geometry/Materials:** Meshes store only vertex/index data; materials are extracted separately
4. **Animation Bind Pre-computation:** Inverse bind transform LUTs reduce per-frame cost

---

### **Key Design Decisions Explained**

- **Smart pointers & RAII:** Prevents memory leaks, automatic cleanup on destruction
- **Template-based resource managers:** Uniform pattern for asset loading across different formats
- **Lazy loading callbacks:** `SetLoadFromFileFunc` enables hot-reloading without restarts
- **Const-correct hierarchy traversal:** Multiple `begin()`, `begin()`, `cbegin()` variants for different needs

---

### **Performance Considerations**

- ✅ **Cache-friendly traversal:** Mesh tree stored in-order for rendering optimizations
- ✅ **Minimal copies:** Shared_ptr used where independent instances needed
- ✅ **Compile-time options:** `constexpr` where appropriate
- ⚠️ **Potential bottlenecks:** Large scenes may require LOD, streaming, or skin optimization

---

### **Version & Dependencies**

- **C++:** C++20 (Visual Studio 2019+)
- **Graphics:** OpenGL 4.5+
- **Dependencies:** Assimp 5.0+
- **Generated:** March 2026

---

**This documentation is a high-level overview of a sophisticated 3D asset pipeline that seamlessly integrates game development (ECS), computer graphics (PBR, animations), and format flexibility.**



I need to visualize this scene graph architecture. Let me create both a text-based visual representation and ASCII diagrams to show the structure.

## ASCII Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                    LONGMARCH ENGINE                              │
│                    Scene Graph System                              │
└─────────────────────────────────────────────────────────────────┘
                              │
    ┌───────────────────────┼───────────────────────┐
    ▼                         ▼                         ▼
┌─────────────┐          ┌─────────────┐          ┌─────────────┐
│ ResourceManager│          │   ECS       │          │   Graphics  │
│  (Scene)      │          │  (Entities) │          │   (OpenGL)  │
├─────────────┤          ├─────────────┤          ├─────────────┤
│ • Assimp      │          │ • Entity    │          │ • Vertex    │
│ • FBX         │          │ • Mesh      │          │ • Index     │
│ • glTF        │          │ • Material  │          │ • Animation │
│ • OBJ         │          │ • Skeleton  │          │ • Light     │
└─────────────┘          └─────────────┘          └─────────────┘
     │                          │                          │
     │   SetLoadFromFileFunc   │   SetLoadFromFileFunc   │
     └──────────┬──────────────┘                         └───────────┘
                │                                               │
                ▼                                               ▼
    ┌──────────────────────────────────────────────────────────┐
    │                   ASSIMP LIBRARY                             │
    │  ┌─────────────────────────────────────────────────────┐ │
    │  │ aiScene*   aiNode*   aiMesh*      aiAnimation*      │ │
    │  │  ┌─────────────────────────────────────────────┐    │ │
    │  │  │ aiNode* ─┬─── aiBone* ─┐ ┌─── aiAnim* ─┐     │ │
    │  │  │  │           │         │ │                     │ │ │
    │  │  │  │ Transform │ Transform │ │ Animation Data    │ │ │
    │  │  │  │ (world)   │ (local)   │ │ - pose, quaternions │ │ │
    │  │  │  └────┬────┬────┘ └─────┬─────┘                 │ │
    │  │  │         │           │                              │ │
    │  │  └────┼────┼─────────┼───────┼───────────────────────┘ │
    │  └─────┼────┼─────────┼───────┼───────────────────────────┘ │
    │        │    │           │             │                         │
    │  ┌────┴────┐ ┌────┴────┐ ┌────────┐                     ┌─────┐
    │  │ aiScene*  │ │ aiMesh* │ │ aiMat  │                     │ SKELETON│
    │  └───────────┘ └───────────┘ └────────┘                     │
    │         ┌─────┴─────┐                                     │
    │         │ PBR Materials Extraction       │
    │         │ - Albedo, Metallic, Roughness │
    │         │ - Normals, AO maps            │
    └────────┴───────────────────────────────┘
```

---

## Detailed Class Hierarchy

```
┌─────────────────────────────────────────┐
│          SCENE3DManager                   │
├─────────────────────────────────────────┤
│  ┌─────────────────────────────────┐    │
│  │  GetInstance() → Singleton      │    │
│  └─────────────────────────────────┘    │
│         │                                     │
│         ▼                                     │
│  ┌─────────────────────────────────┐    │
│  │  LoadSceneNodeFromAssimp()      │    │
│  │  - Get AssimpSceneObject        │    │
│  │  - Create Scene3DNode            │    │
│  │  - RecurseLoad()                 │    │
│  │  - Register to ResourceManager    │    │
│  └─────────────────────────────────┘    │
│         │                                     │
│         ▼                                     │
│  ┌─────────────────────────────────┐    │
│  │  LoadSceneNodeToEntity()        │    │
│  │  - TryGet (async)               │    │
│  │  - Attach to Scene3DCom         │    │
│  └─────────────────────────────────┘    │
└─────────────────────────────────────────┘
```

---

## Entity-Component Registration Flow

```
┌─────────────────────────────────────────────────────────────────┐
│  SCENE NODE LOADING FLOW                                            │
└─────────────────────────────────────────────────────────────────┘

         LoadSceneNodeFromAssimp
                   │
                   ▼
       ┌─────────┐     ┌─────────┐
       │Assimp   │────▶│Scene3D  │
       │Scene      │     │ Node    │
       └────┬────┘     └────┬────┘
            │                   │
            │                   │
            ▼                   ▼
     ┌───────────┐   ┌───────────┐
   │ Mesh Tree   │   │ Materials   │
   │ {Mesh A,B}  │   │ {Mat1,Mat2} │
   └─────┬─────┘   └─────┬─────┘
         │                   │
         │   RecurseLoad
         ▼                   │
   ┌────────┐             ┌────────┐
   │ Bones   │◀──────────│Anim    │
   │ Skel    │             │Data    │
   └────────┘             └────────┘
```

---

## Material Property Extraction

```
┌─────────────────────────────────────────────────────┐
│                    MATERIAL EXTRACTION FLOW           │
└─────────────────────────────────────────────────────┘

         AI Material Data
           │
           │ Priority 1
           ▼
   ┌──────────────────┐
   │ GLTF PBR       │
   │ Texture Extracts │
   │                 │
   │ ┌──────────────┐ │
   │ │ Albedo       │ │
   │ │ Metallic     │ │
   │ │ Roughness    │ │
   │ │ Normal Map   │ │
   │ │ AO           │ │
   └───────┬───────┘ └────────┘
           │
           │ Priority 2
           ▼
   ┌──────────────────┐
   │ Default Assimp   │
   │ Color Diffuse    │
   │ Ambient        │
   └──────────────────┘
```

---

## Hierarchy Visualization

```
┌─────────────────────────────────────────────────────────────────────┐
│                           HIERARCHY TREE                                │
│  ┌─────────────┐                                                        │
│  │ Level 1:    │  ┌─────────────┐                                                        │
│  │  SceneNode  │  │ Level 2:      │                                                        │
│  └──────┬──────┘  │ Level 3:      │                                                        │
│          │          │ Level 4:      │                                                        │
│          │          └──┬─────────────┐                                                    │
│          └──────────────────────┼───────────┘                                                │
│                                   │                                                                │
│                          ┌──────┴──────┐                                                    │
│                          │ Level 5:      │                                                    │
│                          │ Level 6:      │                                                    │
│                          └─────────────┘                                                    │
└─────────────────────────────────────────────────────────────────────┘
```

---

## Data Structures Visual

```
┌────────────────────────────────────────────────────────────────────────┐
│                        SCENE3DNode Structure                                  │
├────────────────────────────────────────────────────────────────────────┤
│                                                                                │
│  ┌────────────────────────────────────────────────────────────────┐   │
│  │ SCENE3DNode                                                         │   │
│  │ Name: "player_knight"                                              │   │
│  │  │ ┌──────────────────────────────────────────────────────┐    │   │
│  │  │  meshTree (hierarchy):                                    │   │
│  │  │    ├─ MeshData("Mesh_A") (depth: 0)                       │   │
│  │  │    ├─ MeshData("Mesh_B") (depth: 1) ← transforms applied  │   │
│  │  │    └─ MeshData("Mesh_C") (depth: 2)                        │   │
│  │  │                                                         │   │
│  │  │  AnimationData:                                              │   │
│  │  │    └─ {                                          │   │
│  │  │       1. "bone_transform_LUT" (precomputed)            │   │
│  │  │       2. "bone_weighting" (Format 4 LUT)               │   │
│  │  │    }                                                     │   │
│  │  └──────────────────────────────────────────────────────┘   │
│  │  ┌──────────────────────────────────────────────────────┐    │   │
│  │  │ sceneNodeName: "player_knight"                            │   │
│  │  │  meshTree: {{"Mesh_A", ptr Mesh_A}, {"Mesh_B", ptr Mesh_B}}   │   │
│  │  │  empty(): false                                           │   │
│  │  └──────────────────────────────────────────────────────┘    │   │
│  └────────────────────────────────────────────────────────────────┘   │
│                                                                                │
└────────────────────────────────────────────────────────────────────────┘
```

---

## Memory Layout Example

```
┌─────────────────────────────────────────────────────────────────────┐
│                    SCENE3DNode Memory Layout                              │
│  ┌────────────────────────────────────────────────────────────────┐  │
│  │ Private Members:                                                   │  │
│  │   - sceneNodeName (string)                                         │  │
│  │   - meshTree: LongMarch_Vector<std::pair<uint32_t, Ptr>>           │  │
│  │   - animationData: AnimationData                                       │  │
│  └────────────────────────────────────────────────────────────────┘  │
│  ┌────────────────────────────────────────────────────────────────┐  │
│  │ Public/Managed Members (ECS):                                      │  │
│  │   - Scene3DCom (Component):                                      │  │
│  │     - VertexBuffer (VBO)                                          │  │
│  │     - IndexBuffer (IBO)                                           │  │
│  │     - AnimationData (AnimationBuffer)                              │  │
│  │     - LoadFromFileCallbacks                                        │  │
│  │   - MeshTree (for batching):                                      │  │
│  │     - Vector<Mesh*>                                                   │  │
│  └────────────────────────────────────────────────────────────────┘  │
│                                                                                │
│  Memory Hotspots:                                                       │
│  ┌─────────────────┐                                                   │
│  │ Vertex Data       │  (Most of VBO/IBO)                              │
│  │ Index Data        │  (Usually smaller but important)                │
│  └──────────┬──────┘                                                   │
│             │                                                              │
│             ▼                                                              │
│  ┌───────────┐                                                              │
│  │ PBR       │                                                              │
│  │ Texture     │                                                              │
│  └───────────┘                                                              │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Performance Characteristics

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     PATTERN RECOGNITION FOR OPTIMIZATION                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                                │
│  ┌──────────────────────┐                                                │
│  │ Performance Hotspot    │                                                │
│  │ • Matrix Multiplication│                                                │
│  │   per-frame              │                                                │
│  │                    ↓                    ↓                    ↓          │
│  │  ❌ Don't do this!           ✅ Do this!            ✅ Do this!        │
│  │   Matrix * Matrix *     Matrix * World * Vertex                    │
│  │   Matrix * Matrix *     Matrix * Local * Mesh                        │
│  │   Matrix * Matrix *     Matrix * Local * Mesh                        │
│  └──────────────────────┘                                                │
│                                                                                │
│  ┌──────────────────────┐                                                │
│  │ Performance Hotspot    │                                                │
│  │ • Object Creation      │                                                │
│  │   every frame/loop      │                                                │
│  │                    ↓                    ↓                    ↓          │
│  │  ❌ Don't do this!           ✅ Do this!            ✅ Do this!        │
│  │   new Mesh(); new Material()         shared_ptr<>                          │
│  │   new Animation();     │                                                │
│  └──────────────────────┘                                                │
│                                                                                │
│  ┌──────────────────────┐                                                │
│  │ Performance Hotspot    │                                                │
│  │ • Memory Access Pattern│                                                │
│  │   poor cache locality    │                                                │
│  │                    ↓                    ↓                    ↓          │
│  │  ❌ Don't do this!           ✅ Do this!            ✅ Do this!        │
│  │   str123456789ABCDEF     int32_t x = 1;    float4 normal   │
│  │   str123456789ABCDEF     vec3_t position = vec4(0,0,0,1);  │
│  └──────────────────────┘                                                │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## System Architecture Diagram

```
┌─────────────────────────────────────────────────────────────────────────┐
│                       LONGMARCH ENGINE ARCHITECTURE                           │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                                │
│  ┌─────────────────────────────────────────────────────────────────────┐ │
│  │                     MAIN PROCESSING PIPELINE                             │ │
│  │  ┌────────┐      ┌────────┐      ┌──────────┐      ┌──────────┐      │ │
│  │  │ Asset    │──→──┤ Scene  │──→──┤ Entity   │──→──┤ Renderer │      │
│  │  │  Load  │      │Graph   │      │Component │      │  GPU     │      │
│  │  └────┬───┘      └────┬───┘      └────┬─────┘      └────┬─────┘      │
│  │       │                 │                 │                  │           │
│  │       │   ResourceManager<Scene3DNode>       │   ECS          │
│  │       │           (Scene 3D Com)            │   (Entities)     │
│  │       │                                      │                  │           │
│  │       ▼                                      ▼                  ▼           │
│  │  ┌─────────────────────────────────────┐           │           │
│  │  │  RESOURCES                            │           │
│  │  │  • Meshes (VBO/IBO)                  │           │
│  │  │  • Materials (textures, shaders)     │           │
│  │  │  • Animations                          │           │
│  │  │  • Skeletons                           │           │
│  │  └─────────────────────────────────────┘           │           │
│  └─────────────────────────────────────────────────────┘           │
│                                                                                │
│  ┌─────────────────────────────────────────────────────────────────────┐ │
│  │                       RESOURCE MANAGER TEMPLATE                           │ │
│  │  ┌─────────────────────────────────────────────────────────────────┐ │
│  │  │ SetLoadFromFileFunc<AssetType> → [FILE] → AssetObject            │ │
│  │  └─────────────────────────────────────────────────────────────────┘ │
│  └─────────────────────────────────────────────────────────────────────┘ │
│                                                                                │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Component System Integration

```
┌─────────────────────────────────────────────────────────────────────────┐
│                       COMPONENT SYSTEM INTEGRATION                            │
│                                                                                │
│  ┌─────────────────────────────────────────────────────────────────────┐ │
│  │  SCENE NODE + COMPONENT = EMBODY                                      │ │
│  │  ┌─────────────────────────────────────────────────────────────────┐ │
│  │  │ SCENE3DNode Component (Scene 3D Com)                                 │ │
│  │  │  ┌─────────────────────────────────────────────────────────────┐ │ │
│  │  │  │ Entity Component System:                                        │ │
│  │  │  │   ┌─────────────────┐                                        │ │
│  │  │  │   │ Scene3DCom      │ ← Scene Node attached here               │ │
│  │  │  │   │                 │                                        │ │
│  │  │  │   │ • Meshes        │ → Mesh data                               │ │
│  │  │  │   │ • Materials     │ → Texture handles                           │ │
│  │  │  │   │ • Animations    │ → Animation buffers                         │ │
│  │  │  │   └─────────────────┘                                        │ │
│  │  │  └─────────────────────────────────────────────────────────────┘ │
│  │  └─────────────────────────────────────────────────────────────────────┘ │
│  └─────────────────────────────────────────────────────────────────────┘ │
│                                                                                 │
│  ┌─────────────────────────────────────────────────────────────────────┐ │
│  │              RENDERING FLOW (OpenGL)                                   │ │
│  │  ┌─────────────────────────────────────────────────────────────────┐ │ │
│  │  │ GLSL Shaders Used for:                                            │ │
│  │  │  - Vertex Shader                                                  │ │
│  │  │    * Position data (from VBO)                                      │ │
│  │  │    * Normal data (from VBO or texture)                             │ │
│  │  │    * Bone weight (Format 4 LUT)                                    │ │
│  │  └─────────────────────────────────────────────────────────────────┘ │ │
│  │  - Frame Buffer Rendering                                              │ │
│  │  - Depth testing                                                      │ │
│  │  - Blending                                                          │ │
│  │  └─────────────────────────────────────────────────────────────────┘ │ │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Visual Tree Visualization

```
┌─────────────────────────────────────────────────────────────────────────┐
│              SCENE GRAPH - HIERARCHY VIEW                                   │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                                │
│  ┌────────────────────────────────────────────────────────────────────┐ │
│  │                                                                      │ │
│  │                         SCENE3DNode "player"                           │ │
│  │  ┌──────────────────────────────────────────────────────────────┐  │ │
│  │  │                                                                      │ │
│  │  │ ┌────────────────────────────────────────────────────────────┐ │  │ │
│  │  │ │                   meshTree (in-order)                        │ │  │ │
│  │  │ │  ┌──────────┐ ┌──────────┐ ┌──────────┐                    │ │  │ │
│  │  │ │  Mesh A    │ │  Mesh B    │ │  Mesh C    │                    │ │  │ │
│  │  │ │ ┌────────┐ │ │ ┌────────┐ │ │ └────────┘                    │ │  │ │
│  │  │ │  Mesh D  │ │ │  Mesh E  │ │  Mesh F  │ └────────────────┘    │ │  │ │
│  │  │ │ └────────┘ │ │ └────────┘ │ └────────┘                        │ │  │ │
│  │  │ └──────────┬──┘ └──────────┘ └──────────┘ └────────────────────┘  │  │ │
│  │  │  ┌────────────┴────────────┐                                  │  │ │
│  │  │  │ Level 2 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 3 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 4 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 5 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 6 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 7 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 8 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 9 Nodes           │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 10 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 11 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 12 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 13 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 14 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 15 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 16 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 17 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 18 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 19 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
│  │  │ ┌────────────┴────────────┐                                  │  │ │
│  │  │ │ Level 20 Nodes          │                                  │  │ │
│  │  │ └────────────┬────────────┘                                  │  │ │
