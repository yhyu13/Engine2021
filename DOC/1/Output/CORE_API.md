# LongMarch Engine - Core Components API Reference

## Table of Contents

1. [Memory Management](#1-memory-management)
2. [File System](#2-file-system)
3. [Logging System](#3-logging-system)
4. [Asset Loading System](#4-asset-loading-system)
5. [Tile Map System](#5-tile-map-system)
6. [Path Finding](#6-path-finding)
7. [Service Locator](#7-service-locator)
8. [Threading Infrastructure](#8-threading-infrastructure)

---

## 1. Memory Management

**Location**: `engine/source/engine/core/allocator/`

### Overview

The MemoryManager implementation provides custom memory allocation with segregated fit algorithm for sizes from 8 bytes to 960 bytes, using 4KB pages internally. For allocations larger than 960 bytes, standard malloc/free is used.

### Key Features

- **Segregated Fit Allocation**: Pre-allocated pools for specific block sizes
- **Atomic Tracking**: Thread-safe current allocation tracking
- **Custom STL Allocators**: `Mallocator<T>` template compatible with all STL containers
- **Smart Pointer Wrappers**: `Make_shared`, `Make_unique` integration

### Type Definitions

```cpp
namespace longmarch {
    // Mallocator compatibility types
    template <class T>
    struct Mallocator {
        using value_type = T;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using propagate_on_container_move_assignment = std::true_type;
        using is_always_equal = std::true_type;
    };
}
```

### Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `kBlockSizes[]` | `{8, 16...960}` | Valid allocation block sizes |
| `kBlockSizeCount` | `30` | Number of block size categories |
| `kPageSize` | `4096` (0x1000) | Memory page size in bytes |
| `kAlignment` | `8` | Minimum alignment requirement |
| `kMaxBlockSize` | `960` | Maximum block size managed by pool allocator |

### Public API

#### Init / Shutdown

```cpp
static void Init();        // Initialize memory manager subsystem
static void Shutdown();    // Release all managed memory
```

#### Smart Pointer Creation

```cpp
template <class T, typename... Arguments>
[[nodiscard]] inline static std::shared_ptr<T> 
Make_shared(Arguments&&... args) noexcept;

template <class T, typename... Arguments>
[[nodiscard]] inline static std::unique_ptr<T> 
Make_unique(Arguments&&... args) noexcept;
```

**Usage Example:**
```cpp
auto obj = MemoryManager::Make_unique<MyClass>(arg1, arg2);
auto sharedObj = MemoryManager::Make_shared<MyClass>();
```

#### Object Allocation

```cpp
template <class T, typename... Arguments>
[[nodiscard]] inline static T* New(Arguments&&... args) noexcept;

template <class T>
inline static void Delete(T* p) noexcept;
```

**Important Note:** When using `New()` and `Delete()`, the pointer type must match exactly between new and delete calls to ensure correct `sizeof(T)` calculation.

**Usage Example:**
```cpp
MyClass* ptr = MemoryManager::New<MyClass>(constructor_args...);
// ... use object ...
MemoryManager::Delete(ptr);  // Must be same T as New!
ptr = nullptr;               // MemoryManager::Delete zeroes the pointer
```

#### Raw Allocation

```cpp
[[nodiscard]] static void* Allocate(const size_t size) noexcept;
static void Free(void* p, const size_t size) noexcept;
```

**Usage Example:**
```cpp
void* buffer = MemoryManager::Allocate(1024);  // Allocate raw memory
// ... use buffer ...
MemoryManager::Free(buffer, 1024);               // Free with exact size
```

#### Memory Statistics

```cpp
inline static size_t GetCurrentManagedMemory() noexcept;
```

Returns total currently allocated memory across all allocations tracked by MemoryManager.

### Mallocator Template

The `Mallocator<T>` template enables the custom allocator to work with STL containers:

```cpp
template <class T>
struct Mallocator {
    T* allocate(std::size_t n);              // Allocate n objects
    void deallocate(T* p, std::size_t n);    // Deallocate n objects
};

// Equality comparison
template <class W, class U>
inline bool operator==(const Mallocator<W>& a, const Mallocator<U>& b);

template <class W, class U>
inline bool operator!=(const Mallocator<W>& a, const Mallocator<U>& b);
```

**Usage Example:**
```cpp
std::vector<int, Mallocator<int>> vec;     // Use custom allocator
vec.push_back(42);
```

---

## 2. File System

**Location**: `engine/source/engine/core/file-system/`

### Overview

FileSystem provides protocol-based path resolution allowing abstract paths like `$assets:models/player.obj` or `$data:saves/save1.json`. The system maps protocols to physical directories at application startup.

### Key Features

- **Protocol Resolution**: Custom protocol prefixes (`$protocol:path`)
- **Absolute Path Normalization**: Convert all paths to OS-absolute format
- **File Watch Support**: Monitor file modification times
- **JSON File Handling**: Native JSON file loading/saving support

### Protocol Registration

```cpp
// Register a protocol prefix mapping
void FileSystem::RegisterProtocol(const fs::path& protocol, 
                                  const fs::path& absolutePath);
```

Example:
```cpp
FileSystem::RegisterProtocol("$assets", "/home/user/project/assets");
FileSystem::RegisterProtocol("$data", "/home/user/project/data");

// Now these resolve correctly:
fs::path assetsPath = FileSystem::ResolveProtocol("$assets:models/foo.obj");
// -> "/home/user/project/assets/models/foo.obj"
```

### Public Methods

```cpp
// Resolve protocol-prefixed paths to absolute paths
static fs::path ResolveProtocol(const fs::path& path);

// Get absolute path from any input (resolves relative/protocol paths)
static fs::path Absolute(const fs::path& path);

// Read entire file contents into string
static std::string LoadFromFile(const fs::path& path);

// Write string to file
static bool SaveToFile(const fs::path& path, const std::string& content);

// Load JSON data from file
static nlohmann::json LoadJSON(const fs::path& path);

// Save JSON data to file
static bool SaveJSON(const fs::path& path, const nlohmann::json& data);
```

---

## 3. Logging System

**Location**: `engine/source/engine/core/logging/`

### Overview

Dual logger architecture separates engine internals logging from application-level events using SPDGOGL backend. Error loggers use synchronous mode to ensure critical failures are not lost during async shutdown.

### Configuration

```cpp
// Initializes both engine and application loggers
static void Logger::Init();

// Shuts down all loggers
static void Logger::ShutDown();

// Access logger instances
inline static spdlog::logger* GetEngineLogger();
inline static spdlog::logger* GetEngineErrorLogger();
inline static spdlog::logger* GetApplicationLogger();
inline static spdlog::logger* GetApplicationErrorLogger();

// Global initialization flag check
inline static bool init;  // true after Logger::Init()
```

### Logging Macros

#### Engine Logs (Internal system messages)

```cpp
#define ENGINE_TRACE(...)    Logger::GetEngineLogger()->trace(__VA_ARGS__)
#define ENGINE_INFO(...)     Logger::GetEngineLogger()->info(__VA_ARGS__)
#define ENGINE_DEBUG(...)    Logger::GetEngineLogger()->debug(__VA_ARGS__)
#define ENGINE_WARN(...)     Logger::GetEngineErrorLogger()->warn(__VA_ARGS__)
#define ENGINE_ERROR(...)    Logger::GetEngineErrorLogger()->error(__VA_ARGS__)
#define ENGINE_CRITICAL(...) Logger::GetEngineErrorLogger()->critical(__VA_ARGS__)
```

#### Application Logs (Game/application messages)

```cpp
#define APP_TRACE(...)       Logger::GetApplicationLogger()->trace(__VA_ARGS__)
#define APP_INFO(...)        Logger::GetApplicationLogger()->info(__VA_ARGS__)
#define APP_DEBUG(...)       Logger::GetApplicationLogger()->debug(__VA_ARGS__)
#define APP_WARN(...)        Logger::GetApplicationErrorLogger()->warn(__VA_ARGS__)
#define APP_ERROR(...)       Logger::GetApplicationErrorLogger()->error(__VA_ARGS__)
#define APP_CRITICAL(...)    Logger::GetApplicationErrorLogger()->critical(__VA_ARGS__)
```

### Debug Print Macros (Conditional compilation)

These macros behave differently in `_DEBUG` vs shipping builds:

```cpp
// In _DEBUG builds: logs message AND triggers debugger break on condition failure
ASSERT(condition, "Error description");          // Break on assertion failure
CRITICAL_PRINT("Critical event occurred");       // Critical + break
ERROR_PRINT("Something went wrong");             // Error report only
WARN_PRINT("Non-critical warning");              // Warning only
DEBUG_PRINT("Debug-only output");                // Debug level (disabled in SHPIPPING)
PRINT("Normal info");                            // Info level
```

In `_SHIPPING` mode: `DEBUG_PRINT` becomes empty macro, other macros retain logging but no debug breaks.

---

## 4. Asset Loading System

**Location**: `engine/source/engine/core/asset-manager/`

### Overview

The asset loader manages resource loading with asynchronous/threaded capabilities. Resources are registered globally by name via `ResourceManager` and loaded through `AssetLoader` which supports watched file reloading.

### Architecture

The system uses three layers:
1. **AssetLoader**: Low-level file loader with optional threading
2. **ResourceManager<T>**: Template-based resource cache per type
3. **Type-specific loaders**: `LoadTexture()`, `LoadMesh()`, etc.

### Options Structure

```cpp
struct AssetLoader::Options {
    bool Asynchronous{ false };   // Enable background thread loading
    bool Watch{ false };           // Enable file modification monitoring
};
```

### Synchronous Loader

Loads assets directly in the calling thread without callbacks:

```cpp
inline static AssetLoader::LoaderRef Load(
    const fs::path& relativePath,
    const AsyncCallBack& asyncCallback,      // Called with loaded DataSourceRef
    const Options& options                   // Must have Asynchronous=false
);
```

**AsyncCallBack Signature:**
```cpp
using AsyncCallBack = std::function<DataSourceRef(const fs::path&)>;
```

**Example - Synchronous Image Load:**
```cpp
ImageAsset* loadImageCallback(const fs::path& path) {
    // SOIL2 or custom image decoder
    return new ImageAsset(path);
}

auto loader = AssetLoader::Load("image.png", 
                                 [](const fs::path& p) -> AssetLoader::DataSourceRef {
                                     return std::make_shared<ImageAsset>(p);
                                 },
                                 AssetLoader::Options{false, false});  // Sync!

auto img = std::static_pointer_cast<ImageAsset>(loader->m_data);
```

### Asynchronous Loader

Background thread loading with main thread callback completion:

```cpp
inline static AssetLoader::LoaderRef Load(
    const fs::path& relativePath,
    const AsyncCallBack& asyncCallback,      // Background thread load function
    const MainThreadCallBack& mainCallback,  // Called on main thread after load
    const Options& options,                  // Must have Asynchronous=true
    bool managedAsync                        // Add to polled queue for Update()
);
```

**MainThreadCallBack Signature:**
```cpp
using MainThreadCallBack = std::function<void(DataSourceRef)>;
```

**Example - Asynchronous Shader Compilation:**
```cpp
Shader* compileShader(const fs::path& path) {
    // Heavy OpenGL shader compilation
    return new Shader(path);
}

void onShaderLoaded(AssetLoader::DataSourceRef data) {
    auto shader = std::static_pointer_cast<Shader>(data);
    // Now visible on main thread
    
    // Register with resource manager for caching
    ResourceManager<Shader>::GetInstance()->AddResource("player_shader", 
                                                         "shaders/player.glsl", 
                                                         shader);
}

auto loader = AssetLoader::Load(
    "shaders/player.glsl",
    compileShader_callback,
    onShaderLoaded,
    AssetLoader::Options{true, false},   // Async=true, Watch=false
    true                                 // Managed (polls Update())
);
```

### AssetLoader Class

#### Loader Base Class

Abstract base for all loaders:

```cpp
class Loader : protected BaseAtomicClassNI {
public:
    Loader() = default;
    Loader(const fs::path& relativePath, 
           const AsyncCallBack& callback,
           const Options& options = {false, false});
    
    // Check if file was modified (requires Watch option)
    bool Watch();                       // Returns true if reload needed
    
    virtual void Notify() = 0;          // Override to implement loading
    virtual void Update() = 0;          // Post-load processing
    virtual bool IsLoaded() const;      // True when m_loaded = true
    
protected:
    friend AssetLoader;
    std::atomic_bool m_loaded;          // Set to true when complete
    Options m_options;
    fs::path m_path;                    // Resolved absolute path
    std::filesystem::file_time_type m_lastTimeWritten;
    AsyncCallBack m_callback;
    DataSourceRef m_data;               // Loaded result (async only)
};
```

#### AsyncLoader Class

Inherited from `Loader`: loads asset in detached thread then calls main callback:

```cpp
class AsyncLoader final : public Loader {
public:
    AsyncLoader() = default;
    AsyncLoader(const fs::path& relativePath,
                const AsyncCallBack& asyncCallback,
                const MainThreadCallBack& mainCallback,
                const Options& options = {true, false});

    virtual void Notify() override;      // Loads in detached thread
    virtual void Update() override;      // Calls mainCallback on main thread
    
private:
    MainThreadCallBack m_mainThreadCallback;
};
```

#### Static Queue Management

```cpp
// Process one iteration of pending async loads
inline static void Update();

// Wait for all loaders in list to complete
inline static void WaitForAll(LongMarch_Vector<LoaderRef>& waitList);
```

**Update loop usage:**
```cpp
while (!loadingComplete) {
    AssetLoader::Update();      // Poll async loaders
    doMainLoopWork();           
    msleep(1);
}
```

### ResourceManager Template

Single-responsibility caching layer for each resource type:

```cpp
template<typename T>
class ResourceManager : private BaseAtomicClassNC {
public:
    using ResourcePtr = std::shared_ptr<T>;
    using ResourceFuture = std::shared_future<ResourcePtr>;
    using ResourceCallback = std::function<void(ResourcePtr&)>;
    using ResourcePromise = std::promise<ResourcePtr>;
    using ResourceLoadFromFile = std::function<ResourcePtr(const fs::path&)>;
    
    // Singleton accessor
    static ResourceManager* GetInstance() noexcept;
    
    // Set custom deserialization function (required before first load!)
    void SetLoadFromFileFunc(const ResourceLoadFromFile& func) noexcept;
    bool HasLoadFromFileFunc() const noexcept;
```

#### Resource Task & Handle

Core synchronization primitive for async resources:

```cpp
struct ResourceHandle;    // Lightweight handle to underlying task

struct ResourceTask final : private BaseAtomicClass {
private:
    ResourcePtr ptr;        // Cached resource once loaded
    ResourceFuture future;  // Ongoing async operation
    ResourceCallback callback;  // Persistent post-load callback
    
public:
    [[nodiscard]] ResourcePtr TryGet();    // Non-blocking, may return nullptr
    [[nodiscard]] ResourcePtr Get();       // Blocks until ready
    operator bool() const;                 // Checks validity
    
    void SetCallback(const ResourceCallback& cb);  // Callback called once on success
    void Reset();                             // Invalidate ptr and future
    void SetFuture(const ResourceFuture& f);  // Start new async operation
    
    // Operators for convenient access
    ResourcePtr operator->();
    operator ResourceTask() noexcept;         // Convert to mutable task
    Friend operator==(const ResourceTask&, const ResourceTask&) noexcept;
};

// Lightweight wrapper around ResourceTask
struct ResourceHandle {
    ResourceHandle() = default;
    ResourceHandle(const ResourceTask&);     // Convert from task
    ResourceHandle(std::shared_ptr<ResourceTask>);
    
    ResourceTask* operator->() noexcept;     // Delegate to underlying task
    ResourceTask& operator*() noexcept;
    operator ResourceTask() noexcept;
    operator bool() const;
};
```

#### Resource Operations

```cpp
// Add pre-loaded resource to cache
void AddResource(const std::string& Name, 
                 const fs::path& filePath, 
                 const ResourcePtr& resource) noexcept;

// Synchronous load - blocks until complete
ResourceHandle LoadFromFile(const std::string& Name, 
                           const fs::path& filePath);

// Asynchronous load - returns immediately, loads in background
ResourceHandle LoadFromFileAsync(const std::string& Name, 
                                 const fs::path& filePath);

// Attempt to get existing cached resource
[[nodiscard]] ResourceHandle TryGet(const std::string& Name);

// Check existence
bool Has(const std::string& NameOrPath) const noexcept;

// Remove single resource
void Remove(const std::string& NameOrPath) noexcept;

// Clear all resources (preserves pending futures)
void RemoveAll() noexcept;
```

#### Collection Queries

```cpp
// Get all resource names sorted alphabetically
[[nodiscard]] inline std::vector<std::string> GetAllNames() const noexcept;

// Get all resource paths sorted
[[nodiscard]] inline std::vector<fs::path> GetAllPaths() const noexcept;

// Get all name-path pairs
[[nodiscard]] inline std::map<std::string, fs::path> GetAllNamePaths() const noexcept;

// Get all loaded resources
[[nodiscard]] inline const LongMarch_Vector<ResourcePtr> GetAllResources() const noexcept;

// Query metadata for specific task
[[nodiscard]] inline const std::string GetName(const ResourceTask& resource) const noexcept;
[[nodiscard]] inline const fs::path GetPath(const ResourceTask& resource) const noexcept;
[[nodiscard]] inline const std::pair<std::string, fs::path> GetNamePathPair(const ResourceTask& resource) const noexcept;
```

### Complete Asset Loading Flow Example

```cpp
// 1. Define custom load function for resource type T
MyTexture* LoadTextureFromDisk(const fs::path& path) {
    // Decode image, upload to GPU
    return new MyTexture(path);
}

// 2. Tell ResourceManager how to deserialize texture data
ResourceManager<MyTexture>::GetInstance()->SetLoadFromFileFunc(
    [](const fs::path& p) -> ResourceManager<MyTexture>::ResourcePtr {
        return MyTexture::LoadFromFile(p);  // Your type's loader
    }
);

// 3. Load asynchronously
auto textureHandle = ResourceManager<MyTexture>::GetInstance()->LoadFromFileAsync(
    "player_diffuse",                      // Internal name
    "textures/player_diffuse.png"          // File path
);

// 4a. Non-blocking try-get (may return null if still loading)
MyTexture* texturePtr = *textureHandle.TryGet();  
if (!texturePtr) {
    // Still loading, set up a callback
    textureHandle.m_task.SetCallback([](MyTexture::ResourcePtr& t) {
        // This runs ONCE when load completes, even if we don't call TryGet again
        LOG_INFO("Player diffuse loaded!");
    });
}

// 4b. Blocking get (wait for completion)
MyTexture* loadedTexture = textureHandle.Get();  // Waits indefinitely!

// 4c. Polling approach
for (;;) {
    if (auto t = *textureHandle.TryGet(); t) {
        // Done!
        break;
    }
    // Continue rendering frame, poll every frame
}

// 5. Later, remove from cache
ResourceManager<MyTexture>::GetInstance()->Remove("player_diffuse");
```

---

## 5. Tile Map System

**Location**: `engine/source/engine/tilemap/`

### Overview

TileMap integrates Tileson library for TMX map parsing and provides pathfinding integration via GridF32/PatchedPathFinder.

### Component Relationship

```mermaid
graph LR
    A[TileMap] --> B[tson::Map from Tileson]
    A --> C[TileGrid (GridF32)]
    A --> D[PathFinder/GridF32]
    A --> E[Texture2D Texture Sheet]
```

### Public API

```cpp
/// @brief TileMap wraps a Tileson map with grid extraction and pathfinding
class TileMap {
public:
    // Type definitions for convenience
    typedef GridF32 TileGrid;                          // 2D integer grid storage
    typedef PathFinder2DGrid<int16_t, float> PathFinder;  // A*/RFW pathfinder
    
    explicit TileMap(const std::string& name);         // Construct with name
    
    /// Static factory: Create and load from TMX file
    static std::shared_ptr<TileMap> LoadFromFile(const fs::path& path);
    
    // Get core data
    std::shared_ptr<tson::Map> GetMap();               // Raw Tileson map data
    
    // Extract grid data by collision tag name
    TileGrid* GetTileGrid(const std::string& name);    
        
    // Get pathfinding instance by collision tag name
    std::shared_ptr<PathFinder> GetPathFinder(const std::string& name);
```

### Coordinate Conversion Utilities

```cpp
/// Transform world coordinates to tile cell indices
Vec2i World2Grid(const Vec2f& v);

/// Transform world position to pixel offset within tiles
Vec2f World2Pixel(const Vec2f& v);

/// Transform pixel offset to world units
Vec2f Pixel2World(const Vec2f& v); 

/// Transform tile cell index to world origin
Vec2f Grid2World(const Vec2i& v);
```

### Usage Pattern

```cpp
#include "tilemap/TileMap.h"

// 1. Load tilemap from TMX file
auto tileMap = TileMap::LoadFromFile("maps/dungeon.tmx");

// 2. Access underlying Tileson map for terrain lookup
tson::Map* tsMap = tileMap->GetMap();
int tileId = tsMap->getTileAtPosition(Vec2i(10, 15));

// 3. Extract collision grids for pathfinding
TileGrid* collisionGrid = tileMap->GetTileGrid("Path");  
PathFinder* pathFinder = tileMap->GetPathFinder("Path");

// 4. Navigate using pathfinder
Vec2i startPos = Vec2i(5, 5);
Vec2i endPos = Vec2i(50, 30);

if (pathFinder->PrepareForSearch(startPos, endPos)) {
    pathFinder->Search();
    
    if (pathFinder->Status == PathResult::COMPLETE) {
        auto path = pathFinder->GetResult();
        // path is std::vector<pair<int,int>> ordered from target back to start
        // Use rubber banding for smoother path
        pathFinder->RubberBandRawResult();
        path.sort();  // Reverse to get start -> end
    }
}

// 5. World-to-grid queries for movement
Vec2f characterWorldPos = Vec2f(120.5f, 450.2f);
Vec2i tileCell = tileMap->World2Grid(characterWorldPos);
bool canWalk = collisionGrid->HasValue(tileCell.x, tileCell.y, 0);  // 0 = walkable
```

---

## 6. Path Finding

**Location**: `engine/source/engine/ai/PathFinding/`

### Algorithm Options

Two distinct algorithms available via `Method` enum:

#### A* Search (Default)

- **Complexity**: O(n log n) worst case per search
- **Use Cases**: Single-source single-target queries on grids where dynamic obstacles exist
- **Heuristic Options**:
  - `OCTILE` (default): Optimized for diagonal+orthogonal movement
  - `MANHATTAN`: L1 distance for 4-directional only
  - `CHEBYSHEV`: Chessboard distance (King moves)
  - `EUCLIDEAN`: Straight-line distance

#### Floyd-Warshall Algorithm

- **Complexity**: O(n³) precomputation (one-time)
- **Use Cases**: All-pairs shortest paths on small, static grids
- **Advantages**: Subsequent queries are O(1) path reconstruction

### Type Parameters

```cpp
template<typename _int = int16_t, typename _ft = float>
class PathFinder2DGrid {
    // _int: Position coordinate type (grid indices)
    // _ft: Cost/dist ance metric float precision
};
```

### Configuration Properties

| Property | Default | Effect |
|----------|---------|--------|
| `Method` | `Method::ASTAR` | Select algorithm (ASTAR / ROY_FLOYD_WARSHALL) |
| `HeuristicOption` | `Heuristic::OCTILE` | Heuristic type for A* (ignored for FFW) |
| `HMultiplier` | `1.0f` | Scale heuristic influence (higher = more greedy) |
| `IsBlocked(int row, int col)` | `std::function` | Collision checker (REQUIRED for A*) |
| `SetOpenListColor(int row, int col)` | `std::function` | Debugger visualization hook (OPTIONAL) |
| `SetClosedListColor(int row, int col)` | `std::function` | Closed list visualization (OPTIONAL) |
| `TracePath()` | `std::function` | Final path drawing callback (OPTIONAL) |

### Initialization

#### A* Initialization

```cpp
// Must configure IsBlocked BEFORE initializing
pathFinder.IsBlocked = [=](int row, int col) {
    // Return true if cell is walkable obstacle
    return !walkableGrid[row][col];
};

// Initialize grid dimensions
pathFinder.Init(rowCount, colCount);

// Prepare starting search conditions
pathFinder.PrepareForSearch(Vec2i(startRow, startCol), 
                            Vec2i(endRow, endCol));
```

#### Floyd-Warshall Initialization

```cpp
// Same IsBlocked setup required
auto rfw = pathFinder;
rfw.Method = Method::ROY_FLOYD_WARSHALL;

// IsBlocked defines adjacency weights implicitly
rfw.Init(rowCount, colCount);  // Performs O(n³) all-pairs analysis
```

### Search Execution

#### A* One-Step Mode (Interactive/Visualizing)

```cpp
while (pathFinder.Status != PathResult::IDLE && 
       pathFinder.Status != PathResult::IMPOSSIBLE &&
       pathFinder.Status != PathResult::COMPLETE) {
    pathFinder.OneStep();  // Execute ONE search step
    
    // Visualize progress
    if (pathFinder.SetClosedListColor) {
        auto [x, y] = pathFinder.CloserHead();
        pathFinder.SetClosedListColor(x, y);
    }
}

// Retrieve result
if (pathFinder.Status == PathResult::COMPLETE) {
    auto pathToDraw = pathFinder.Result;  // Ordered from END to START
    pathFinder.RubberBandRawResult();     // Optional simplification
}
```

#### Full Search (Blocking)

```cpp
pathFinder.Search();  // Runs full A*/FFW until completion

switch (pathFinder.Status) {
case PathResult::COMPLETE: {
    auto result = pathFinder.GetResult();  // Ordered [end, ..., start]
    std::reverse(result.begin(), result.end());  // Now [start, ..., end]
    break;
}
case PathResult::IMPOSSIBLE:
    // Target unreachable
    break;
default:
    break;
}
```

### Results Retrieval

```cpp
std::vector<pair> Result;  // Member variable: populated upon completion

// For visual debugging
void TracePath();  // Called automatically after successful search

// Rubber banding simplification (removes unnecessary waypoints)
void RubberBandRawResult() noexcept;

// Collect internal state for manual path reconstruction
void CollectRawPathFindingReuslt() noexcept;
```

### Status Codes

```cpp
enum class PathResult {
    IDLE,       // Not yet processed, never initialized
    PROCESSING, // Intermediate state (only during OneStep iteratively)
    COMPLETE,   // Path found successfully
    IMPOSSIBLE  // No valid path exists
};
```

### Example: Complete Pathfinding Flow

```cpp
PathFinder2DGrid<> finder;

// Configure collision detection
finder.Method = Method::ASTAR;
finder.HeuristicOption = Heuristic::OCTILE;
finder.HMultiplier = 1.0f;

finder.IsBlocked = [&](int r, int c) {
    return levelData[r][c] == WALL;
};

// Setup grid based on level dimensions
int h = levelHeight;
int w = levelWidth;
finder.Init(h, w);

// Define search bounds
finder.PrepareForSearch(Vec2i(5, 5), Vec2i(50, 50));

// Run search either interactively or all-at-once
finder.Search();

if (finder.Status == PathResult::COMPLETE) {
    // Path stored from target backwards
    auto path = finder.Result;  
    
    // Simplify path to reduce waypoints
    finder.RubberBandRawResult();
    
    // Path now optimal
    std::reverse(path.begin(), path.end());
    
    // Draw or use path
    for (auto point : path) {
        moveCharacterTo(Grid2World(Vec2i(point)));
    }
} else {
    LOG_ERROR("No path exists");
}
```

---

## 7. Service Locator

**Location**: `engine/source/engine/core/service-locator/`

### Overview

Global service registry pattern allowing subsystem decoupling. Services registered once, accessed anywhere by type key.

### API

```cpp
class ServiceLocator {
    // Register service instance
    template<class ServiceType>
    static void Register(ServiceType* instance);
    
    // Get service instance by type
    template<class ServiceType>
    static ServiceType& Get();
    
    // Check if service is registered
    template<class ServiceType>
    static bool IsRegistered();
    
    // Unregister (cleanup)
    template<class ServiceType>
    static void Unregister();
};
```

**Usage Pattern:**
```cpp
// Initialization
ServiceLocator::Register(&audioManager);
ServiceLocator::Register(&timer);

// Anywhere in code:
audioManager.Stop();
Timer& t = ServiceLocator::Get<Timer>();
```

---

## 8. Threading Infrastructure

**Location**: `engine/source/engine/core/thread/`

### ThreadPool

Work-stealing parallel execution:

```cpp
class ThreadPool {
public:
    explicit ThreadPool(size_t numThreads);
    ~ThreadPool();
    
    // Submit task to worker queue
    void Enqueue(std::function<void()> task);
    
    // Get number of workers
    size_t Size() const;
};
```

### ConcurrentQueue

Thread-safe bounded/unbounded queues:

```cpp
// Templated concurrent queue (thread safe)
template<typename T>
class ConcurrentQueueTC {
    void push(T item);
    Item pop();  // Blocks if empty
    bool tryPop(T& out);  // Non-blocking
    bool Empty() const;
};

// Non-contended version (faster for lock-free designs)
template<typename T>
class ConcurrentQueueNC {
    void push_front(T item);  // Push to front
    T pop_front();            // Pop from front
    bool empty() const;
};
```

---

*API Reference Documentation - LongMarch Engine Core*
