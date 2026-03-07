# LongMarch Engine - Asset Manager Documentation

## Generated: March 7, 2026
**Location**: `DOC/3/` directory

**Source Files**: 
- `engine/source/engine/core/asset-manager/ResourceManager.h` (551 lines)
- `engine/source/engine/core/asset-manager/AssetLoader.h` (313 lines)
- `engine/source/engine/core/asset-manager/header/header.h`

---

## Overview

This documentation comprehensively covers the **Asset Manager subsystem** of LongMarch Engine (C++ 20, OpenGL backend). All documentation is derived directly from C++ header files.

### Purpose

The Asset Manager provides:
1. Generic templated resource management system using `ResourceManager<T>`
2. Singleton pattern with thread-safe access via `GetInstance()`
3. Async loading support using `std::future`/`std::promise`
4. File modification watching for hot-reload workflows
5. Callback notifications on resource completion

---

## ResourceManager<T> Template Class

### Type Definitions

```cpp
using ResourcePtr      = std::shared_ptr<T>;                      // Strong reference
using ResourceFuture   = std::shared_future<ResourcePtr>;         // Async result holder
using ResourceCallback = std::function<void(ResourcePtr&)>;       // Completion handler
using ResourcePromise  = std::promise<ResourcePtr>;               // Async setter
using ResourceLoadFromFile = std::function<ResourcePtr(const fs::path&)>;  // Custom loader function
```

### Key Structures

#### ResourceTask

The primary handle used internally for managing async resource operations. Represents either a fully loaded resource or a future awaiting completion.

**Methods:**
- `bool IsFutureValid() const noexcept` - Checks if future contains valid shared state
- `void SetCallback(const ResourceCallback&)` - Registered callback invoked once on successful load
- `[[nodiscard]] ResourcePtr TryGet()` - Non-blocking check, returns nullptr if not ready
- `[[nodiscard]] ResourcePtr Get()` - Blocking call; waits until resource is loaded or throws exception
- `operator->()` - Redirects to `Get()` allowing pointer semantics
- `operator bool() const noexcept` - Checks if resource exists (non-null after get)

Callbacks are persistent and called immediately if resource already available.

#### ResourceHandle

An RAII wrapper that can hold either a direct `ResourcePtr` or a pending `ResourceTask`, allowing uniform treatment of synchronous and async loads.

**Construction:**
```cpp
// Constructor accepting task
explicit ResourceHandle(const std::shared_ptr<ResourceTask>& task_);

// Converting constructor from inner ResourceTask
ResourceHandle(const ResourceTask& task_);

// Assignment from ResourcePtr (promotes to task-based future)
ResourceHandle& operator=(const ResourcePtr& ptr_) noexcept;
```

**Operators:**
- Returns internal `ResourceTask*` via arrow operator (`->`)
- Accesses underlying `ResourceTask&` via dereference (`*`)
- Converts to `ResourceTask` when used in contexts requiring direct task access
- `operator bool()` returns true if holding a valid task/future

#### Public API Reference

**Singleton Access:**
```cpp
static ResourceManager* GetInstance() noexcept;
```
Returns static instance unique per template instantiation T.

**Manual Resource Registration:**
```cpp
void AddResource(const std::string& Name, const fs::path& filePath, const ResourcePtr& resource) noexcept;
```
Registers already-created resource. Replaces any previously owned resource under same name. Fulfills all pending promises.

**Custom Load Implementation:**
```cpp
void SetLoadFromFileFunc(const ResourceLoadFromFile& func) noexcept;
bool HasLoadFromFileFunc() const noexcept;
```
Sets or queries the custom loader function required for `LoadFromFile` operations.

**File-Based Loading:**
```cpp
ResourceHandle LoadFromFile(const std::string& Name, const fs::path& filePath);
ResourceHandle LoadFromFileAsync(const std::string& Name, const fs::path& filePath);
```
Both methods require prior setup via `SetLoadFromFileFunc()`. The async variant spawns background loading, blocks only briefly while setting up futures.

**Optional Retrieval:**
```cpp
[[nodiscard]] ResourceHandle TryGet(const std::string& Name);
```
Attempts non-blocking retrieval; if missing: attempts to reload from known path OR generates a fresh promise/future pair for deferred fulfillment by another thread/component.

**Lifecycle Management:**
```cpp
void RemoveAll() noexcept;                // Releases all strong references (keeps futures valid)  
void Remove(const std::string& NameOrPath) noexcept;  // Removes single resource by name or matching path
bool Has(const std::string& NameOrPath) const noexcept;  // Queries existence
```

**Enumeration Queries:**
```cpp
std::vector<std::string> GetAllNames() const noexcept;                  // Alphabetically sorted names
std::vector<fs::path> GetAllPaths() const noexcept;                     // Alphabetically sorted paths
std::map<std::string, fs::path> GetAllNamePaths() const noexcept;       // Name-to-path mapping
LongMarch_Vector<ResourcePtr> GetAllResources() const noexcept;         // All loaded resources
const std::string GetName(const ResourceTask& resource) const noexcept; // Reverse lookup by resource
const fs::path GetPath(const ResourceTask& resource) const noexcept;    // Reverse lookup by resource
const std::pair<std::string, fs::path> GetNamePathPair(const ResourceTask& resource) const noexcept; // Full metadata
```

All enumeration queries return alphabetically sorted results.

**Design Notes:**
- Uses `LongMarch_UnorderedMap_flat` instead of `std::unordered_map` to avoid mixing allocator strategies
- Implements core locking via `BaseAtomicClassNC` (lockless atomic for singleton instances)
- Thorough null-checking and explicit path resolution before resource operations
- Promotes error-failure early: `ENGINE_EXCEPT_IF` guards prevent silent failures

---

## AssetLoader Base Class

### Purpose

Provides framework for asset loading pipelines with support for sync/async modes, file watching, and callback mechanisms.

### Architecture Overview

```mermaid
graph TB
    App[Application Code]
    AL[AssetLoader Static Interface]
    L{Loader}
    Sync[Synchronous Loader]
    Async[AsyncLoader]
    WatchQueue[Watch Queue]
    LoadQueue[Async Load Queue]
    CB[Async Callback + MainThread Callback]
    
    App --> AL
    AL -->|Sync Option=false| Sync
    AL -->|Async+MainCB=True| Async
    Sync --> Notify[Notify()]
    Async --> Notify
    Async -->.watched.-> WatchQueue
    Async -->.managed.-> LoadQueue
    WatchQueue -->|Update| DL
    LoadQueue -->|Update| CB
```

### Loader Base Structure

**Core Attributes:**
- `std::atomic_bool m_loaded{false}` - Tracks completion status
- `Options m_options` - Struct containing Asynchronous flag and Watch toggle
- `fs::path m_path` - Target file path
- `std::filesystem::file_time_type m_lastTimeWritten` - Used only when `Watch=true`
- `AsyncCallBack m_callback` - Must override in subclass

**Public Interface:**
- `const fs::path& Path() const` - Query current target path
- `void Notify()` - Performs actual load in detached thread
- `void Update()` - Called periodically in main loop, executes callbacks
- `bool IsLoaded() const` - Thread-safe query

### AsyncLoader Subclass

Designed for background loading with automatic callback dispatch upon completion.

```cpp
// Override Notify() - uses plain std::thread(...).detach()
void Notify() override

// Override Update() - runs MainThreadCallback when ready
void Update() override
```

### Static Load Interface Methods

```cpp
// Synchronous (blocking) variant - requires options.Asynchronous=false
inline static void Load(const fs::path& relativePath, const AsyncCallBack& asyncCallback, const Options& options)

// Async variant - requires MainThreadCallback and options.Asynchronous=true
inline static LoaderRef Load(const fs::path& relativePath, const AsyncCallBack& asyncCallback, const MainThreadCallBack& mainThreadCallback, const Options& options, bool managedAsync)
```

### Queue Management & File Watching

Three timers/services handle different aspects:

1. **s_watcherTimer** (2.0s period): Triggers periodic file-modification checks
2. **[s_watcherQueue](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/thread/thunk_util.h#L30-L30)**: FIFO queue of loaders requiring modification monitoring
3. **S_asyncLoaderQueue**: FIFO queue of managed async loaders awaiting completion polling

Watcher mechanism: On timer tick, peek all watched loaders, compare `last_write_time`, re-trigger [`Notify`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/external/imgui/misc/freetype2/src/tools/glnames.h#L89-L91) on changed assets.

---

## Common Use Cases

### Basic Loading (Blocking)

```cpp
using longmarch::AssetLoader;

// 1. Define custom load function for your resource type T
Texture::ResourcePtr MyTextureLoader(const fs::path& p) {
    return MemoryManager::make_shared<Texture>(p);
}

// 2. Set global load implementation early (once per app lifetime)
ResourceManager<Texture>::GetInstance()->SetLoadFromFileFunc(MyTextureLoader);

// 3. Blockingly load texture from disk
auto texHandle = ResourceManager<Texture>::GetInstance()
                     ->LoadFromFile("my_texture", "assets/textures/skybox.tga");

// 4. Retrieve loaded texture (blocks until loaded if just now started)
auto* tex = texHandle->Get();
```

### Background Loading with Callback (Recommended)

```cpp
struct Options opts{ true, false };  // async mode, no watching

// Main thread callback executed when load completes
auto notifyOnMain = [](Texture::ResourcePtr& texPtr) {
    printf("Background load done! Texture size=%dx%d\n", texPtr->width(), texPtr->height());
};

// Async loader object will track progress and invoke callbacks
AssetLoader::Load(
    "skybox",
    [](const fs::path& p)->DataSourceRef { /* heavy I/O here */ },
    notifyOnMain,
    opts,
    managedAsync=true   // auto-tracks in s_asyncLoaderQueue
);

// Continue executing game logic while load happens...

// In main loop update function:
while(!TextureLoaderQueue.empty()) {
    auto loader = TextureLoaderQueue.pop_front();
    loader->Update();  // runs main-thread callbacks
}
```

### Watching Assets For Hot Reload

For editor/dev workflows where artists change textures/models mid-session:

```cpp
using longmarch::AssetLoader;

// Enable watch mode
AssetLoader::Options opts{true, true};  // async + watch

auto refOpt = AssetLoader::Load(
    "custom_model",
    modelLoadingImpl,
    [](DataSourceRef data)->void {/* update GPU buffers etc */},
    opts,
    managedAsync=true
);

// In main loop:
AssetLoader::Update();  // automatically watches file timestamps, reloads if modified
```

When source file changes on disk, engine automatically triggers refresh cycles across relevant loaders.

### Promise-Based Deferred Loading

Useful for dependency graphs (e.g., material waits for texture to finish):

```cpp
// No existing cache entry exists? Generate fresh future/promise pair
auto handle = ResourceManager<Texture>::GetInstance()->TryGet("some_unique_name");

// Another system starts loading concurrently, fulfilling promise later
defer_loader_task.promise.set_value(std::make_shared<Texture>(full_path));

// Original call-site receives shared_ptr seamlessly, regardless of timing
auto* finalTexture = handle->Get();  // Blocks briefly if still loading
```

### Error Handling

Every public API uses C++ exceptions wrapped by [`ENGINE_EXCEPT`](file:///media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/source/engine/utility/ErrorUtil.h#L12-L12) macro. Common scenarios:

- `ENGINE_EXCEPT_IF(path_not_exists, message)`
- `ENGINE_EXCEPT(custom_load_func_missing, "No LoadFromFile registered")`
- `ENGINE_EXCEPTIF(future_returns_nullptr, reason_string)`

All loader implementations should throw on failure; do not silently skip invalid assets.

---

## Cross-References

| Term | See Also |
|------|----------|
| ResourceManager | Core template used throughout engine core / external libraries |
| AssetLoader | High-level interface above individual loaders |
| FileSystem | Protocol resolution for "asset://" paths |
| Skeleton | Animation integration (see Scene Graph docs) |
| Material | Mesh material assignments via AI_MATKEY_* |

---

## Architecture Principles

### 1. Template-Derived Uniqueness

Each `ResourceManager<T>::GetInstance()` returns unique singleton instance, enabling isolation between resource families without runtime polymorphism overhead.

### 2. Future/Promise Coordination

Resource availability may span multiple threads/futures. The design prioritizes correct sequencing over speed: blocking gets wait appropriately but allow parallelism where safe.

### 3. Callback-Native Async Pattern

Rather than forcing manual synchronization primitives, completion notifications flow naturally through lambdas/callbacks aligned with render loop structure.

### 4. Decoupled Load Logic

Custom loader functions completely separate definition from usage: engine knows how to schedule loads but defers concrete parsing/loading to application-provided functions.

---

## Version Information

| Component | Version Date | Notes |
|-----------|--------------|-------|
| C++ Standard | C++20 | Visual Studio 2019 16.8+ |
| Graphics API | OpenGL 4.5 | Primary runtime target |
| Vulkan Support | Experimental | Feature parity TBD |
| Documentation Generator | Manual/Expert | Based on skill instructions |

---

*LongMarch Engine Asset Manager Documentation Summary - v1.0*

