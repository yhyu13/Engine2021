# LongMarch Engine - Developer Guide

## Table of Contents

1. [Getting Started](#1-getting-started)
2. [Build System Setup](#2-build-system-setup)
3. [Project Structure](#3-project-structure)
4. [Asset Pipeline](#4-asset-pipeline)
5. [Editor Usage](#5-editor-usage)
6. [Creating Custom Applications](#6-creating-custom-applications)
7. [Debugging & Profiling](#7-debugging--profiling)
8. [Best Practices](#8-best-practices)

---

## 1. Getting Started

### Prerequisites

**Required Software:**
- **Visual Studio 2019** version 16.8 or later (Windows only)
- **C++ 20** compatible compiler (MSVC with C++20 standard support)
- **Git** with Git LFS enabled
- **Python 3.x** (for external libraries)
- **Premake 5** (build system generator)

**System Requirements:**
- Windows 10 x64+ (recommended)
- OpenGL 4.5 capable GPU (NVIDIA GTX 10xx+, AMDRX 500+)
- 8GB RAM minimum, 16GB recommended
- SSD storage for asset caching

### Initial Setup

#### Step 1: Clone Repository

```bash
# Clone the project
git clone https://github.com/yuanyuhan/Engine2021.git
cd Engine2021

# Pull large file content through Git LFS
git lfs pull
```

#### Step 2: Unzip Asset Bundles

The engine uses compressed asset packages that must be uncompressed before use:

```bat
REM In Windows command prompt from root directory
.\unzip-assets.bat
```

This extracts `engine/asset.zip` containing model textures, sounds, and other resources used by samples.

#### Step 3: Generate Sample Projects

Each sample application requires its own Visual Studio solution to be generated:

```bat
cd samples/demo/application/source
generate-project.bat
```

This script runs Premake and generates VS2019 .sln and .vcxproj files.

---

## 2. Build System Setup

### Premake Configuration

The engine uses Premake 5 (.lua scripts) to generate platform-specific project files.

**Supported Platforms:**
- Windows (VS2019, VS2022)
- Linux (GCC/CLANG with make/linux projects)
- macOS (Xcode)

### Common Premake Commands

```bash
# From project root directory
cd /path/to/engine

# Generate Visual Studio 2019 solution
premake5 vs2019

# Generate Visual Studio 2022 solution
premake5 vs2022

# Generate Linux Makefiles
premake5 gmake

# Generate Xcode project (macOS)
premake5 xcode4
```

### Project Generation Scripts

Sample applications include automated `.bat` scripts:

```
samples/*/application/source/generate-project.bat
```

These scripts typically:
1. Navigate to correct subdirectory
2. Run premake with appropriate parameters
3. Open IDE automatically after successful generation

### Manual Build Steps

Without automation scripts:

```bash
# Ensure premake5 is in PATH or specify full path
/premake5/bin/premake5.exe vs2019 --solution=MyEngine.sln

# Opens MyEngine.sln in Visual Studio
notepad MyEngine.sln
```

### Build Configurations

| Configuration | Debug Mode | Optimizations | Typical Use |
|---------------|------------|---------------|-------------|
| `Debug` | `_DEBUG` defined + assertions on | Minimal (-O1/-Od) | Interactive development |
| `Release` | NDEBUG defined | Full optimization (/O2) | Performance testing |
| `Shipping` | NDEBUG + no debug symbols | Max optimization (/Ox) | Final release builds |

### Compiler Flags

Default settings (editable in Premake scripts):
- Architecture: x64
- Runtime Library: Multi-threaded DLL (`/MD`)
- Exception Handling: Default (`/EHsc`)
- Precompiled Headers: Enabled (`/Yc`, `/Yu`)
- Unicode Support: Enabled
- C++ Standard: C++20 (preview mode if needed)

---

## 3. Project Structure

### Directory Layout

```
Media/home/hangyu5/Documents/Gitrepo-My/Engine2021/
├── README.md                       # Project overview
├── AI_DOC.md                       # Documentation automation config  
├── DOC/                            # Generated documentation folder
│   ├── AARCHITECTURE.md           # Architecture diagrams & components
│   ├── CORE_API.md                # Core subsystem API reference
│   ├── C_RENDERER_API.md          # Rendering system API
│   └── DEVELOPER_GUIDE.md         # This file
│
├── engine/                         # Core engine source code
│   ├── external/                   # Third-party library integrations
│   │   ├── tileson/               # TMX map parser
│   │   ├── lua540/                # Lua scripting engine
│   │   ├── jsoncpp/               # JSON serialization
│   │   ├── SOIL2/                 # Image loading
│   │   ├── Remotery/              # Real-time profiler
│   │   └── imgui/                 # Immediate mode GUI
│   │
│   ├── source/                     # Engine implementation
│   │   ├── editor/
│   │   │   ├── events/            # Editor event system
│   │   │   ├── layer/             # Hierarchical UI layers
│   │   │   ├── ecs/               # Entity component systems
│   │   │   ├── renderer/          # Editor-specific rendering passes
│   │   │   └── ui/                # UI widget framework
│   │   │
│   │   └── engine/
│   │       ├── core/
│   │       │   ├── allocator/     # MemoryManager, Allocator
│   │       │   ├── file-system/   # FileSystem protocol resolver
│   │       │   ├── logging/       # Logger + SPDGOGL backends
│   │       │   ├── exception/     # EngineException hierarchy
│   │       │   ├── service-locator/  # Global service registry
│   │       │   ├── thread/        # ThreadPool, ConcurrentQueue
│   │       │   ├── asset-manager/ # ResourceManager, AssetLoader
│   │       │   ├── utility/       # String helpers, TypeHelper, Timer
│   │       │   ├── audio/         # AudioManager
│   │       │   └── math/          # Geommath, GridF32 utilities
│   │       │
│   │       ├── renderer/
│   │       │   ├── platform/
│   │       │   │   ├── OpenGL/    # GL backend implementations
│   │       │   │   └── Vulkan/    # Vulkan backend implementations
│   │       │   ├── mesh/          # Vertex/index buffer management
│   │       │   ├── camera/        # View/projection controllers
│   │       │   ├── renderer/      # Renderer2D/3D high-level APIs
│   │       │   ├── render-pass/   # RenderPass3D, ShadowPass3D, etc.
│   │       │   └── animation/     # Skeletal animation systems
│   │       │
│   │       ├── ai/
│   │       │   └── PathFinding/   # PathFinder2DGrid algorithms
│   │       │
│   │       ├── tilemap/           # TileMap wrapper around Tileson
│   │       └── EngineExport.h     # Export/import macros
│   │
│   ├── asset.zip                   # Compressed resource bundle
│   └── unzip-assets.bat            # Asset extraction script
│
└── samples/                        # Example applications
    └── demo/
        └── application/
            └── source/
                ├── PREMAKE.lua     # Build configuration
                ├── demo.cpp        # Application entry point
                └── *.cpp/.h        # Application-specific logic
```

### Header Dependencies

To include any engine functionality, you'll want these common headers:

```cpp
// Universal engine header (includes everything)
#include "engine/core/EngineEssential.h"  // Most comprehensive

// Modular includes for selective usage
#include "engine/core/allocator/MemoryManager.h"       // Allocation
#include "engine/core/logging/LoggingCore.h"           // Logging macros
#include "engine/core/file-system/FileSystem.h"        // File operations
#include "engine/core/asset-manager/ResourceManager.h" // Resource caching
#include "engine/renderer/Texture.h"                   // Texturing
#include "engine/math/Geommath.h"                      // Matrix/vector ops
```

---

## 4. Asset Pipeline

### Asset Loading Flow

Assets flow through this pipeline when loaded:

```mermaid
graph LR
    A[LoadFromFile] --> B{AssetLoader}
    B -->|Synchronous| C[Direct Load]
    B -->|Asynchronous| D[Background Thread]
    D --> E[AsyncCompletion]
    E --> F[MainThreadCallback]
    C --> G[Register in ResourceManager]
    E --> G
```

### Registering Asset Types

Add custom loader functions for new resource types:

```cpp
// Define your resource type
struct MyCustomResource {
    uint32_t dataId;
    std::vector<float> vertices;
};

// Create load function matching interface signature
static ResourceManager<MyCustomResource>::ResourcePtr 
loadMyResource(const fs::path& path) {
    auto res = std::make_shared<MyCustomResource>();
    
    // Parse file contents here
    std::ifstream f(path);
    // ... populate res fields ...
    
    return res;
}

// Set as global deserializer
ResourceManager<MyCustomResource>::GetInstance()->SetLoadFromFileFunc(
    loadMyResource
);
```

### Supported Formats

Out-of-box supported formats via integrated libraries:

| Format | Library | Functionality |
|--------|---------|---------------|
| `*.tmx/*.xml` | Tileson | Tiled map editor TMX format |
| `*.json` | JsonCpp | Generic JSON parsing |
| `*.png` | SOIL2 | Portable Network Graphics |
| `*.jpg/jpeg` | SOIL2 | JPEG compression images |
| `*.wav` | AudioManager generic PCM decoder | 16-bit mono/stereo wav |
| `*.ogg` | OGG Vorbis decoder bundled | Streaming compressed audio |

### Dynamic Asset Reloading

Enable monitoring for hot-reloading in editor:

```cpp
AssetLoader::Options opts{ true, true };  // Asynchronous + Watch enabled
auto loader = AssetLoader::Load(
    path, 
    myAssetLoadFunc, 
    mainThreadCB,
    opts,
    managedAsync
);

// When asset modifies on disk, Update() detects change
void MainLoop() {
    AssetLoader::Update();  // Process watch changes
    if (loader->Watch()) {
        LOG_INFO("Hot-reloaded!");
        loader->Notify();  // Triggers reload immediately
    }
}
```

---

## 5. Editor Usage

### Starting the Editor

Launch the built-in editor application to visualize scenes and configure assets:

```cpp
// After generating project
samples/editor/application/source/generate-project.bat

// Build Debug/Release configuration
// Launch executable
```

### Core Editor Views

| Panel | Purpose | Controls |
|-------|---------|----------|
| **Scene Dock** | Tree view of scene graph | Selection/collapse/expand |
| **Inspector Dock** | Component properties | Property editing widgets |
| **Console Dock** | Log output and errors | Filter/search console messages |
| **HUD** | Performance metrics overlay | FPS counter, draw call count |
| **Profiler** | CPU time breakdown (Remotery) | Timeline scrubbing |
| **3D viewport** | Scene render preview | Camera controls, ray queries |

### Camera Controls

Standard editor navigation (WASD + mouse):
- `W/S`: Forward/backward
- `A/D`: Left/right Strafe
- `Q/E`: Up/down
- `MoveMouse`: Look-around
- `RightClickDrag`: Orbit orbit target
- `ScrollWheel`: Zoom in/out

### Adding Entities

Through inspector dock UI:
1. Right-click scene node → "Create Child"
2. Select entity type: Light, Model, Camera, Terrain, etc.
3. Configure transform matrix, material assignments, physics parameters

---

## 6. Creating Custom Applications

### Basic Application Skeleton

```cpp
// app/MyGame.cpp
#include "engine/core/EngineCore.h"
#include "engine/core/asset-manager/ResourceManager.h"
#include "engine/renderer/Renderer2D.h"

namespace longmarch {
    
class MyGame : public Layer, public BaseEngineWidgetManager {
public:
    virtual bool OnInitialize() override {
        // Called once at startup
        
        // Create window if not already created
        ImGuiDriver::Init();
        
        // Load initial assets asynchronously
        LoadInitialAssets();
        return true;
    }
    
    virtual void OnUpdate(float deltaTime) override {
        // Runs every frame at ~60Hz
        
        // Poll async loaders
        AssetLoader::Update();
        
        // Game logic updates here
        UpdatePlayer(deltaTime);
        
        // Submit render commands
        BeginFrame();
        DrawWorld();
        EndFrame();
    }
    
private:
    void LoadInitialAssets() {
        // Start background loading
        Texture::LoadFromFile("$assets:textures/player_diffuse.png");
    }
    
    void UpdatePlayer(float dt) {
        // Character movement logic
    }
    
    void DrawWorld() {
        // Submit meshes/shaders via RendererAPI
    }
};

int WWINSTANTIATE(HINSTANCE hInstance) {
    // Platform entry point
    WindowConfig winConfig;
    winConfig.Title = "My Custom Game";
    winConfig.Width = 1920;
    winConfig.Height = 1080;
    
    return CreateWindow(winConfig, [](){
        auto game = new MyGame();
        game->OnStart();
        delete game;
    });
}
}

IMPL_WINDOW_CLASS(MyGame, wwin_main);
```

### Integration Checklist

When creating custom applications:

1. **Include required headers** for all services used
2. **Initialize logger** early (`Logger::Init()` called internally in engine setup)
3. **Configure memory manager** if using custom allocation
4. **Register asset protocols** if using `$protocol:path` paths
5. **Provide LoadFromFile funcs** for each custom resource type
6. **Poll AssetLoader::Update()** during main loop
7. **Switch render backends** via RendererAPI::SetAPI() if desired

---

## 7. Debugging & Profiling

### Logging Levels

Use conditional compilation and log macros appropriately:

```cpp
// Normal development
LOG_TRACE("Verbose debug info");          // Development debugging
LOG_INFO("General operation logging");    // Production-ready traces
LOG_DEBUG("Feature development notes");   // Behind _DEBUG flag

// Error handling
LOG_WARN("Non-critical issue detected");  // Warning level
LOG_ERROR("Something went wrong");        // Error occurred
LOG_CRITICAL("System failure imminent");  // Shutdown required
```

### Assertion Checks

Assertions break into debugger on failure (_DEBUG builds only):

```cpp
ASSERT(playerHealth >= 0, "Player health cannot be negative!");

// Conditional macro version
ASSERT_IF(playerCount > MAX_PLAYERS, "Player limit exceeded!");
```

In shipping builds, assertions are disabled for performance (but can keep active).

### Profiling with Remotery

Remotery provides real-time WebRTC profiling:

```bash
# Enable profiling in launcher
Run index.html under engine/external/Remotery/vis/

# Connect browser to local profile WebSocket
# http://localhost:8080 (default port may vary)
```

Scoped markers improve timing visualization:

```cpp
GPU_NAMED_SCOPE(player_update)
for (auto& p : players) {
    ComputePlayerPhysics(p);
}

GPU_DEBUG_SCOPE("shadow_mapping")
RenderShadowMap(lightNode);
```

### Debug Visualizers

Enable wireframe/debug overlays in editor:

```cpp
Renderer2D::DrawWireframe(mesh, Colors::Magenta);  // Preview mesh bounds
PolygonOffset(true, -1.0f, 2.0f);                  // Prevent z-fighting
```

### Console Integration

Engine connects to IMGUI-based console dock:

```cpp
void OnConsoleInput(const std::string& cmd) {
    if (cmd == "reload_assets") {
        AssetLoader::ReloadAll();
    } else if (const char* argv[] = {"draw_wireframe", "true"}; sscanf(cmd.c_str(), "...")) {
        Settings["render_wireframe"] = true;
    }
}
```

---

## 8. Best Practices

### Memory Management Guidelines

```cpp
// ❌ BAD: Mixing allocators leads to crashes
auto shared = std::make_shared<Object>();  // std heap
MemoryManager::Delete(shared.get());      // Custom heap

// ✅ GOOD: Consistent allocator usage
auto shared = MemoryManager::Make_shared<Object>();
MemoryManager::Delete(shared.get());

// ✅ ALTERNATIVE: Let std handle memory (safer for complex lifetimes)
auto unique = MemoryManager::Make_unique<Object>(args...);
```

### Async Loading Patterns

```cpp
// ❌ BAD: Blocking on loads slows down gameplay
auto tex = loader.Get();   // Blocks until complete!

// ✅ GOOD: Non-blocking poll pattern
while (!textureHandle.IsLoaded()) {
    AssetLoader::Update();         // Progress pending loads
    DrawCurrentFrameUsingPlaceholderTextur();  // Continue rendering
}
auto readyTex = *textureHandle.TryGet();  // Safe access

// ✅ BEST: Set callback once, never check again
textureHandle.m_task.SetCallback([](Texture::ResourcePtr& t) {
    switchMaterial(t);  // Automatic update when loaded
});
// Just continue without ever checking IsLoaded()
```

### Resource Cache Hints

Don't overload the resource cache with temporary objects:

```cpp
// ❌ BAD: Cache thousands of transient meshes per frame
for (auto& enemy : enemies) {
    ResourceManager<Mesh>::GetInstance()->LoadFromFileAsync(
        "temp_enemy_" + uuid, 
        "meshes/enemy.fbx");
}

// ✅ GOOD: Static mesh pool, instance geometry reuse
if (!enemyMeshCached) {
    static Mesh* cachedEnemy = ResourceManager<Mesh>::LoadFrom(
        "shared:meshes/enemy.fbx");
    enemyMeshCached = cachedEnemy;
}
submitMesh(*enemyMeshCached, enemy.transform);
```

### Shader Uniform Updates

Reuse uniform buffers instead of setting individual uniforms:

```cpp
// ❌ BAD: Overhead per triangle
for (auto& object : objects) {
    shader->SetMat4("model", object.worldTransform);
    DrawGeometry(object);
}

// ✅ GOOD: One UBO per frame, zero-copy updates
alignas(64) PerObjectData buf[INSTANCES_PER_BUFFER];
for (size_t i = 0; i < instances.size(); i++) {
    void* ptr = UniformBuffer::GetUniformBufferMapping(sizeof(buf), i * sizeof(buf));
    memcpy(ptr, &instances[i].worldTransform, sizeof(buf));
}
UniformBuffer::EndUniformBufferMapping();
ubo->Bind(0);
// Draw batch
```

### Threading Safety

Avoid accessing async results directly without locks:

```cpp
// ❌ BAD: Race condition between threads
auto r = ResourceManager<Texture>::TryGet(name);  // Read while another thread writes
r->SomeProperty = value;

// ✅ GOOD: Protected access
{
    LOCK_GUARD();                           // Auto-acquire lock
    auto r = ResourceManager<Texture>::TryGet(name);  // Safe read
    r->SomeProperty = value;
}  // Lock released automatically
```

---

*Developer Guide - LongMarch Engine v1.0*
