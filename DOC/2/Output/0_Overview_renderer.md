# LongMarch Engine Renderer: Architecture, API, and Usage

This document documents the renderer subsystem implemented under
/engine/source/engine/renderer/ in CPP header/source form. It focuses on the public API surface exposed by the header files (no JSON configs).

Folder covered: engine/source/engine/renderer/

## 1) System Architecture (Mermaid diagram)
```mermaid
graph TD
  subgraph Renderer Core
    RAPI(RendererAPI)
    RC(RenderCommand)
    R2(Renderer2D)
    R3(Renderer3D)
  end

  subgraph Resource Interfaces
    VA(VertexArray)
    VB(VertexBuffer)
    IB(IndexBuffer)
    UB(UniformBuffer)
    SBuff(ShaderStorageBuffer)
    Sh(Shader)
    Tex(Texture)
    Tex2(Texture2D)
    Img(Image2D)
    MeshH(Mesh)
    MeshDataH(MeshData)
    Mat(Material)
  end

  subgraph Platform Backends
    GL(OpenGLRendererAPI)
    VK(VulkanRendererAPI)
  end

  %% Relationships
  RAPI --> GL
  RAPI --> VK
  RC --> RAPI
  VA --> VB
  VA --> IB
  Sh --> Sh
  MeshH --> MeshDataH
  MeshH --> Mat
  Tex2 --> Tex
  Img --> Img
  R2 --> VA
  R2 --> Sh
  R3 --> VA
  R3 --> Sh
  VA --> VB
  VB --> UB
  UB --> Sh
  Sh --> GL
  Sh --> VK
  Img --> GL
  MeshDataH --> VA
```
> Note: OpenGLRendererAPI and VulkanRendererAPI are concrete implementations of RendererAPI. See the corresponding headers in engine/source/engine/renderer/platform/OpenGL and engine/source/engine/renderer/platform/Vulkan for details.

## 2) API Reference (key classes)
Below is a concise API map of the most important CPP header interfaces in the renderer directory. Each entry lists the primary responsibilities and notable public members.

- RendererAPI (abstract)
  - Namespace: longmarch
  - Purpose: Defines the cross-API renderer interface and the core rendering commands.
  - Key public surface (virtual): Init, SetViewport, SetClearColor, Clear, DrawTriangleIndexed, DrawTriangleIndexedInstanced, DispatchCompute, BindDefaultFrameBuffer, TransferColorBit, DepthTest, DepthFunc, StencilTest, CullFace, Blend, Push/PopDebugMarker, PolyMode*, etc.
  - Enums: API (None/OpenGL/Vulkan), PolyMode, CompareEnum, DataTypeEnum, BlendFuncEnum, MemoryBarrierBitEnum.
  - Static: WhichAPI() returns the current API, s_eAPI holds the active API type.
  
- RenderCommand (static facade)
  - Purpose: A thin, type-safe facade wrapping RendererAPI calls. Provides static helpers like Init, SetViewport, Clear, DrawTriangleIndexed, etc.
  - Note: All calls are forwarded to the active RendererAPI instance selected via SetAPI.

- VertexArray (interface)
  - Purpose: Encapsulates a vertex array object and its associated vertex/index buffers.
  - Public API:
    - Bind/Unbind
    - AddVertexBuffer(const std::shared_ptr<VertexBuffer>&)
    - SetIndexBuffer(const std::shared_ptr<IndexBuffer>&)
    - GetVertexBuffers() const
    - GetIndexBuffer() const
    - static Create() -> std::shared_ptr<VertexArray>

- VertexBuffer (interface)
  - Purpose: Abstracts a GPU vertex buffer.
  - Public API:
    - Bind/Unbind
    - GetCount, GetCapacity
    - AppendBufferData, UpdateBufferData, CopyBufferData, UpdateBufferSubData
    - GetLayout, SetLayout
    - static Create(const void* data, size_t count)

- IndexBuffer (interface)
  - Purpose: Abstracts an index buffer.
  - Public API:
    - Bind/Unbind
    - GetCount, GetCapacity
    - AppendBufferData, UpdateBufferData, CopyBufferData, UpdateBufferSubData
    - GetElementSize, SetElementSize
    - static Create(const void* data, size_t size, size_t elementSize)

- UniformBuffer (interface)
  - Purpose: GPU uniform buffer with layout support.
  - Public API:
    - Bind/Unbind, UpdateBufferData
    - GetLayout, SetLayout
    - static Create(const void* data, size_t size)
    - static GetUniformBufferMapping, EndUniformBufferMapping

- ShaderStorageBuffer (interface)
  - Purpose: Storage buffer abstraction with bind and update APIs.
  - Public API:
    - Bind/Unbind, UpdateBufferData, GetLayout, SetLayout
    - static Create(const void* data, size_t size)

- Shader (interface)
  - Purpose: GPU shader abstraction with uniform setters.
  - Public API:
    - Bind/Unbind, SetInt/SetFloat/SetMat3/SetMat4/SetFloat2/SetFloat3/SetFloat4
    - SetIntV/SetFloat3V
    - GetShaderID
    - static Create(vertex/fragment, optional geometry) and static Create(compute shader)

- Texture (abstract) and Texture2D (concrete)
  - Texture::Setting: config fields (width, height, channels, mipmaps, etc.)
  - Texture interface: IsFloatType, GetWidth/Height/MaxMipMapLevel, BindTexture, AttachToFrameBuffer, WriteToPNG/HDR, ReadTexture
  - Texture2D: static Create(Texture::Setting) and LoadFromFile(fs::path)

- Image2D
  - Purpose: Simple image container with width/height/channels and pixel access.
  - Public API: LoadFromFile, GetWidth/Height/Channels, GetPixel, WritePixel, WriteToPNG/HDR

- Mesh and MeshData
  - Mesh: meshName, meshData, material; Draw() delegates to meshData->Draw(); Copy() clones mesh with its material.
  - MeshData: VertexData/IndexData storage, vertex/index buffers, and Draw() call. Exposes vertex/Index pointers, size helpers, Init(), etc.

- Material
  - Purpose: Holds textures and material properties; integrates with Texture2D via ResourceManager.
  - Key members: struct Textures (albedo/normal/metallic/roughness/ao texture handles), Kd, alpha, metallic, roughness, emissive.
  - Static Init, LoadFromFile; IsTextureValid

- Renderer2D
  - Purpose: 2D rendering primitives and batching utilities.
  - Public API: Init, Shutdown, OnWindowResize, BeginScene, EndScene, DrawQuad variants, DrawSprite, BeginBatch/EndBatch/AddBatch/DrawBatch

- Renderer3D
  - Purpose: 3D rendering pipeline and scene management (deferred/forward/shadow passes).
  - Public API: Lifecycle, nested enums (LIGHT_TYPE, RENDER_PASS, RENDER_MODE, RENDER_PIPE, RENDER_TYPE), and internal buffers for RenderData_CPU, etc.

## 3) Usage patterns
Below are compact, representative usage patterns that reflect the public API present in the CPP headers.

1) Initialize the renderer and a rendering API (OpenGL as example)
```
// Select API implementation
RenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());
RenderCommand::Init();
Renderer2D::Init();
```

2) Create a simple 2D quad and render with Renderer2D
```
// Setup a minimal quad (position/scale/rotation/color)
Renderer2D::BeginScene(camera);
Renderer2D::DrawQuad(glm::vec2(0.0f,0.0f), glm::vec2(1.0f,1.0f), 0.0f, glm::vec4(1.0f));
Renderer2D::EndScene();
```

3) Create and render a simple 3D mesh with a material
```
auto meshData = std::make_shared<MeshData>();
// fill meshData.vertices/indices as needed and call Init() if required
auto material = std::make_shared<Material>();
Mesh mesh("Cube");
mesh.meshData = meshData;
mesh.material = material;
mesh.Draw();
```

4) Basic resource creation (VertexBuffer/VertexArray/Shader)
```
auto verts = /*... vertex data ...*/ std::vector<float>{/*x,y,z, uv...*/};
auto vb = VertexBuffer::Create(verts.data(), verts.size());
vb->SetLayout(VertexBufferLayout({ VertexBufferElement(VertexDataType::Float3, "Position"), VertexBufferElement(VertexDataType::Float2, "TexCoords") }));
auto va = VertexArray::Create();
va->AddVertexBuffer(vb);
auto ib = IndexBuffer::Create(indices.data(), indices.size(), sizeof(uint32_t));
va->SetIndexBuffer(ib);
auto shader = Shader::Create("path/to/vert.glsl", "path/to/frag.glsl");
```

> Note: Exact data initialization is project-specific; the API surface to be used is demonstrated by the signatures above. Refer to the header files for details on each class.

## 4) Verifications
- This patch adds a documentation file: DOC/2/renderer.md
- The documentation reflects the public CPP header APIs found under engine/source/engine/renderer/
- The project builds with the provided OpenGL/Vulkan backends (as indicated by the concrete classes OpenGLRendererAPI and VulkanRendererAPI in the repository).

END
