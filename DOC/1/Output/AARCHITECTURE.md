# LongMarch Engine - Architecture Documentation

## Overview

LongMarch Engine (Engine2021) is a C++ 20 graphics engine built on OpenGL 4.5 with Vulkan backend support. It features a modular architecture designed for real-time 3D rendering, game development, and editor tools.

---

## System Architecture

```mermaid
graph TB
    subgraph "Application Layer"
        Apps[Sample Applications]
        Editor[Editor Application]
    end

    subgraph "Core Services"
        Memory[MemoryManager]
        FileSystem[FileSystem]
        Logger[Logger]
        ServiceLocator[ServiceLocator]
        Profile[Instrumentor]
    end

    subgraph "Asset Management"
        AssetLoader[AssetLoader]
        ResourceManager[ResourceManager<T>]
    end

    subgraph "Rendering Pipeline"
        Renderer2D[Renderer2D]
        Renderer3D[Renderer3D]
        Shaders[Shader System]
        Textures[Texture System]
    end

    subgraph "Graphics Backends"
        OpenGL[OpenGL Renderer]
        Vulkan[Vulkan Renderer]
    end

    subgraph "Gameplay Systems"
        TileMap[TileMap System]
        PathFinder[PathFinder2DGrid]
        Audio[AudioManager]
        Animation[Skeleton Animation]
    end

    subgraph "External Libraries"
        Tileson[Tileson (TMX Maps)]
        JsonCpp[JSON CPP]
        Lua[Lua 5.4]
        SPDLOG[SPDLOG]
        Remotery[Remotery Profiling]
    end

    Apps --> CoreServices
    Editor --> CoreServices
    
    CoreServices --> AssetMgmt
    AssetMgmt --> RenderPipe
    
    RenderPipe --> GLBackend
    RenderPipe --> VKBackend
    
    RenderPipe --> Gameplay
    Gameplay --> External
```

### Component Dependencies

```mermaid
graph LR
    A[Application] --> B[EngineCore]
    B --> C[MemoryManager]
    B --> D[FileSystem]
    B --> E[Logger]
    B --> F[ResourceManager]
    
    F --> G[AssetLoader]
    G --> H[Tileson]
    G --> I[JsonCpp]
    G --> J[SOIL2]
    
    F --> K[Renderer API]
    K --> L[OpenGL]
    K --> M[Vulkan]
```

---

## Core Components

### 1. MemoryManagement

**Location**: `engine/source/engine/core/allocator/`

The custom memory management system based on segregated fit allocation with page-based memory pools.

#### Key Features
- **Block Allocation**: Segregated lists for block sizes: 8, 16, 24, 32B ... 960B
- **Page Size**: 4KB per memory page
- **Custom Allocators**: `Mallocator<T>` compatible STL allocator
- **Atomic Tracking**: Thread-safe allocation size counter (`CACHE_ALIGN std::atomic_size_t`)
- **Wrapper Functions**: `MemoryManager::Make_shared`, `Make_unique`, `New`, `Delete`

#### API Reference

##### MemoryManager Class

| Method | Signature | Description |
|--------|-----------|-------------|
| `Init()` | `static void Init()` | Initialize the memory manager subsystem |
| `Shutdown()` | `static void Shutdown()` | Shutdown and release all managed memory |
| `GetCurrentManagedMemory()` | `inline static size_t GetCurrentManagedMemory() noexcept` | Return current total allocated memory |
| `Make_shared<T>(...)` | `template<class T> shared_ptr<T> Make_shared(Arguments&&...)` | Create shared_ptr using custom allocator |
| `Make_unique<T>(...)` | `template<class T> unique_ptr<T> Make_unique(Arguments&&...)` | Create unique_ptr (uses std implementation) |
| `New<T>(...)` | `template<class T> T* New(Arguments&&...)` | Allocate object using custom allocator |
| `Delete<T>(p)` | `template<class T> void Delete(T* p)` | Destroy and deallocate object |
| `Allocate(size)` | `static void* Allocate(const size_t size)` | Raw memory allocation |
| `Free(p, size)` | `static void Free(void* p, const size_t size)` | Raw memory deallocation |

##### Mallocator Template

```cpp
template <class T>
struct Mallocator {
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    
    T* allocate(std::size_t n);           // Allocate n elements
    void deallocate(T* p, std::size_t n); // Deallocate n elements
};
```

##### Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `kBlockSizes[]` | `{8, 16, 24...960}` | Valid block size categories |
| `kPageSize` | `(1u << 12)` | 4KB memory page size |
| `kAlignment` | `(1u << 3)` | 8-byte alignment |
| `kMaxBlockSize` | `960` | Largest allocatable block |

---

### 2. File System

**Location**: `engine/source/engine/core/file-system/`

Protocol-based file abstraction layer supporting absolute path resolution and protocol registration.

#### Key Features
- **Protocol Support**: `$protocol:path` path resolution (e.g., `$assets:models/foo.obj`)
- **Absolute Path Resolution**: Converts relative paths to absolute
- **File Watching**: Monitors file changes via `last_write_time`
- **JSON Handling**: Built-in JSON file operations

---

### 3. Logging

**Location**: `engine/source/engine/core/logging/`

Dual logger system (Engine vs Application) using SPDLOG backend.

#### Macros

| Macro | Logger | Severity |
|-------|--------|----------|
| `ENGINE_TRACE(...)` | GetEngineLogger() | Trace |
| `ENGINE_INFO(...)` | GetEngineLogger() | Info |
| `ENGINE_DEBUG(...)` | GetEngineLogger() | Debug |
| `ENGINE_WARN(...)` | GetEngineErrorLogger() | Warning |
| `ENGINE_ERROR(...)` | GetEngineErrorLogger() | Error |
| `ENGINE_CRITICAL(...)` | GetEngineErrorLogger() | Critical |
| `APP_TRACE(...)` | GetApplicationLogger() | Trace |
| `APP_INFO(...)` | GetApplicationLogger() | Info |
| `APP_DEBUG(...)` | GetApplicationLogger() | Debug |
| `APP_WARN(...)` | GetApplicationErrorLogger() | Warning |
| `APP_ERROR(...)` | GetApplicationErrorLogger() | Error |
| `APP_CRITICAL(...)` | GetApplicationErrorLogger() | Critical |

---

### 4. Asset Loading System

**Location**: `engine/source/engine/core/asset-manager/`

Asynchronous asset loading framework with change detection and resource caching.

#### Architecture Flow

```mermaid
sequenceDiagram
    participant App as Application
    participant AL as AssetLoader
    participant RM as ResourceManager<T>
    participant FS as FileSystem
    participant Async as Thread Pool
    
    App->>AL: Load(path, callback, options)
    AL->>AL: Create Loader/<AsyncLoader>
    
    alt Synchronous
        AL->>FS: Read file contents
        AL->>AL: Callback(data)
        AL-->>App: Return LoaderRef
    else Asynchronous
        AL->>Async: Detach thread
        Async->>FS: Read file asynchronously
        Async->>AL: Set m_data
        AL-->>App: Return LoaderRef
        Note right of AL: Main thread polls IsLoaded()
        AL->>AL: Call mainThreadCallback(data)
    end
    
    AL->>RM: AddResource(name, path, data)
    RM-->>App: ResourceHandle
```

#### Core Classes

##### AssetLoader Class

| Method | Signature | Description |
|--------|-----------|-------------|
| `Load(path, asyncCB, options)` | `static LoaderRef Load(...)` | Synchronous load (no threading) |
| `Load(path, asyncCB, mainCB, options, managedAsync)` | `static LoaderRef Load(...)` | Asynchronous load with callbacks |
| `Update()` | `inline static void Update()` | Process async loader queue updates |
| `WaitForAll(waitList)` | `inline static void WaitForAll(Vector<LoaderRef>&)` | Block until all loaders complete |

##### Options Structure

```cpp
struct Options {
    bool Asynchronous{ false };  // Enable async loading
    bool Watch{ false };         // Enable file modification tracking
};
```

##### Loader Class (Base)

| Method | Description |
|--------|-------------|
| `Watch()` | Check if file has been modified (requires `Options::Watch = true`) |
| `Notify()` | Trigger load operation (implemented by subclass) |
| `Update()` | Post-load processing (implemented by subclass) |
| `IsLoaded()` | Returns whether asset has finished loading |

##### AsyncLoader Class

Inherited from `Loader`. Uses detached thread for loading with main-thread callback completion.

```cpp
class AsyncLoader final : public Loader {
public:
    virtual void Notify() override;       // Load in detached thread
    virtual void Update() override;       // Call mainThreadCallback when done
private:
    MainThreadCallBack m_mainThreadCallback;  // Called after load completes
};
```

##### ResourceManager<T> Class

Template-based resource cache with async support:

| Method | Description |
|--------|-------------|
| `GetInstance()` | Singleton accessor |
| `SetLoadFromFileFunc(func)` | Set custom deserialization function |
| `LoadFromFile(name, path)` | Synchronous load, blocks until complete |
| `LoadFromFileAsync(name, path)` | Asynchronous load with future return |
| `TryGet(name)` | Try getting resource, returns handle immediately |
| `Has(name)` | Check existence by name or path |
| `Remove(name)` | Remove resource by name/path |
| `RemoveAll()` | Clear all resources (preserves pending futures) |

#### ResourceTask Handle

```cpp
using ResourcePtr = std::shared_ptr<T>;
using ResourceFuture = std::shared_future<ResourcePtr>;

struct ResourceTask final : private BaseAtomicClass {
    [[nodiscard]] ResourcePtr TryGet();    // Non-blocking, may return nullptr
    [[nodiscard]] ResourcePtr Get();       // Blocking wait until ready
    operator bool() const;                 // Check validity
    void SetCallback(const ResourceCallback&);  // Persistent callback on success
};

struct ResourceHandle {
    ResourceTask* operator->() noexcept;   // Access underlying task
    operator ResourceTask() noexcept;      // Convert to task
};
```

---

### 5. Rendering System

**Backends**: OpenGL 4.5 / Vulkan (dual-backend support via RendererAPI pattern)

#### Component Structure

```mermaid
graph TB
    subgraph "Renderer API Layer"
        RendererAPI[RendererAPI Interface]
    end
    
    subgraph "Platform Implementations"
        OpenGL[OpenGLRendererAPI]
        Vulkan[VulkanRendererAPI]
    end
    
    subgraph "Core Rendering"
        Shader[Shader.h/.cpp]
        Texture[Texture.h/.cpp]
        Buffer[Buffer.h/.cpp]
        VA[VertexArray.h/.cpp]
        
        Mesh[Mesh]
        Camera[Camera Controllers]
    end
    
    subgraph "Render Passes"
        Pass3D[RenderPass3D]
        Shadow[ShadowPass3D]
        Scene[ScenePass3D]
    end
    
    RendererAPI --> OpenGL
    RendererAPI --> Vulkan
    
    Shader -.- OpenGL
    Shader -.- Vulkan
    Texture -.- OpenGL
    Texture -.- Vulkan
    
    Camera --> Pass3D
    Camera --> Shadow
    Pass3D --> Scene
```

#### Backend Abstraction Pattern

```cpp
// interface.hpp
namespace longmarch {
    class RendererAPI {
    public:
        virtual void Init() = 0;
        virtual void Cleanup() = 0;
        virtual void BeginFrame() = 0;
        virtual void EndFrame() = 0;
        // ... render commands
    };
}

// opengl_renderer_api.hpp
namespace longmarch {
    class OpenGLRendererAPI : public RendererAPI {
    public:
        void Init() override;
        void Cleanup() override;
        // OpenGL-specific implementations
    };
}

// vulkan_renderer_api.hpp
namespace longmarch {
    class VulkanRendererAPI : public RendererAPI {
    public:
        void Init() override;
        void Cleanup() override;
        // Vulkan-specific implementations
    };
}
```

#### Key Rendering Components

**Shader** (`engine/source/engine/renderer/shader/Shader.h`)
- GLSL/Vulkan SPIR-V shader compilation
- Uniform buffer binding and management
- Multi-language support (GLSL ES, standard GLSL, SPIR-V)

**Texture** (`engine/source/engine/renderer/Texture.h/.cpp`)
- 2D textures with mipmap support
- Texture formats: RGBA8, RGB8, etc.
- Platform-specific implementation (OpenGLTexture/VulkanTexture)

**Renderer2D/Renderer3D**
- Primitive rendering APIs
- Batch draw calls for performance
- Transformation projection management

---

### 6. Tile Map System

**Location**: `engine/source/engine/tilemap/`

TMX map parser integration via Tileson library.

#### Integration Pattern

```cpp
// TileMap.h
#include "tileson.h"
#include "ai/PathFinding/PathFinder2DGrid.h"

namespace longmarch {
    class TileMap {
    protected:
        typedef std::vector<std::vector<int>> TileGrid;
        typedef PathFinder2DGrid<PathFinderNode> GridPathFinder;
        
        tson::Tileson m_tileParser;
        tson::Map* m_map;
        TileGrid m_tileGrid;
        GridPathFinder m_pathFinder;
        SharedPtr<Texture2D> m_texturesheet; // Loaded via ResourceManager
    
    public:
        bool LoadFromFile(const fs::path& path);
        bool IsValid() const;
        int GetTileSize() const;
        // ... tile access methods
    };
}
```

#### Tileson Integration

Tileson provides:
- TMX file parsing (`tson::Tileson::parse()`)
- Tileset management
- Terrain/Wang code lookup
- Object layer access

---

### 7. Pathfinding System

**Location**: `engine/source/engine/ai/PathFinding/`

Grid-based 2D pathfinding implemented in `PathFinder2DGrid.h`.

#### Algorithms

| Algorithm | Complexity | Use Case |
|-----------|------------|----------|
| ASTAR | O(n log n) | Single-source single-target, weighted edges |
| ROY_FLOYD_WARSHALL | O(n³) | All-pairs shortest paths, small grids |

#### Basic Usage

```cpp
#include "ai/PathFinding/PathFinder2DGrid.h"

// Node definition must provide:
// - position (x, y) coordinates
// - g_score, h_score, f_score
// - parent pointer
// - is_walkable() method

typedef PathFinder2DGrid<PathFinderNode> GridPathFinder;

// Find shortest path on grid
void FindPath(const GridPathFinder& finder, Point start, Point end, 
              Vector<PathFinderNode>& path, bool use_astar = true);
```

---

### 8. Audio System

**Location**: `engine/source/engine/core/audio/`

Audio handling via `AudioManager.h/.cpp`.

#### Key Features
- Sound effect playback
- Music playback
- Volume control
- Spatial audio (if applicable)

---

## Mathematics Module

**Location**: `engine/source/engine/math/`

Geometric utilities for 3D transformations.

### Geommath.h

Provides geometric calculations commonly needed in rendering:
- Dot/cross products
- Vector normalization
- Matrix transformations
- Plane equations
- Ray-triangle intersection helpers

### GridF32.h

2D grid data structure utilities:
- Grid indexing (linear ↔ coordinate conversion)
- Neighbor queries
- Boundary checks

---

## Threading Infrastructure

**Location**: `engine/source/engine/core/thread/`

### ThreadPool

Work-stealing thread pool for asynchronous task execution.

### ConcurrentQueueTC/NC

Thread-safe concurrent queue implementations (templated vs non-templated).

---

## External Library Integrations

| Library | Purpose | Version | Location |
|---------|---------|---------|----------|
| **Tileson** | TMX map parsing | Latest | `engine/external/tileson/` |
| **jsoncpp** | JSON serialization | Latest | `engine/external/jsoncpp/` |
| **Lua 5.4** | Scripting/embedded language | 5.4.x | `engine/external/lua540/` |
| **SOIL2** | Image loading (stb_image equivalent) | 2.x | `engine/external/SOIL2/` |
| **SPDLOG** | Fast logging backend | Latest | bundled |
| **Remotery** | Real-time profiler/runtimes | Latest | `engine/external/Remotery/` |
| **imgui** | Immediate mode GUI | Latest | `engine/external/imgui/` |

---

## Build System

### Tooling: Premake 5

Project uses Premake for cross-platform project generation.

```bash
# Generate VS2019 solution
premake5 vs2019

# Generate other platforms
premake5 xcode4
premake5 gnome
premake5 linux
```

### Build Steps

1. **Clone repository** (includes git-lfs large files)
   ```bash
   git clone <repo-url>
   cd Engine2021
   git lfs pull
   ```

2. **Unzip assets**
   ```bash
   unzip-assets.bat  # Windows batch script
   ```

3. **Generate sample projects**
   ```bash
   samples/demo/application/source/generate-project.bat
   ```

4. **Build with IDE** (Visual Studio 2019 recommended)
   - Open generated .sln file
   - Select Debug/Release configuration
   - Build solution

### Precompiled Headers

Engine uses precompiled headers to optimize build times:
- Header: `engine.source/engine-precompiled-header.h`
- Source: `engine.source/engine-precompiled-header.cpp`

This header includes frequently-used headers across all engine modules.

---

## Directory Structure

```
Media/home/hangyu5/Documents/Gitrepo-My/Engine2021/
├── README.md                          # Project overview & setup
├── AI_DOC.md                          # Automation documentation config
├── DOC/                               # Generated documentation (target directory)
│
├── engine/                            # Core engine source code
│   ├── external/                      # Third-party libraries
│   │   ├── tileson/                   # TMX map parser
│   │   ├── lua540/                    # Lua scripting engine
│   │   ├── jsoncpp/                   # JSON library
│   │   ├── SOIL2/                     # Image loading
│   │   ├── Remotery/                  # Profiler
│   │   └── imgui/                     # ImGui GUI
│   ├── source/                        # Engine source hierarchy
│   │   ├── engine/
│   │   │   ├── core/
│   │   │   │   ├── allocator/         # MemoryManager, Allocator
│   │   │   │   ├── file-system/       # FileSystem abstraction
│   │   │   │   ├── logging/           # Logger, Logging macros
│   │   │   │   ├── exception/         # EngineException
│   │   │   │   ├── service-locator/   # ServiceLocator singleton
│   │   │   │   ├── thread/            # ThreadPool, ConcurrentQueue
│   │   │   │   ├── asset-manager/     # ResourceManager, AssetLoader
│   │   │   │   ├── utility/           # String helpers, TypeHelper, Timer
│   │   │   │   ├── audio/             # AudioManager
│   │   │   │   ├── Renderer/          # renderer platform headers
│   │   │   │   └── math/              # Geommath, GridF32
│   │   │   ├── renderer/
│   │   │   │   ├── platform/
│   │   │   │   │   ├── OpenGL/        # OpenGL renderer implementation
│   │   │   │   │   └── Vulkan/        # Vulkan renderer implementation
│   │   │   │   ├── mesh/              # Vertex buffers, meshes
│   │   │   │   ├── camera/            # Camera controllers
│   │   │   │   ├── renderer/          # Renderer2D, Renderer3D
│   │   │   │   ├── render-pass/       # RenderPass3D, ShadowPass3D, etc.
│   │   │   │   ├── animation/         # Skeleton animation
│   │   │   │   └── texture/           # Texture class
│   │   │   ├── ai/
│   │   │   │   └── PathFinding/       # PathFinder2DGrid
│   │   │   ├── tilemap/               # TileMap, Tileset wrapper
│   │   │   ├── editor/                # Editor application layer
│   │   │   │   ├── events/            # Editor event system
│   │   │   │   ├── layer/             # Editor layers (3DEditorLayer, etc.)
│   │   │   │   ├── ecs/               # Entity Component System
│   │   │   │   ├── renderer/          # Editor-specific renderer passes
│   │   │   │   └── ui/                # Editor UI widgets
│   │   ├── editor/                    # Standalone editor application
│   │   ├── EngineExport.h             # ENGINE_API export/import macro
│   │   └── engine-precompiled-header.*  # Precompiled header
│   └── asset.zip                      # Compressed asset bundle
│
└── samples/                           # Sample applications
    └── demo/
        └── application/
            └── source/                # Demo application source code
                └── generate-project.bat  # Project generation script
```

---

## Common Patterns

### 1. Singleton Pattern with Lock Guards

```cpp
// Using NONCOPYABLE macro
class Singleton {
private:
    NONCOPYABLE(Singleton);  // Prevent copying constructors

    Singleton() = default;
    
public:
    inline static Singleton* GetInstance() {
        static Singleton inst;
        return &inst;
    }
};
```

### 2. Atomic Lock Pattern (for ResourceManager)

```cpp
class ResourceManager : private BaseAtomicClassNC {
    LOCK_GUARD_NC() override;  // Auto-acquire/release lock
    // Protected access to member data
};
```

### 3. Smart Pointer Wrappers

```cpp
// Prefer over raw new/delete
auto ptr = MemoryManager::Make_shared<MyClass>();  // shared_ptr
auto uptr = MemoryManager::Make_unique<MyClass>(); // unique_ptr
```

### 4. Async Loading Pattern

```cpp
// Asynchronous asset loading with callbacks
auto loader = AssetLoader::Load(
    path,
    [](const fs::path& p) -> DataSourceRef { /* async load logic */ },
    [](DataSourceRef data) { /* main thread callback on completion */ },
    Options{true, true},  // Async + Watch enabled
    true  // Managed async (polling supported)
);

// Later, check completion
while (!loader->IsLoaded()) {
    AssetLoader::Update();  // Poll queue
    sleep(ms);
}
```

### 5. RendererAPI Abstraction

```cpp
// Choose backend at runtime
if (use_vulkan) {
    RendererAPI::Initialize(new VulkanRendererAPI());
} else {
    RendererAPI::Initialize(new OpenGLRendererAPI());
}

RendererAPI::Init();
RendererAPI::Clear(screenColor);
RendererAPI::Draw(meshData);
RendererAPI::EndFrame();
```

---

## Debugging and Profiling

### Assertion System

```cpp
// Debug builds only (disabled in SHIPPING mode)
ASSERT(condition, "Error message");
CRITICAL_PRINT("Critical condition occurred");
ERROR_PRINT("Warning-level error");
WARN_PRINT("Non-critical warning");
DEBUG_PRINT("Debug-only output");
```

### Profiling Integration

Remotery profiling via embedded WebRTC server:

```bash
# Run with profiling enabled (blocks other profilers like Nsight)
Run index.html under engine/external/Remotery/vis/
```

---

## Contributors Acknowledgments

Special thanks extended to:
- Team G.S.W.Y @ DigiPen GAM541Fa19
- Team 4a games @ DigiPen GAM550Sp20
- Dushyant Shukla
- Jie-Yang Tan
- Kyle Wang
- Taksh Goyal

---

## License Information

Refer to root repository for license terms and usage permissions.

---

*Documentation Generated: $(date)*  
*Version: LongMarch Engine v1.0*
