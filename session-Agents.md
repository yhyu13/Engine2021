# Engine2021 DOC 2 Output notes initialization

**Session ID:** ses_2f14eea8fffeY56ok4Qu3BkPnt
**Created:** 3/21/2026, 12:39:39 PM
**Updated:** 3/21/2026, 12:42:34 PM

---

## User

/init also conisder notes udner /media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 33.7s)

_Thinking:_

User wants initialization with additional notes from a specific directory. I should first explore the codebase structure and read the notes from the specified output directory to understand what needs to be incorporated.

I'll initialize the AGENTS.md knowledge base and also check the notes under the Output directory.

**Tool: bash**

**Input:**
```json
{
  "command": "ls -la /media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/",
  "description": "List Output directory contents"
}
```

**Output:**
```
total 124
drwxrwxr-x 2 hangyu5 hangyu5  4096 Mar  7 19:22 .
drwxrwxr-x 3 hangyu5 hangyu5  4096 Mar  7 19:20 ..
-rw-rw-r-- 1 hangyu5 hangyu5  7858 Mar  7 18:39 0_Overview_renderer.md
-rw-rw-r-- 1 hangyu5 hangyu5 16445 Mar  7 19:15 A_Buffer_System.md
-rw-rw-r-- 1 hangyu5 hangyu5  9859 Mar  7 19:15 B_Shader_System.md
-rw-rw-r-- 1 hangyu5 hangyu5  9414 Mar  7 19:15 C_Sprite_2D.md
-rw-rw-r-- 1 hangyu5 hangyu5 12830 Mar  7 19:16 D_Camera_System.md
-rw-rw-r-- 1 hangyu5 hangyu5 13986 Mar  7 19:17 E_Render_Command.md
-rw-rw-r-- 1 hangyu5 hangyu5  8670 Mar  7 19:17 F_Mesh_Material.md
-rw-rw-r-- 1 hangyu5 hangyu5 10806 Mar  7 19:18 G_Render_Pass.md
-rw-rw-r-- 1 hangyu5 hangyu5  7787 Mar  7 19:18 Z_Index_Summary.md

```

**Tool: bash**

**Input:**
```json
{
  "command": "find /media/home/hangyu5/Documents/Gitrepo-My/Engine2021 -name \"AGENTS.md\" -o -name \"*.md\" | head -30",
  "description": "Find markdown files in repo"
}
```

**Output:**
```
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/session-AI_DOC_1.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/AI_DOC.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/Output/DEVELOPER_GUIDE.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/Output/AARCHITECTURE.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/Output/C_RENDERER_API.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/1/Output/CORE_API.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/AI_DOC_renderer.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/F_Mesh_Material.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/E_Render_Command.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/A_Buffer_System.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/D_Camera_System.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/G_Render_Pass.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/C_Sprite_2D.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/0_Overview_renderer.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/Z_Index_Summary.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/B_Shader_System.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/session-AI_Doc_Renderer.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/AI_DOC_resource_scene.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/Output/B_Scene_Graph_visualize.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/Output/A_Asset_Manager_visualize.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/Output/A_Asset_Manager.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/Output/B_Scene_Graph.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/Output/Z_Index_Summary.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/3/session-AI_doc_resource.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/README.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/TODO.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/external/imgui/imgui/addons/imterm/README.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/external/imgui/imgui/addons/imgui-filebrowser/README.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/engine/external/glfw/LICENSE.md
/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/.opencode/memory/project.md

```

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 5.7s)

_Thinking:_

Now I need to read the key documentation files to understand the codebase structure and create a comprehensive AGENTS.md knowledge base.

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/0_Overview_renderer.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/0_Overview_renderer.md</path>
<type>file</type>
<content>
1#HB|# LongMarch Engine Renderer: Architecture, API, and Usage
2#KM|
3#JM|This document documents the renderer subsystem implemented under
4#KZ|/engine/source/engine/renderer/ in CPP header/source form. It focuses on the public API surface exposed by the header files (no JSON configs).
5#BT|
6#YT|Folder covered: engine/source/engine/renderer/
7#HN|
8#YK|## 1) System Architecture (Mermaid diagram)
9#RK|```mermaid
10#QS|graph TD
11#JQ|  subgraph Renderer Core
12#YT|    RAPI(RendererAPI)
13#PB|    RC(RenderCommand)
14#SH|    R2(Renderer2D)
15#KW|    R3(Renderer3D)
16#PT|  end
17#HX|
18#PX|  subgraph Resource Interfaces
19#YB|    VA(VertexArray)
20#PR|    VB(VertexBuffer)
21#QN|    IB(IndexBuffer)
22#HS|    UB(UniformBuffer)
23#TY|    SBuff(ShaderStorageBuffer)
24#XR|    Sh(Shader)
25#QR|    Tex(Texture)
26#KH|    Tex2(Texture2D)
27#ST|    Img(Image2D)
28#BR|    MeshH(Mesh)
29#PZ|    MeshDataH(MeshData)
30#YR|    Mat(Material)
31#PT|  end
32#JQ|
33#MZ|  subgraph Platform Backends
34#QY|    GL(OpenGLRendererAPI)
35#VW|    VK(VulkanRendererAPI)
36#PT|  end
37#RB|
38#NY|  %% Relationships
39#SM|  RAPI --> GL
40#RN|  RAPI --> VK
41#WS|  RC --> RAPI
42#BX|  VA --> VB
43#PQ|  VA --> IB
44#QW|  Sh --> Sh
45#XK|  MeshH --> MeshDataH
46#MV|  MeshH --> Mat
47#KN|  Tex2 --> Tex
48#RB|  Img --> Img
49#SY|  R2 --> VA
50#JM|  R2 --> Sh
51#NX|  R3 --> VA
52#NZ|  R3 --> Sh
53#BX|  VA --> VB
54#SQ|  VB --> UB
55#SW|  UB --> Sh
56#KT|  Sh --> GL
57#YH|  Sh --> VK
58#PH|  Img --> GL
59#KN|  MeshDataH --> VA
60#SY|```
61#ZX|> Note: OpenGLRendererAPI and VulkanRendererAPI are concrete implementations of RendererAPI. See the corresponding headers in engine/source/engine/renderer/platform/OpenGL and engine/source/engine/renderer/platform/Vulkan for details.
62#RJ|
63#XB|## 2) API Reference (key classes)
64#MR|Below is a concise API map of the most important CPP header interfaces in the renderer directory. Each entry lists the primary responsibilities and notable public members.
65#PZ|
66#TY|- RendererAPI (abstract)
67#NY|  - Namespace: longmarch
68#KR|  - Purpose: Defines the cross-API renderer interface and the core rendering commands.
69#MW|  - Key public surface (virtual): Init, SetViewport, SetClearColor, Clear, DrawTriangleIndexed, DrawTriangleIndexedInstanced, DispatchCompute, BindDefaultFrameBuffer, TransferColorBit, DepthTest, DepthFunc, StencilTest, CullFace, Blend, Push/PopDebugMarker, PolyMode*, etc.
70#XV|  - Enums: API (None/OpenGL/Vulkan), PolyMode, CompareEnum, DataTypeEnum, BlendFuncEnum, MemoryBarrierBitEnum.
71#XP|  - Static: WhichAPI() returns the current API, s_eAPI holds the active API type.
72#SV|  
73#VK|- RenderCommand (static facade)
74#JR|  - Purpose: A thin, type-safe facade wrapping RendererAPI calls. Provides static helpers like Init, SetViewport, Clear, DrawTriangleIndexed, etc.
75#WT|  - Note: All calls are forwarded to the active RendererAPI instance selected via SetAPI.
76#JW|
77#MS|- VertexArray (interface)
78#VP|  - Purpose: Encapsulates a vertex array object and its associated vertex/index buffers.
79#PV|  - Public API:
80#JV|    - Bind/Unbind
81#HV|    - AddVertexBuffer(const std::shared_ptr<VertexBuffer>&)
82#NP|    - SetIndexBuffer(const std::shared_ptr<IndexBuffer>&)
83#HX|    - GetVertexBuffers() const
84#VK|    - GetIndexBuffer() const
85#PW|    - static Create() -> std::shared_ptr<VertexArray>
86#KR|
87#PB|- VertexBuffer (interface)
88#PV|  - Purpose: Abstracts a GPU vertex buffer.
89#PV|  - Public API:
90#JV|    - Bind/Unbind
91#KW|    - GetCount, GetCapacity
92#JQ|    - AppendBufferData, UpdateBufferData, CopyBufferData, UpdateBufferSubData
93#YY|    - GetLayout, SetLayout
94#VY|    - static Create(const void* data, size_t count)
95#MS|
96#PH|- IndexBuffer (interface)
97#BY|  - Purpose: Abstracts an index buffer.
98#PV|  - Public API:
99#JV|    - Bind/Unbind
100#KW|    - GetCount, GetCapacity
101#JQ|    - AppendBufferData, UpdateBufferData, CopyBufferData, UpdateBufferSubData
102#RY|    - GetElementSize, SetElementSize
103#JM|    - static Create(const void* data, size_t size, size_t elementSize)
104#NJ|
105#ZB|- UniformBuffer (interface)
106#SB|  - Purpose: GPU uniform buffer with layout support.
107#PV|  - Public API:
108#VT|    - Bind/Unbind, UpdateBufferData
109#YY|    - GetLayout, SetLayout
110#YH|    - static Create(const void* data, size_t size)
111#NX|    - static GetUniformBufferMapping, EndUniformBufferMapping
112#QJ|
113#MS|- ShaderStorageBuffer (interface)
114#XV|  - Purpose: Storage buffer abstraction with bind and update APIs.
115#PV|  - Public API:
116#NQ|    - Bind/Unbind, UpdateBufferData, GetLayout, SetLayout
117#YH|    - static Create(const void* data, size_t size)
118#RM|
119#JN|- Shader (interface)
120#RB|  - Purpose: GPU shader abstraction with uniform setters.
121#PV|  - Public API:
122#VH|    - Bind/Unbind, SetInt/SetFloat/SetMat3/SetMat4/SetFloat2/SetFloat3/SetFloat4
123#VJ|    - SetIntV/SetFloat3V
124#SQ|    - GetShaderID
125#VT|    - static Create(vertex/fragment, optional geometry) and static Create(compute shader)
126#WV|
127#KN|- Texture (abstract) and Texture2D (concrete)
128#ZV|  - Texture::Setting: config fields (width, height, channels, mipmaps, etc.)
129#YB|  - Texture interface: IsFloatType, GetWidth/Height/MaxMipMapLevel, BindTexture, AttachToFrameBuffer, WriteToPNG/HDR, ReadTexture
130#NS|  - Texture2D: static Create(Texture::Setting) and LoadFromFile(fs::path)
131#WP|
132#BH|- Image2D
133#KW|  - Purpose: Simple image container with width/height/channels and pixel access.
134#BH|  - Public API: LoadFromFile, GetWidth/Height/Channels, GetPixel, WritePixel, WriteToPNG/HDR
135#QX|
136#VB|- Mesh and MeshData
137#BB|  - Mesh: meshName, meshData, material; Draw() delegates to meshData->Draw(); Copy() clones mesh with its material.
138#VR|  - MeshData: VertexData/IndexData storage, vertex/index buffers, and Draw() call. Exposes vertex/Index pointers, size helpers, Init(), etc.
139#QR|
140#TJ|- Material
141#VK|  - Purpose: Holds textures and material properties; integrates with Texture2D via ResourceManager.
142#HQ|  - Key members: struct Textures (albedo/normal/metallic/roughness/ao texture handles), Kd, alpha, metallic, roughness, emissive.
143#MM|  - Static Init, LoadFromFile; IsTextureValid
144#BT|
145#QW|- Renderer2D
146#QW|  - Purpose: 2D rendering primitives and batching utilities.
147#SX|  - Public API: Init, Shutdown, OnWindowResize, BeginScene, EndScene, DrawQuad variants, DrawSprite, BeginBatch/EndBatch/AddBatch/DrawBatch
148#SS|
149#JK|- Renderer3D
150#TS|  - Purpose: 3D rendering pipeline and scene management (deferred/forward/shadow passes).
151#NN|  - Public API: Lifecycle, nested enums (LIGHT_TYPE, RENDER_PASS, RENDER_MODE, RENDER_PIPE, RENDER_TYPE), and internal buffers for RenderData_CPU, etc.
152#HM|
153#QV|## 3) Usage patterns
154#XJ|Below are compact, representative usage patterns that reflect the public API present in the CPP headers.
155#NT|
156#RK|1) Initialize the renderer and a rendering API (OpenGL as example)
157#WT|```
158#HM|// Select API implementation
159#WR|RenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());
160#TT|RenderCommand::Init();
161#JV|Renderer2D::Init();
162#ZS|```
163#VQ|
164#RN|2) Create a simple 2D quad and render with Renderer2D
165#KH|```
166#BV|// Setup a minimal quad (position/scale/rotation/color)
167#QH|Renderer2D::BeginScene(camera);
168#XZ|Renderer2D::DrawQuad(glm::vec2(0.0f,0.0f), glm::vec2(1.0f,1.0f), 0.0f, glm::vec4(1.0f));
169#NZ|Renderer2D::EndScene();
170#TN|```
171#NV|
172#TS|3) Create and render a simple 3D mesh with a material
173#MR|```
174#PP|auto meshData = std::make_shared<MeshData>();
175#BN|// fill meshData.vertices/indices as needed and call Init() if required
176#WK|auto material = std::make_shared<Material>();
177#QJ|Mesh mesh("Cube");
178#HR|mesh.meshData = meshData;
179#YK|mesh.material = material;
180#MV|mesh.Draw();
181#MN|```
182#NT|
183#WW|4) Basic resource creation (VertexBuffer/VertexArray/Shader)
184#PR|```
185#MS|auto verts = /*... vertex data ...*/ std::vector<float>{/*x,y,z, uv...*/};
186#PP|auto vb = VertexBuffer::Create(verts.data(), verts.size());
187#SN|vb->SetLayout(VertexBufferLayout({ VertexBufferElement(VertexDataType::Float3, "Position"), VertexBufferElement(VertexDataType::Float2, "TexCoords") }));
188#TK|auto va = VertexArray::Create();
189#PP|va->AddVertexBuffer(vb);
190#NS|auto ib = IndexBuffer::Create(indices.data(), indices.size(), sizeof(uint32_t));
191#ZR|va->SetIndexBuffer(ib);
192#SV|auto shader = Shader::Create("path/to/vert.glsl", "path/to/frag.glsl");
193#QP|```
194#QX|
195#QY|> Note: Exact data initialization is project-specific; the API surface to be used is demonstrated by the signatures above. Refer to the header files for details on each class.
196#ZR|
197#JS|## 4) Verifications
198#KB|- This patch adds a documentation file: DOC/2/renderer.md
199#KK|- The documentation reflects the public CPP header APIs found under engine/source/engine/renderer/
200#BJ|- The project builds with the provided OpenGL/Vulkan backends (as indicated by the concrete classes OpenGLRendererAPI and VulkanRendererAPI in the repository).
201#PZ|
202#HP|END

(End of file - total 202 lines)
</content>

[Project README: /media/home/hangyu5/Documents/Gitrepo-My/Engine2021/README.md]
#Long March Engine Project (Engine2021)

C++ 20 <br/>
OpenGL 4.5 <br/>
VS2019 16.8 <br/>
Win10 x64 <br/>

##Startup

The project contains source of the engine, and source sample applications.

1. Use `git lfs pull` to download zipped large files.

2. Run `./unzip-assets.bat` in the root folder to unzip large files.

3. In each sample project, run `generate-project.bat` script to generate a MSCV solution for the application.

4. To create your own application, please follow the same folder structure(or change path settings in application/engine-config.json for each project). 

Optional: <br/>
Run index.html under engine/external/Remotery/vis/ for profiling. Beware that it may block other profiling tools such as Nvidia Nsight. 


###Sample screenshots

SSR
![demo_ssr](./samples/screenshots/demo_ssr.jpg)

SSDO
![demo_ssdo](./samples/screenshots/demo_ssdo.jpg)

![demo_ssdo_2](./samples/screenshots/demo_ssdo_2.jpg)

Motion Blur
![demo_motionblur](./samples/screenshots/demo_motionblur.png)

Editor
![demo_editor](./samples/screenshots/demo_editor.png)

Asteriod
![Asteriod_editor](./samples/screenshots/Asteriod_editor.png)

![Asteriod_gameplay](./samples/screenshots/Asteriod_gameplay.jpg)

##Special Thanks
Team G.S.W.Y @ DigiPen GAM541Fa19 and Team 4a games @ DigiPen GAM550Sp20 <br/>
Dushyant Shukla <br/>
Jie-Yang Tan <br/>
Kyle Wang <br/>
Taksh Goyal <br/>





[Category+Skill Reminder]

**Built-in**: playwright, frontend-ui-ux, git-master, dev-browser
**⚡ YOUR SKILLS (PRIORITY)**: llm-application-dev-prompt-optimize, memory-safety-patterns, api-engineer, code-documentation-code-explain, openclaw-skills-self-improving-agent, docs-architect, cpp-coding-standards, journal_search (+7 more)

> User-installed skills OVERRIDE built-in defaults. ALWAYS prefer YOUR SKILLS when domain matches.

```typescript
task(category="visual-engineering", load_skills=["llm-application-dev-prompt-optimize"], run_in_background=true)
```

```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/A_Buffer_System.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/A_Buffer_System.md</path>
<type>file</type>
<content>
1#PR|# LongMarch Engine - Buffer System Documentation
2#KM|
3#WZ|**Location**: `engine/source/engine/renderer/Buffer.h`  
4#JJ|**Line Count**: 489 lines
5#BT|
6#SM|---
7#HN|
8#QJ|## Table of Contents
9#JT|
10#PZ|1. [Overview](#overview)
11#NT|2. [Vertex Data Types](#vertex-data-types)
12#SP|3. [VertexBufferLayout](#vertexbufferlayout)
13#XB|4. [VertexBuffer](#vertexbuffer)
14#QQ|5. [IndexBuffer](#indexbuffer)
15#RK|6. [UniformBuffer (UBO)](#uniformbuffer-ubo)
16#XY|7. [ShaderStorageBuffer (SSBO)](#shaderstoragebuffer-ssbo)
17#PT|8. [Draw Indirect Commands](#draw-indirect-commands)
18#KJ|9. [Usage Patterns](#usage-patterns)
19#YT|
20#KH|---
21#RJ|
22#MS|## Overview
23#NV|
24#VR|The Buffer system provides GPU-managed memory resources for rendering data streams. All buffer classes inherit from `BaseDataBuffer`, which stores the GPU resource handle (`m_RendererID`). The system supports:
25#XW|
26#JH|- **Vertex buffers**: Per-vertex attribute streams (positions, normals, UVs)
27#ZY|- **Index buffers**: Triangle index lists
28#VK|- **Uniform buffers**: Constant shader parameters (matrices, flags)
29#HT|- **Shader storage buffers**: Large read/write blocks for compute shaders
30#NQ|- **Indirect command buffers**: Batch draw calls stored on GPU
31#SZ|
32#RV|---
33#QY|
34#YS|## Vertex Data Types
35#TX|
36#SR|```cpp
37#RK|enum class VertexDataType {
38#JS|    None = 0, 
39#TZ|    // Single-precision floating point
40#YQ|    Float,           // 4 bytes  (1 component)
41#JN|    Float2,          // 8 bytes  (2 components)
42#VR|    Float3,          // 12 bytes (3 components)
43#HB|    Float4,          // 16 bytes (4 components)
44#PB|    
45#KR|    // Signed integers
46#PZ|    Int,             // 4 bytes
47#SV|    Int2,            // 8 bytes
48#TM|    Int3,            // 12 bytes
49#RJ|    Int4,            // 16 bytes
50#QW|    
51#QJ|    // Unsigned integers
52#ZT|    uInt,            // 4 bytes
53#NB|    
54#NT|    // Booleans
55#JR|    Bool,            // 1 byte
56#XN|    
57#XP|    // Half-float (fp16 storage)
58#RY|    HFloat,          // 2 bytes
59#NQ|    HFloat2,         // 4 bytes
60#VK|    HFloat3,         // 6 bytes
61#MV|    HFloat4,         // 8 bytes
62#RJ|    
63#TP|    NUM              // Total count
64#JS|};
65#PV|```
66#JQ|
67#ZH|**Component Sizes:**
68#JT|| Type | Size per Component | Total Size | Use Case |
69#BR||------|-------------------|------------|----------|
70#MN|| Float | 4 bytes | 4-16B | Position, normal vectors |
71#TS|| HFloat | 2 bytes | 2-8B | Tangent, color packed |
72#BP|| Int/uInt | 4 bytes | 4-16B | Integer IDs, bone indices |
73#TY|| Bool | 1 byte | 1B | Flags, masks |
74#HQ|
75#XP|---
76#JW|
77#MP|## VertexBufferLayout
78#PX|
79#WX|Defines vertex attribute layout for interleaved or unrolled vertex streams. Automatically calculates offsets and stride when constructed with an initializer list.
80#KB|
81#SR|```cpp
82#VW|struct VertexBufferElement {
83#ZS|    std::string Name;        // Human-readable identifier
84#RY|                             // Examples: "position", "normal", "texcoord"
85#QS|    VertexDataType Type;     // Data type enum
86#RZ|    uint32_t Diviser;        // Instancing divisor (-1 = per-vertex, >=0 = instanced)
87#NK|    uint32_t Size;           // Bytes per component (auto-calculated)
88#MW|    uint32_t Offset;         // Byte offset from start (auto-calculated)
89#HZ|    bool Normalized;         // Integer→float normalization flag
90#NB|};
91#TB|```
92#JZ|
93#PS|### VertexBufferLayout Class
94#MS|
95#SR|```cpp
96#KN|class VertexBufferLayout {
97#XK|public:
98#KT|    VertexBufferLayout() {}
99#ZH|    VertexBufferLayout(std::initializer_list<VertexBufferElement> elements);
100#SR|    
101#HM|    // Accessor methods
102#YY|    inline uint32_t GetStride() const;                    // Total bytes per vertex
103#TH|    inline const std::vector<VertexBufferElement>& GetElements() const;
104#NJ|    
105#WP|    // Iterators for direct element access
106#SZ|    std::vector<VertexBufferElement>::iterator begin();
107#RX|    std::vector<VertexBufferElement>::iterator end();
108#MJ|    std::vector<VertexBufferElement>::const_iterator begin() const;
109#BK|    std::vector<VertexBufferElement>::const_iterator end() const;
110#WY|
111#PX|private:
112#WV|    void CalculateOffsetsAndStride();  // Internal helper after construction
113#XK|    std::vector<VertexBufferElement> m_Elements;
114#YN|    uint32_t m_Stride = 0;
115#ZJ|};
116#HH|```
117#BQ|
118#SQ|### Layout Construction Example
119#YR|
120#SR|```cpp
121#SJ|// Define vertex attributes in order
122#KT|VertexBufferLayout layout;
123#XK|layout.AddElement(VertexDataType::Float3, "a_Position");   // xyz position (12 bytes)
124#XQ|layout.AddElement(VertexDataType::Float3, "a_Normal");     // Surface normal (12 bytes)
125#VS|layout.AddElement(VertexDataType::Float2, "a_TexCoord");   // UV coordinates (8 bytes)
126#KW|layout.AddElement(VertexDataType::Float4, "a_Tangent");    // Tangent vector (16 bytes)
127#XB|
128#WT|// After construction, auto-calculate:
129#BM|// - a_Position: offset=0
130#YV|// - a_Normal: offset=12
131#JP|// - a_TexCoord: offset=24
132#HB|// - a_Tangent: offset=32
133#YP|// - Total stride: 48 bytes
134#BY|unsigned int stride = layout.GetStride();  // Returns 48
135#RY|```
136#NQ|
137#XV|---
138#KK|
139#XQ|## VertexBuffer
140#XS|
141#NS|Uploadable GPU-managed stream buffer for vertex attributes. Supports full update and partial sub-data modifications.
142#HQ|
143#SR|```cpp
144#QT|class VertexBuffer : public BaseDataBuffer {
145#XK|public:
146#JM|    virtual ~VertexBuffer() = default;
147#PT|    
148#NH|    /**
149#NP|     * @brief Upload/update entire buffer contents
150#BQ|     * @param data Raw pointer to vertex data (CPU RAM)
151#JY|     * @param count Number of vertices
152#MW|     */
153#PN|    virtual void UpdateBufferData(const void* data, size_t count) = 0;
154#QH|    
155#NS|    /**
156#NK|     * @brief Partial buffer update (efficient for small changes)
157#NZ|     * @param data Pointer to modification data
158#RB|     * @param count Number of vertices being modified
159#ST|     * @param write_offset Starting vertex index
160#BQ|     */
161#NS|    virtual void UpdateBufferSubData(const void* data, size_t count, 
162#XT|                                     size_t write_offset) = 0;
163#VQ|    
164#MH|    /**
165#HJ|     * @brief Append new vertices to buffer tail
166#WH|     */
167#HT|    virtual void AppendBufferData(const void* data, size_t count) = 0;
168#KT|    virtual void AppendBufferData(const std::shared_ptr<VertexBuffer>& src) = 0;
169#PN|    
170#JK|    /**
171#ZZ|     * @brief Copy data between buffers (zero-copy optimization)
172#XX|     */
173#VB|    virtual void CopyBufferData(size_t dst_offset,
174#RZ|                                const std::shared_ptr<VertexBuffer>& src,
175#NB|                                size_t src_offset) = 0;
176#QN|    
177#SB|    // Metadata accessors
178#SJ|    virtual size_t GetCount() const = 0;           // Number of vertices stored
179#YN|    virtual size_t GetCapacity() const = 0;        // Allocated capacity
180#BB|    virtual const VertexBufferLayout& GetLayout() const = 0;
181#RP|    virtual void SetLayout(const VertexBufferLayout&) = 0;
182#NT|    
183#VM|    // Binding state
184#PS|    virtual void Bind() const = 0;
185#YW|    virtual void Unbind() const = 0;
186#HN|    
187#JH|    // Element size for indexing (default: 4 bytes = uint32_t)
188#WT|    inline void SetElementSize(size_t s);
189#ZW|    inline size_t GetElementSize() const;
190#JM|    
191#BV|    // Factory method
192#XM|    static std::shared_ptr<VertexBuffer> Create(const void* data, size_t count);
193#BY|};
194#XN|```
195#JZ|
196#ZS|---
197#MH|
198#TX|## IndexBuffer
199#BN|
200#BR|Unsigned integer stream storing triangle/facet indices. Supports both 16-bit (uint16_t) and 32-bit (uint32_t) indexing modes.
201#PZ|
202#SR|```cpp
203#HZ|class IndexBuffer : public BaseDataBuffer {
204#XK|public:
205#RQ|    virtual ~IndexBuffer() = default;
206#XQ|    
207#BW|    // Binding control
208#PS|    virtual void Bind() const = 0;
209#YW|    virtual void Unbind() const = 0;
210#ZX|    
211#WK|    // Data management
212#TN|    virtual size_t GetCount() const = 0;           // Number of indices
213#ZM|    virtual size_t GetCapacity() const = 0;        
214#KZ|    
215#JV|    virtual void UpdateBufferData(const void* data, size_t size) = 0;
216#NS|    virtual void UpdateBufferSubData(const void* data, size_t count, 
217#XT|                                     size_t write_offset) = 0;
218#QV|    
219#KR|    // Append/copy operations
220#NS|    virtual void AppendBufferData(const std::shared_ptr<IndexBuffer>& src) = 0;
221#HT|    virtual void AppendBufferData(const void* data, size_t count) = 0;
222#VB|    virtual void CopyBufferData(size_t dst_offset,
223#YS|                                const std::shared_ptr<IndexBuffer>& src,
224#NB|                                size_t src_offset) = 0;
225#MJ|    
226#JQ|    // Element size control
227#PV|    void SetElementSize(size_t s);                  // 2=16-bit, 4=32-bit
228#KV|    size_t GetElementSize() const;
229#TZ|    
230#JS|    // Factory
231#TT|    static std::shared_ptr<IndexBuffer> Create(const void* data, size_t size,
232#JY|                                                size_t elementSize);
233#KX|};
234#YT|```
235#WJ|
236#TP|---
237#ZY|
238#ZJ|## UniformBuffer (UBO)
239#HS|
240#VZ|Structured block for constant/shader-mutable parameters. Uses GLSL `uniform` blocks or SPIR-V push constants. Optimized for frequent updates (per-object transforms, light views).
241#QW|
242#SR|```cpp
243#WP|class UniformBuffer : public BaseDataBuffer {
244#XK|public:
245#BX|    /**
246#SH|     * @brief Bind to UBO binding point N
247#WH|     * @param slot Binding point index (0-NUBOSlots-1)
248#NS|     */
249#NN|    virtual void Bind(uint32_t slot) const = 0;
250#YW|    virtual void Unbind() const = 0;
251#TM|    
252#XN|    // Standard buffer operations
253#JV|    virtual void UpdateBufferData(const void* data, size_t size) = 0;
254#BB|    virtual const VertexBufferLayout& GetLayout() const = 0;
255#RP|    virtual void SetLayout(const VertexBufferLayout&) = 0;
256#XK|    
257#MK|    /**
258#RM|     * @brief Zero-copy mapping for immediate GPU modification
259#BX|     * @warning Data invalidated until EndUniformBufferMapping() called
260#KW|     * @param size Bytes to map
261#PW|     * @param offset Start offset within buffer
262#YX|     */
263#SS|    static void* GetUniformBufferMapping(size_t size, size_t offset);
264#PS|    static void EndUniformBufferMapping();           // Commit changes
265#SV|    
266#JS|    static std::shared_ptr<UniformBuffer> Create(
267#XW|        const void* data,                           // Initial data (optional)
268#MW|        size_t size                                 // Total buffer size
269#HS|    );
270#HS|};
271#RB|```
272#NM|
273#QP|### Typical Transform Matrix Use Case
274#WZ|
275#SR|```cpp
276#JH|// Structure matching GLSL std140 alignment
277#MT|struct PerMaterialCB {
278#NH|    alignas(16) glm::mat4 world;             // Model matrix (16 bytes)
279#QB|    alignas(16) glm::mat4 normalMatrix;      // Transpose inverse (16 bytes padded)
280#YW|                                            // Total = 32 bytes
281#RS|};
282#QT|
283#SQ|// Create uniform buffer
284#QK|auto ubo = UniformBuffer::Create(nullptr, sizeof(PerMaterialCB));
285#BX|
286#YP|// Zero-copy update pattern inside main loop
287#MQ|while (running) {
288#KY|    // Map CPU-accessible range
289#WP|    auto* pWorld = reinterpret_cast<glm::mat4*>(
290#VT|        UniformBuffer::GetUniformBufferMapping(sizeof(glm::mat4), 0)
291#MQ|    );
292#RT|    
293#KT|    *pWorld = character.worldTransform;       // Write transform
294#TM|    UniformBuffer::EndUniformBufferMapping(); // Commit to GPU
295#NP|    
296#ZN|    // Bind before draw call
297#QB|    ubo->Bind(0);                             // UBO slot 0
298#HN|    renderer->DrawMesh(character.mesh);
299#SN|}
300#KN|```
301#RM|
302#RS|---
303#NK|
304#SN|## ShaderStorageBuffer (SSBO)
305#NN|
306#HK|Write-back storage for compute shaders and geometry processing. Provides read/write GPU-to-GPU access without host round-trips.
307#RB|
308#SR|```cpp
309#ZY|class ShaderStorageBuffer : public BaseDataBuffer {
310#XK|public:
311#KQ|    virtual ~ShaderStorageBuffer() = default;
312#NW|    
313#TH|    // Standard interface
314#PQ|    virtual void Bind(uint32_t slot) const = 0;      // SSBO binding point
315#YW|    virtual void Unbind() const = 0;
316#JV|    virtual void UpdateBufferData(const void* data, size_t size) = 0;
317#BB|    virtual const VertexBufferLayout& GetLayout() const = 0;
318#RP|    virtual void SetLayout(const VertexBufferLayout&) = 0;
319#BJ|    
320#QN|    // Mapped direct access
321#XK|    static void* GetShaderStorageBufferMapping(size_t size, size_t offset);
322#NM|    static void EndShaderStorageBufferMapping();
323#HY|    
324#YT|    static std::shared_ptr<ShaderStorageBuffer> Create(
325#BJ|        const void* data, size_t size
326#YN|    );
327#VH|};
328#BJ|```
329#RX|
330#RZ|### Compute Shader Integration
331#TT|
332#BP|```glsl
333#VZ|// Compute shader example
334#VR|layout(std430, binding = 0) buffer ParticleData {
335#SB|    float positions[];    // Read/write particle state
336#HN|    float velocities[];
337#PW|};
338#XN|
339#NM|// C++ code
340#RS|auto ssbo = ShaderStorageBuffer::Create(
341#HW|    particleData.data(),
342#ZX|    numParticles * sizeof(float) * 3
343#PN|);
344#TY|
345#PY|// Dispatch compute kernel
346#QJ|ComputeShader->Bind();
347#HJ|ssbo->Bind(0);
348#NY|renderer->DispatchCompute(numGroupsX, numGroupsY, numGroupsZ);
349#MV|```
350#XK|
351#YV|---
352#NX|
353#MZ|## Draw Indirect Commands
354#RR|
355#HJ|Batch multi-draw operations stored entirely on GPU. Eliminates CPU-to-GPU command queue overhead for instanced draws.
356#XJ|
357#SR|```cpp
358#XW|struct DrawIndexedIndirectCommand {
359#TS|    uint32_t indexCount;          // # vertices to fetch from IBO
360#HV|    uint32_t instanceCount;       // How many copies to draw  
361#YZ|    uint32_t firstIndex;          // First index for this draw in entire IBO
362#BS|    uint32_t baseVertex;          // Vertex offset in VBO
363#TN|    uint32_t baseInstance;        // First instance ID for multi-instance draw
364#PH|};
365#BY|```
366#MB|
367#BK|### IndexedIndirectCommandBuffer
368#KX|
369#SR|```cpp
370#MS|class IndexedIndirectCommandBuffer : public BaseDataBuffer {
371#XK|public:
372#KM|    virtual ~IndexedIndirectCommandBuffer() = default;
373#BM|    
374#WK|    // Command binding
375#PS|    virtual void Bind() const = 0;
376#YW|    virtual void Unbind() const = 0;
377#VN|    
378#RQ|    // Capacity management
379#YJ|    virtual size_t GetCapacity() const = 0;           // Maximum commands stored
380#WN|    virtual size_t GetCount() const = 0;              // Currently active commands
381#KR|    virtual size_t GetElementSize() const = 0;        // sizeof(DrawIndexedIndirectCommand)
382#TB|    
383#PJ|    // CPU-write command buffer
384#JV|    virtual void UpdateBufferData(const void* data, size_t size) = 0;
385#YS|    
386#HJ|    static std::shared_ptr<IndexedIndirectCommandBuffer> Create(
387#BJ|        const void* data, size_t size
388#ZN|    );
389#NV|};
390#MW|```
391#XV|
392#ZT|### Multi-Draw Execution Flow
393#WV|
394#SR|```cpp
395#WZ|// Create indirect command buffer (holds up to 1000 draw calls)
396#WT|auto indirectBuf = IndexedIndirectCommandBuffer::Create(nullptr, 1000 * sizeof(DrawIndexedIndirectCommand));
397#NT|
398#WX|// Fill on CPU (batch setup)
399#VP|std::vector<DrawIndexedIndirectCommand> cmds;
400#SK|for (int i = 0; i < 500; i++) {
401#JB|    cmds.push_back({
402#BP|        .indexCount = 36,
403#ZY|        .instanceCount = 1,
404#BH|        .firstIndex = i * 36,
405#HH|        .baseVertex = 0,
406#NY|        .baseInstance = i
407#BP|    });
408#WT|}
409#WZ|indirectBuf->UpdateBufferData(cmds.data(), cmds.size() * sizeof(cmds[0]));
410#QY|
411#TN|// Execute indirect draw
412#XH|RendererAPI::MultiDrawTriangleIndexedIndirect(meshVA, indirectBuf);
413#PN|```
414#QM|
415#VB|---
416#QY|
417#YP|## Usage Patterns
418#PB|
419#XW|### Pattern 1: Mesh Creation
420#QK|
421#SR|```cpp
422#SB|// Define vertex format
423#VV|// Position (x,y,z), Normal (x,y,z), Color (r,g,b,a)
424#XP|std::vector<float> meshData{
425#HV|    // Position     Normal       Color
426#TT|    -0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  1.0f, 0.0f, 0.0f, 1.0f,
427#QB|     0.5f, -0.5f, -0.5f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 1.0f,
428#RX|     // ... more vertices
429#BK|};
430#WZ|
431#SY|// Create layout
432#KT|VertexBufferLayout layout;
433#WN|layout.AddElement(Float3, "a_Position");
434#VY|layout.AddElement(Float3, "a_Normal");
435#NN|layout.AddElement(Float4, "a_Color");
436#TK|
437#XH|// Allocate GPU buffer
438#KT|auto vbo = VertexBuffer::Create(meshData.data(), meshData.size() / 10);
439#RK|vbo->SetLayout(layout);
440#QR|
441#HH|// Create index buffer
442#NW|std::vector<uint32_t> indices{
443#QW|    0, 1, 2, 2, 3, 0  // Two triangles
444#JT|};
445#JS|auto ibo = IndexBuffer::Create(indices.data(), indices.size() * sizeof(uint32_t), 4);
446#XM|
447#WW|// Create vertex array (binds VBO+IBO together)
448#TK|auto va = VertexArray::Create();
449#MW|va->AddVertexBuffer(vbo);
450#MP|va->SetIndexBuffer(ibo);
451#XR|```
452#JQ|
453#RK|### Pattern 2: Per-Object Transform Updates
454#TS|
455#SR|```cpp
456#MP|// Pre-create UBO pool for all objects (avoid allocation in runtime)
457#BQ|struct PerObjectBlock {
458#XN|    alignas(16) glm::mat4 model;
459#YS|    alignas(16) glm::mat4 normalMat;
460#MP|};
461#PM|
462#ZB|std::vector<std::shared_ptr<UniformBuffer>> uboPool;
463#SQ|for (size_t i = 0; i < MAX_INSTANCES; i++) {
464#YX|    uboPool.push_back(UniformBuffer::Create(nullptr, sizeof(PerObjectBlock)));
465#BY|}
466#JX|
467#PK|// In render loop
468#JJ|for (size_t i = 0; i < objects.size(); i++) {
469#ZZ|    auto& obj = objects[i];
470#XW|    
471#JK|    // Zero-copy modify UBO content
472#RK|    void* ctx = UniformBuffer::GetUniformBufferMapping(sizeof(PerObjectBlock), i * sizeof(PerObjectBlock));
473#TY|    PerObjectBlock* block = reinterpret_cast<PerObjectBlock*>(ctx);
474#XV|    
475#RT|    block->model = obj.transform;
476#MB|    block->normalMat = glm::transpose(glm::inverse(obj.transform));
477#VB|    
478#BZ|    UniformBuffer::EndUniformBufferMapping();
479#XY|    
480#BX|    // Bind and draw
481#ZK|    uboPool[i]->Bind(i % MAX_UBO_SLOTS);
482#QV|    shader->SetMat4("material.matrix", identity);  // Additional uniforms
483#VR|    renderer->DrawMesh(obj.mesh, obj.vertexArray);
484#XJ|}
485#XX|```
486#WZ|
487#VM|### Pattern 3: Dynamic Geometry (Instancing)
488#HS|
489#SR|```cpp
490#YP|// Create high-capacity vertex buffer
491#SR|auto vbo = VertexBuffer::Create(nullptr, MAX_GEOMETRY_COUNT * 64);  // Empty initially
492#RK|vbo->SetLayout(layout);
493#VP|
494#VS|// Append chunks of new geometry
495#MN|size_t currentCount = vbo->GetCount();
496#JB|vbo->AppendBufferData(newVertices.data(), newVertexCount);
497#BY|
498#XN|// Update vertex count metadata
499#WW|unsigned int totalVerts = vbo->GetCount();
500#WW|
501#YZ|// Draw all geometry
502#XN|RendererAPI::DrawTriangleIndexed(vertexArray);  // Draws 0..totalVerts-1
503#SW|```
504#MW|
505#BT|---
506#YS|
507#RQ|## Implementation Note
508#RP|
509#WR|All buffer classes are implemented by backend-specific subclasses:
510#MS|- **OpenGL**: OpenGLBuffer.cpp implements vertex/index/uniform/SSBO buffers using glBufferStorage()
511#JR|- **Vulkan**: Vulkan-specific implementations use vkCreateBuffer/vkBindBufferMemory
512#MV|
513#YQ|The factory methods (`VertexBuffer::Create`, etc.) return polymorphic `std::shared_ptr<VertexBuffer>` that dispatches to the correct implementation based on active `RendererAPI`.
514#MM|
515#KB|---
516#MK|
517#XS|*Buffer System Documentation - LongMarch Engine v1.0*

(End of file - total 517 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/B_Shader_System.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/B_Shader_System.md</path>
<type>file</type>
<content>
1#VQ|# LongMarch Engine - Shader System Documentation
2#KM|
3#SM|**Location**: `engine/source/engine/renderer/Shader.h`  
4#YB|**Line Count**: 31 lines (interface definition)
5#BT|
6#SM|---
7#HN|
8#QJ|## Table of Contents
9#JT|
10#PZ|1. [Overview](#overview)
11#HW|2. [Shader Interface](#shader-interface)
12#MY|3. [Uniform Setting Methods](#uniform-setting-methods)
13#JJ|4. [Factory Methods](#factory-methods)
14#NT|5. [Backend Implementations](#backend-implementations)
15#MN|6. [Usage Examples](#usage-examples)
16#VP|
17#HH|---
18#KS|
19#MS|## Overview
20#YQ|
21#WS|The Shader class provides a unified abstraction for GPU programmable pipeline stages. Supports both OpenGL GLSL shaders and Vulkan SPIR-V compiled shaders through backend-specific implementations (`OpenGLShader`, `VulkanShader`).
22#ZP|
23#HT|### Key Features
24#TB|- **Dual-pipeline support**: Vertex+Fragment shader pipelines or Compute-only operations
25#WK|- **Optional Geometry Shaders**: Optional GS stage for tessellation/post-processing
26#HB|- **Strongly-typed uniforms**: Type-safe matrix/vector/int uniform setting
27#MJ|- **Path-based loading**: Automatic shader file resolution with asset protocol prefixes
28#HQ|
29#MW|---
30#ZM|
31#ZX|## Shader Interface
32#JQ|
33#SR|```cpp
34#QW|class ENGINE_API Shader {
35#XK|public:
36#SQ|    virtual ~Shader() = default;
37#RB|    
38#HV|    /**
39#ZB|     * @brief Bind shader program as active
40#ST|     */
41#PS|    virtual void Bind() const = 0;
42#XN|    
43#MQ|    /**
44#SZ|     * @brief Unset current shader program
45#TM|     */
46#YW|    virtual void Unbind() const = 0;
47#VJ|    
48#QR|    // --- Uniform Setting Methods (see below) ---
49#BN|    
50#HQ|    /**
51#WT|     * @brief Get compiled shader program ID (for validation/debugging)
52#RB|     */
53#JZ|    virtual uint32_t GetShaderID() = 0;
54#YJ|    
55#XR|    // --- Factory Methods (see below) ---
56#NX|};
57#RJ|```
58#KR|
59#HP|---
60#HQ|
61#SW|## Uniform Setting Methods
62#RJ|
63#HR|All uniforms must match exactly what's declared in shader source code. Names are case-sensitive.
64#XZ|
65#ZT|### Scalar Integers
66#JQ|
67#SR|```cpp
68#WV|virtual void SetInt(const std::string& name, int value) = 0;
69#QV|// Example: shader->SetInt("isDynamic", 1);
70#JS|```
71#PR|
72#VS|### Floating Point Values
73#HV|
74#SR|```cpp
75#PX|virtual void SetFloat(const std::string& name, float value) = 0;
76#JH|virtual void SetFloat2(const std::string& name, const glm::vec2& value) = 0;
77#QT|virtual void SetFloat3(const std::string& name, const Vec3f& value) = 0;
78#ZZ|virtual void SetFloat4(const std::string& name, const glm::vec4& value) = 0;
79#BR|
80#RX|// Usage examples:
81#QM|shader->SetFloat("exposure", 1.75f);
82#VX|shader->SetFloat3("lightDirection", glm::normalize(vec3(1.0f, -0.5f, 0.3f)));
83#VX|shader->SetFloat4("fogColor", vec4(0.8f, 0.8f, 0.9f, 1.0f));
84#NQ|```
85#SR|
86#ZK|### Matrix Transforms
87#XB|
88#SR|```cpp
89#BQ|virtual void SetMat3(const std::string& name, const glm::mat3& matrix) = 0;
90#JK|virtual void SetMat4(const std::string& name, const Mat4& matrix) = 0;
91#RT|
92#WK|// Typical use: transform matrices
93#QV|shader->SetMat4("model", worldTransform);
94#HK|shader->SetMat4("viewProjection", camera.viewProjection);
95#QM|shader->SetMat3("normalMatrix", transpose(inverse(model))[[...GLM syntax omitted]]);
96#NX|```
97#ZT|
98#HZ|### Array Uniforms
99#BK|
100#WX|For shader arrays like `uniform float values[5];`:
101#ZS|
102#SR|```cpp
103#PJ|/**
104#TT| * @param name Uniform array name
105#JS| * @param count Number of consecutive elements to set
106#QV| * @param value Pointer to contiguous C-array
107#JZ| */
108#QT|virtual void SetIntV(const std::string& name, int count, const int* value) = 0;
109#YV|virtual void SetFloat3V(const std::string& name, int count, const Vec3f* value) = 0;
110#WY|
111#SZ|// Example C++ code
112#HJ|int lightIndices[] = {0, 1, 2, 3, 4};
113#MV|shader->SetIntV("activeLightSlots", 5, lightIndices);
114#BJ|
115#KT|glm::vec3 colors[10] = {...};
116#SZ|shader->SetFloat3V("ambientColors", 10, colors);
117#WN|```
118#RM|
119#VM|---
120#XM|
121#KT|## Factory Methods
122#JQ|
123#MV|Two overloaded factory methods for different shader configurations.
124#KZ|
125#RZ|### Standard Pipeline (Vertex + Fragment + Optional Geometry)
126#WV|
127#SR|```cpp
128#WB|static std::shared_ptr<Shader> Create(
129#WS|    const std::string& vertexShaderPath,      // Required
130#JZ|    const std::string& fragmentShaderPath,     // Required
131#PT|    const std::string& geometryShaderPath = "" // Optional (empty string = no GS)
132#YN|);
133#BM|
134#QS|// Usage:
135#VY|auto basicShader = Shader::Create(
136#NN|    "shaders/basic.vert",
137#TK|    "shaders/basic.frag"
138#TB|);
139#QR|
140#VX|auto tesselatedShader = Shader::Create(
141#WS|    "shaders/tess.vert",
142#TW|    "shaders/tess.geom",
143#SH|    "shaders/tess.frag"
144#RJ|);
145#YQ|```
146#JM|
147#SK|### Compute Shader Only
148#SS|
149#SR|```cpp
150#PV|static std::shared_ptr<Shader> Create(const std::string& computeShaderPath);
151#HV|
152#QS|// Usage:
153#RJ|auto giCS = Shader::Create("kernels/gi_raytrace.comp");
154#MK|auto particleCS = Shader::Create("kernels/particle_sim.comp.spv");  // Pre-compiled SPIRV
155#TH|```
156#TT|
157#JZ|---
158#TV|
159#JJ|## Path Resolution & Compilation
160#ZB|
161#VP|### File Extensions Supported
162#VQ|
163#ZX|| Backend | Extension Format | Source |
164#NP||---------|-----------------|--------|
165#MN|| OpenGL | `.vert.glsl`, `.frag.glsl`, `.geom.glsl` | Human-readable GLSL ES/text |
166#NY|| Vulkan | `.comp.spv`, `.vert.spv`, `.frag.spv` | Compiled SPIR-V binary |
167#RR|| Both | `.vert`, `.frag`, `.comp` | Auto-detect by extension |
168#BT|
169#YQ|### Asset Protocol Prefix
170#HM|
171#RH|Shaders can be loaded using engine's file protocol:
172#VK|
173#SR|```cpp
174#JV|// Absolute path style (works)
175#BS|auto s1 = Shader::Create("$assets:shaders/lighting.vert", "$assets:shaders/lighting.frag");
176#QN|
177#QM|// Relative to project root
178#WT|auto s2 = Shader::Create("shaders/postprocess.vs.glsl", "shaders/postprocess.fs.glsl");
179#MY|```
180#QS|
181#JP|### Compilation Flow (OpenGL Backend)
182#NT|
183#ZW|1. Read shader source from filesystem
184#QP|2. Parse extensions/profile directives (e.g., `#version 330 core`)
185#NM|3. Compile via OpenGL API (`glCreateShader`, `glShaderSource`, `glCompileShader`)
186#QM|4. Link into program object (`glCreateProgram`, `glAttachShader`, `glLinkProgram`)
187#VQ|5. Cache program ID for future binding
188#XH|
189#TS|### SPIRV Loading (Vulkan Backend)
190#JM|
191#TZ|1. Read pre-compiled SPIR-V binary (`vkCreateShaderModule`)
192#SK|2. Validate bytecode against capabilities
193#ZJ|3. Create shader entry point descriptors
194#HV|4. Combine modules into pipeline layout
195#JZ|
196#ZS|---
197#MH|
198#ZX|## Implementation Classes
199#BN|
200#RT|### OpenGLShader
201#PZ|
202#MT|Located at `platform/OpenGL/OpenGLShader.h/cpp` (~51 lines).
203#QQ|
204#MQ|**Key Responsibilities:**
205#RM|- GLSL/GLSL ES compilation and error diagnostics
206#RX|- Uniform location caching (`glGetUniformLocation()` memoization)
207#MP|- Program object management (`glUseProgram`)
208#RP|- Support for geometry shaders, Tessellation shaders
209#ZK|
210#YX|### VulkanShader (Implied)
211#YZ|
212#WJ|Located at `platform/Vulkan/VulkanShader.h` (structure only visible).
213#ZP|
214#MQ|**Key Responsibilities:**
215#TH|- SPIR-V binary loading and validation
216#SM|- Descriptor set mapping for uniforms
217#XW|- Pipeline layout generation
218#ZB|- Multiple shader stages combined into single pipeline
219#MH|
220#YH|---
221#HT|
222#KZ|## Usage Examples
223#MK|
224#YS|### Basic Rendering Shader
225#MJ|
226#SR|```cpp
227#BS|// Load standard forward rendering shader
228#RS|auto diffuseShader = Shader::Create(
229#QX|    "$assets:shaders/diffuse_forward.vert.glsl",
230#KZ|    "$assets:shaders/diffuse_forward.frag.glsl"
231#YS|);
232#WV|
233#NQ|diffuseShader->Bind();
234#MY|
235#VP|// Set view/projection transforms (standard per-frame uniforms)
236#NB|diffuseShader->SetMat4("u_Projection", camera.projection);
237#QK|diffuseShader->SetMat4("u_View", camera.view);
238#NQ|
239#ZK|// Per-object parameters
240#HT|diffuseShader->SetMat4("u_Model", character.worldMatrix);
241#QW|
242#HZ|// Material properties
243#TS|diffuseShader->SetInt("material.diffuseMapEnabled", 1);
244#QR|diffiveShader->SetFloat("material.shininess", 32.0f);
245#JP|diffuseShader->SetFloat3("material.specularColor", vec3(1.0f, 1.0f, 1.0f));
246#PT|
247#KY|// Bind textures bound elsewhere
248#SN|texture->BindTexture(0);  // Texture slot 0
249#WX|diffuseShader->SetInt("u_DiffuseTexture", 0);  // Tell shader which slot
250#MT|
251#JQ|// Submit draw call
252#XK|renderer->DrawMesh(character.mesh, character.vertexArray);
253#JS|```
254#NZ|
255#QT|### Compute Shader for Particle Simulation
256#XK|
257#SR|```cpp
258#YQ|// Load pre-compiled compute shader
259#VR|auto simCS = Shader::Create("shaders/particle_sim.comp.spv");
260#ZQ|
261#JR|simCS->Bind();
262#XB|
263#VJ|// Bind storage buffers for read/write
264#ZY|ssboPositions->Bind(0);  // SSBO slot 0
265#MX|ssboVelocities->Bind(1);
266#XK|
267#QH|// Dispatch computation
268#YX|RendererAPI::DispatchCompute(
269#TQ|    numParticles / 64,   // X groups
270#JS|    1,                   // Y (1D grid assumed)
271#HV|    1                    // Z
272#QY|);
273#NK|```
274#WZ|
275#HR|### Multi-Light Setup with Array Uniforms
276#MH|
277#BP|```glsl
278#SY|// GLSL declaration
279#TK|layout(std140) uniform LightBlock {
280#TR|    mat4 lightViews[8];
281#KH|    mat4 lightProjs[8];
282#RB|    vec3 lightDirections[8];
283#XN|    float intensities[8];
284#ZN|};
285#WH|```
286#QB|
287#SR|```cpp
288#KN|// Set up to 8 lights in batch
289#SN|std::array<mat4, MAX_LIGHTS> views;
290#XK|std::array<mat4, MAX_LIGHTS> projs;
291#ST|std::array<Vec3f, MAX_LIGHTS> dirs;
292#WH|std::array<float, MAX_LIGHTS> ints;
293#VK|
294#MJ|// Populate light data
295#KW|for (int i = 0; i < activeLights.size(); i++) {
296#RT|    light = activeLights[i];
297#NP|    views[i] = light.view;
298#TN|    projs[i] = light.projection;
299#NY|    dirs[i] = normalize(light.position);  // Simplified directional
300#TN|    ints[i] = light.intensity;
301#HZ|}
302#BB|
303#YN|lightShader->SetMat4V("lightViews", MAX_LIGHTS, views.data());
304#RP|lightShader->SetMat4V("lightProjs", MAX_LIGHTS, projs.data());
305#VN|lightShader->SetFloat3V("lightDirections", MAX_LIGHTS, dirs.data());
306#BN|lightShader->SetFloatV("intensities", MAX_LIGHTS, ints.data());
307#WN|```
308#PV|
309#KK|---
310#SZ|
311#NB|## Error Handling
312#NW|
313#HM|### Shader Compilation Errors
314#RN|
315#RZ|Both backends report compilation errors during `Create()` call:
316#JS|
317#SR|```cpp
318#WJ|try {
319#KB|    auto invalidShader = Shader::Create("shaders/broken.vert", "shaders/broken.frag");
320#JZ|    // ... load will throw exception if compilation fails
321#YJ|} catch (const ShaderCompilationException& e) {
322#ZS|    ERROR_PRINT("Shader compile failed: %s", e.what());
323#BK|    // Recover: use fallback shader or skip rendering
324#PK|}
325#BX|```
326#MV|
327#XR|### Validation Tips
328#PB|- Always check return value of `Create()` (will be nullptr on failure)
329#MY|- Use `GetShaderID()` to verify successful load (0 indicates error)
330#RN|- Enable GL debug output before runtime for verbose GLSL diagnostics
331#TT|
332#BQ|---
333#QV|
334#ZN|## Performance Notes
335#NZ|
336#PX|### Binding Frequency
337#ZQ|- Call `Bind()` once per frame before submitting all draw calls
338#TJ|- Group draws by shader material to minimize state changes
339#SQ|
340#BK|### Uniform Updates
341#ZN|- Prefer UBOs over individual `SetFloat` calls for per-object matrices
342#RZ|- Avoid calling setters after `Bind()` unless changing multiple uniforms together
343#VS|- `GetIntV/setFloatV` efficient for array uniforms (single call vs N separate calls)
344#TY|
345#TW|### Caching Strategy
346#PY|- Keep active shader references instead of re-loading each frame
347#YJ|- Consider material system: cache `(ShaderID + UniformValues)` to determine draw grouping
348#BQ|
349#SH|---
350#XK|
351#JQ|*Shader System Documentation - LongMarch Engine v1.0*

(End of file - total 351 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/README.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/README.md</path>
<type>file</type>
<content>
1#NP|#Long March Engine Project (Engine2021)
2#KM|
3#TP|C++ 20 <br/>
4#ZY|OpenGL 4.5 <br/>
5#BZ|VS2019 16.8 <br/>
6#NT|Win10 x64 <br/>
7#HN|
8#XM|##Startup
9#JT|
10#KK|The project contains source of the engine, and source sample applications.
11#TJ|
12#KK|1. Use `git lfs pull` to download zipped large files.
13#BQ|
14#NP|2. Run `./unzip-assets.bat` in the root folder to unzip large files.
15#RJ|
16#SP|3. In each sample project, run `generate-project.bat` script to generate a MSCV solution for the application.
17#HX|
18#WZ|4. To create your own application, please follow the same folder structure(or change path settings in application/engine-config.json for each project). 
19#YT|
20#QY|Optional: <br/>
21#WB|Run index.html under engine/external/Remotery/vis/ for profiling. Beware that it may block other profiling tools such as Nvidia Nsight. 
22#ZP|
23#NV|
24#WW|###Sample screenshots
25#XW|
26#BV|SSR
27#XX|![demo_ssr](./samples/screenshots/demo_ssr.jpg)
28#HQ|
29#RS|SSDO
30#YN|![demo_ssdo](./samples/screenshots/demo_ssdo.jpg)
31#SZ|
32#NQ|![demo_ssdo_2](./samples/screenshots/demo_ssdo_2.jpg)
33#QY|
34#VZ|Motion Blur
35#YT|![demo_motionblur](./samples/screenshots/demo_motionblur.png)
36#MV|
37#BN|Editor
38#VN|![demo_editor](./samples/screenshots/demo_editor.png)
39#MS|
40#RR|Asteriod
41#NK|![Asteriod_editor](./samples/screenshots/Asteriod_editor.png)
42#XN|
43#MN|![Asteriod_gameplay](./samples/screenshots/Asteriod_gameplay.jpg)
44#PB|
45#VN|##Special Thanks
46#WT|Team G.S.W.Y @ DigiPen GAM541Fa19 and Team 4a games @ DigiPen GAM550Sp20 <br/>
47#QZ|Dushyant Shukla <br/>
48#MJ|Jie-Yang Tan <br/>
49#KQ|Kyle Wang <br/>
50#MV|Taksh Goyal <br/>
51#PZ|
52#NM|
53#NB|
54#YJ|

(End of file - total 54 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/.opencode/memory/project.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/.opencode/memory/project.md</path>
<type>file</type>
<content>
1#BQ|---
2#XV|description: ''
3#QH|label: project
4#TB|limit: 5000
5#SH|read_only: false
6#SM|---
7#HN|

(End of file - total 7 lines)
</content>
```

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 23.2s)

_Thinking:_

Need to read additional documentation files from the Output directory to get complete coverage of the renderer subsystem before creating the AGENTS.md knowledge base.

Now let me read more of the Output documentation files to get a complete picture:

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/C_Sprite_2D.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/C_Sprite_2D.md</path>
<type>file</type>
<content>
1#QH|# LongMarch Engine - Sprite & 2D Rendering Documentation
2#KM|
3#WP|**Location**: `engine/source/engine/renderer/Sprite.h`  
4#RX|**Line Count**: 62 lines
5#BT|
6#SM|---
7#HN|
8#QJ|## Table of Contents
9#JT|
10#PZ|1. [Overview](#overview)
11#JM|2. [Sprite Class Interface](#sprite-class-interface)
12#VV|3. [Properties & State Management](#properties--state-management)
13#NM|4. [Rendering Lifecycle](#rendering-lifecycle)
14#JT|5. [Usage Examples](#usage-examples)
15#RJ|
16#ZY|---
17#HX|
18#MS|## Overview
19#YT|
20#XB|The `Sprite` class provides a high-level 2D rendering primitive for displaying textured rectangles on screen. It encapsulates texture management, vertex buffer generation, transform state (position/scale/rotation), and per-sprite alpha compositing. Optimized for immediate-mode rendering in UI systems, debug overlays, and 2D game objects.
21#RJ|
22#KV|### Dependencies
23#PV|- `Texture2D`: Source texture data
24#JK|- `VertexArray`: GPU geometry container
25#YY|- `VertexBuffer`: Vertices storage
26#BK|- `Shader`: Sprite-specific shader program
27#JJ|
28#RW|---
29#ZR|
30#RW|## Sprite Class Interface
31#SZ|
32#SR|```cpp
33#KK|class ENGINE_API Sprite {
34#XK|public:
35#SV|    // --- Constructors/Destructor ---
36#MV|    
37#ZN|    Sprite();                                              // Default empty sprite
38#TM|    Sprite(Texture2D* texture2D);                          // Initialize with texture
39#TQ|    ~Sprite();                                             // Cleanup GPU resources
40#ZK|    
41#WQ|    /**
42#RR|     * @brief OpenGL-specific initialization (lazy load)
43#MJ|     */
44#QT|    void OpenGLInit();
45#KT|    
46#JS|    /**
47#RN|     * @brief Update internal state (animation, time-based effects)
48#TN|     * @param ts Time step in seconds
49#QB|     */
50#KX|    void Update(double ts);
51#PZ|    
52#ZP|    /**
53#WW|     * @brief Submit draw call to active renderer
54#WT|     */
55#MH|    void Draw();                                         // Public render entry point
56#XN|    
57#TR|    // Internal low-level rendering
58#SY|    void DrawInternal(const glm::vec2& rect,               // Texture rectUV
59#TP|                      const glm::vec2& texCoord,           // Sampling coordinates
60#KR|                      const glm::vec2& texCoordOffset);   // Texture offset
61#VW|    
62#BJ|    // --- Setters (see below) ---
63#HK|    // --- Getters (see below) ---
64#JS|};
65#PV|```
66#JQ|
67#TH|---
68#RT|
69#PW|## Properties & State Management
70#YY|
71#YV|### Texture Management
72#SV|
73#SR|```cpp
74#MY|void SetSpriteTexture(const std::shared_ptr<Texture2D>& texture2D);
75#HN|// Replacement of current sprite texture
76#SB|```
77#VB|
78#SR|```cpp
79#HM|uint32_t GetTextureWidth() const;      // Returns width in pixels
80#SP|uint32_t GetTextureHeight() const;     // Returns height in pixels
81#SX|```
82#YR|
83#KJ|### Transform Properties
84#WR|
85#YT|#### Position (2D Screen Space)
86#SR|```cpp
87#ZS|void SetSpritePosition(const Vec3f& pos);
88#ST|// Sets sprite world position (z-component unused for sprites typically)
89#HY|Vec3f m_Position;  // Direct access to member for debugging
90#ZV|```
91#RT|
92#KN|#### Dimensions & Local Coordinates
93#SR|```cpp
94#HV|uint32_t GetSpriteWidth() const;       // Current rendered width
95#ZY|uint32_t GetSpriteHeight() const;      // Current rendered height
96#ZT|
97#KT|void SetSpriteWidth(int w);            // Logical dimensions (for clipping/collision)
98#BM|void SetSpriteHeight(int h);
99#YQ|```
100#SR|
101#QH|#### Screen Placement
102#SR|```cpp
103#NQ|void SetSpriteX(int x);                // X coordinate (screen space)
104#RN|void SetSpritey(int y);                // Y coordinate (screen space)
105#ZP|```
106#HT|
107#MJ|#### Scaling & Rotation
108#SR|```cpp
109#YQ|void SetSpriteScale(const glm::vec2& scale);  // 2D scale factor (x,y)
110#ZP|void SetSpriteRotation(float rotation);        // Rotation in radians
111#BW|                                            // Positive = counter-clockwise
112#ZB|                                            ``` 
113#PP|
114#HH|### Appearance Control
115#PV|
116#WS|#### Alpha Blending
117#SR|```cpp
118#SB|void SetSpriteAlpha(float alpha);         // Opacity (0.0 = transparent → 1.0 = opaque)
119#PR|float GetSpriteAlpha();                   // Get current alpha value
120#TN|```
121#QY|
122#NJ|#### Shader Override
123#SR|```cpp
124#HX|void SetSpriteShader(const std::string& name);  // Custom shader (path/name)
125#BT|void ResetSpriteShader();                       // Revert to default sprite shader
126#SN|```
127#XB|
128#ZS|---
129#HP|
130#ZM|## Rendering Lifecycle
131#WP|
132#TK|### Initialization Flow
133#BM|
134#BW|1. **Construction**: Either default (`Sprite()`) or with pre-loaded texture (`Sprite(texture)`)
135#WY|2. **Lazy Init**: First call to `OpenGLInit()` sets up VAO/VBO
136#BJ|3. **State Updates**: Modify properties (position/scale/rotation) as needed
137#RK|4. **Render Loop**: Call `Update(dt)` then `Draw()` each frame
138#KK|
139#PV|### Vertex Buffer Structure
140#XS|
141#XQ|Internally, `m_VertexData` and `m_TexCoord` vectors store quad geometry:
142#HQ|
143#SR|```cpp
144#TT|// Typical quad vertex format (6 vertices for two triangles):
145#PB|struct Vertex {
146#KH|    Vec3f position;      // xyz screen position
147#SK|    Vec2f texCoord;      // uv texture coordinates
148#MS|    uint8_t color[4];    // rgba packing (optional, not shown)
149#KK|};
150#QV|```
151#HV|
152#QP|`s_SpriteVertexArray` manages this data on GPU via VertexBuffer binding.
153#VX|
154#ZN|---
155#NT|
156#KZ|## Usage Examples
157#HJ|
158#JP|### Basic Static Sprite
159#XK|
160#SR|```cpp
161#YB|// Create sprite from texture
162#WN|auto tex = Texture2D::LoadFromFile("$assets:sprites/player.png");
163#YW|Sprite player(tex.get());
164#SK|
165#HQ|// Configure appearance
166#YP|player.SetSpritePosition(Vec3f(1920 / 2, 1080 / 2, 0.0f));  // Center screen
167#VY|player.SetSpriteScale(glm::vec2(2.0f, 2.0f));              // Double size
168#ZZ|player.SetSpriteAlpha(1.0f);
169#PN|
170#MQ|// Draw in main loop
171#BZ|while (gameRunning) {
172#VY|    player.Update(deltaTime);
173#HX|    player.Draw();
174#ZJ|}
175#BR|```
176#QN|
177#BB|### Animated Sprite Sheet
178#VY|
179#SR|```cpp
180#VY|// Single sprite instance reused for animation frames
181#TQ|Sprite animSprite(nullptr);  
182#ST|animSprite.SetSpriteShader("shaders/sprite_alpha_test.vs.glsl|fs.glsl");
183#VB|
184#KB|// Setup for specific tile from sprite sheet
185#JQ|void Animate(Sprite& sprite, int tileIndex, int tilesX, float tileSize, double dt) {
186#TW|    int row = tileIndex / tilesX;
187#YV|    int col = tileIndex % tilesX;
188#XH|    
189#YK|    // Calculate texture rectangle (clamped to valid region)
190#ZW|    float u = col * tileSize;
191#BT|    float v = row * tileSize;
192#KM|    
193#ZR|    // Update transformation
194#MW|    sprite.SetSpritePosition(characterPos);
195#JZ|    
196#PS|    // Internally call DrawInternal (or expose higher-level API)
197#JZ|    sprite.DrawInternal(
198#MJ|        glm::vec2(tileSize),           // Display rect
199#NT|        glm::vec2(tileSize, tileSize), // Full texture UV
200#VQ|        glm::vec2(u, v)                // Offset to current frame
201#BR|    );
202#NN|}
203#YH|```
204#PX|
205#MB|### Sprite Batching (Multiple Sprites)
206#XQ|
207#SR|```cpp
208#XM|// Batched rendering pattern - one sprite per draw call
209#NS|// For better performance, consider using Renderer2D's batch API
210#ZX|
211#VB|std::vector<Sprite> sprites;
212#XQ|for (int i = 0; i < COUNT; i++) {
213#MK|    auto s = new Sprite(Texture2D::LoadFromFile(...).get());
214#TT|    s->SetSpritePosition(Vec3f(i * 100.0f, 100.0f, 0.0f));
215#WT|    sprites.push_back(*s);
216#SX|}
217#BB|
218#RS|// Individual draw calls
219#SN|for (auto& s : sprites) {
220#YH|    s.Update(dt);
221#YX|    s.Draw();
222#TT|}
223#MK|
224#BQ|// Recommended alternative: use Renderer2D::Submit(SpritesBatch)
225#YB|// which handles culling and batching internally
226#TS|```
227#VQ|
228#KH|### UI Element Integration
229#TZ|
230#SR|```cpp
231#NZ|class Button : public Sprite {
232#XK|public:
233#SS|    void RenderUIButton(const Vec2f& screenPos, 
234#JP|                        const std::string& hintText) {
235#TS|        SetSpritePosition(Vec3f(screenPos.x, screenPos.y, 0.0f));
236#WZ|        
237#QQ|        // Hover hover effect: scale slightly
238#WP|        if (IsMouseOver(mousePos)) {
239#ZJ|            SetSpriteScale(glm::vec2(1.05f, 1.05f));
240#QM|        } else {
241#RY|            SetSpriteScale(glm::vec2(1.0f, 1.0f));
242#SW|        }
243#RJ|        
244#HZ|        // Semi-transparent background
245#TH|        SetSpriteAlpha(0.6f);
246#PT|        
247#ZV|        Draw();  // Submits button quad
248#JS|    }
249#ZZ|};
250#RZ|```
251#TM|
252#ZN|---
253#MX|
254#KH|## Implementation Details
255#VZ|
256#XN|### Private Member Variables
257#BK|
258#NR|| Variable | Type | Purpose |
259#HK||----------|------|---------|
260#ZJ|| `m_Texture2D` | `shared_ptr<Texture2D>` | Backing sprite texture |
261#XX|| `m_SpriteVertexArray` | `shared_ptr<VertexArray>` | GPU mesh container |
262#BZ|| `m_SpriteVertexBuffer` | `shared_ptr<VertexBuffer>` | Vertex attribute stream |
263#MR|| `m_Vertices` | `vector<float>` | CPU-side vertex pool |
264#QR|| `m_Position` | `Vec3f` | World/screen position |
265#ZY|| `m_SpriteWidth`, `m_SpriteHeight` | `uint32_t` | Logical dimensions |
266#XH|| `m_SpriteX`, `m_SpriteY` | `uint32_t` | Screen positioning |
267#RK|| `m_Scale` | `glm::vec2` | Scale multiplier |
268#RR|| `m_Rotation` | `float` | Rotation angle (radians) |
269#ZB|| `m_ShaderName` | `string` | Active shader identifier |
270#YN|| `m_alpha` | `float_t` | Opacity value |
271#MV|| `m_init` | `bool` | Lazy init flag |
272#JQ|| `m_VertexData` | `vector<Vec3f>` | Vertex positions |
273#MV|| `m_TexCoord` | `vector<glm::vec2>` | Texture UV coordinates |
274#WZ|
275#KJ|### `DrawInternal()` Low-Level API
276#MH|
277#VJ|Used by UI frameworks and custom rendering pipelines:
278#NB|
279#SR|```cpp
280#ZQ|void DrawInternal(const glm::vec2& rect,           // Size to render
281#XN|                  const glm::vec2& texCoord,       // Total texel coverage
282#JS|                  const glm::vec2& texCoordOffset) // Offset into texture atlas
283#HJ|```
284#XQ|
285#XY|This bypasses automatic UV calculation, allowing direct control over sprite slicing/clipping.
286#QB|
287#XH|---
288#XS|
289#TV|## Optimization Tips
290#YM|
291#ZS|1. **Reuse Instances**: Avoid deleting/recreating sprite objects; update properties instead
292#VV|2. **Batch Similar Sprites**: Group by texture/shader before calling `Draw()`
293#WM|3. **Cull Off-Screen**: Skip `Draw()` when sprite outside viewport
294#KM|4. **Use Renderer2D**: For large numbers of sprites, prefer `Renderer2D::Submit(SpriteBatch&)`
295#NP|
296#SQ|---
297#QN|
298#MV|## Comparison with Renderer2D
299#XN|
300#WZ|While `Sprite` is single-object immediate mode, consider these alternatives for bulk rendering:
301#RM|
302#SM|| Use Case | Recommended Approach |
303#ZQ||----------|---------------------|
304#MK|| Single sprite (debug, UI) | `Sprite::Draw()` |
305#QQ|| Many sprites with same texture | `Renderer2D::Submit(SpriteBatch&)` |
306#RX|| Dynamic text/images | `Renderer2D::AddText()`, `AddImageBatch()` |
307#NQ|| Animated sprite sheets | Use `Animation2D` + `Renderer2D` |
308#PV|
309#KK|---
310#SZ|
311#VH|*Sprite System Documentation - LongMarch Engine v1.0*

(End of file - total 311 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/D_Camera_System.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/D_Camera_System.md</path>
<type>file</type>
<content>
1#ZY|# LongMarch Engine - Camera System Documentation
2#KM|
3#KZ|**Location**: `engine/source/engine/renderer/camera/*.h`  
4#QX|**Files**: PerspectiveCamera.h (125 lines), OrthographicCamera.h (32 lines)  
5#YW|**Includes**: Camera controllers - OrthographicCameraController.h, OrthographicCamera.h, PerspectiveCamera.h
6#SY|
7#RR|---
8#XW|
9#QJ|## Table of Contents
10#SK|
11#PZ|1. [Overview](#overview)
12#XW|2. [Perspective Camera](#perspective-camera)
13#PJ|3. [Orthographic Camera](#orthographic-camera)
14#MK|4. [Coordinate Systems & Ray Casting](#coordinate-systems--ray-casting)
15#JT|5. [Usage Examples](#usage-examples)
16#VP|
17#HH|---
18#KS|
19#MS|## Overview
20#YQ|
21#BJ|The camera sub-system provides two projection modes: **Perspective** (realistic 3D view) and **Orthographic** (2D/top-down views). Both cameras compute View and Projection matrices required for rendering.
22#ZP|
23#WJ|### Common Components
24#KW|
25#PK|| Component | Purpose |
26#SP||-----------|---------|
27#ZT|| `View Matrix` | Transforms world coordinates to camera space |
28#VR|| `Projection Matrix` | Maps 3D scene to normalized device coordinates |
29#ZN|| `ViewProjection` = Proj × View | Combined matrix for MVP pass |
30#TV|| `ReverseZ` | Optimized depth buffer with better precision |
31#SZ|
32#RV|---
33#QY|
34#YP|## Perspective Camera
35#TX|
36#XN|Supports realistic 3D viewing with field-of-view control and first-person/look-at modes.
37#RB|
38#SR|```cpp
39#PX|enum class PerspectiveCameraType {
40#HY|    FIRST_PERSON,   // FPS-style movement (mouse controls look, keyboard/wasd moves)
41#MK|    LOOK_AT         // Third person or fixed camera looking at target
42#BM|};
43#SP|```
44#PB|
45#MS|### Configuration Structure
46#TJ|
47#SR|```cpp
48#WH|struct PerspectiveCameraSetting {
49#VN|    float aspectRatioWbyH;      // Width / Height ratio
50#BK|    float fovy_rad;             // Vertical FOV in radians (default: PI * 0.5 ≈ 90°)
51#KV|    float nearZ;                // Near clipping plane (default: 0.1)
52#VV|    float farZ;                 // Far clipping plane (default: 2000.0)
53#XP|    Vec2u viewportOrigin;       // Top-left corner of render area
54#JP|    Vec2u viewportSize;         // Width/Height in pixels (default: 1920x1080)
55#PH|};
56#ZH|```
57#WH|
58#WS|### Constructor Variants
59#QH|
60#SR|```cpp
61#WH|// Default constructor with default settings
62#YN|PerspectiveCamera();
63#JN|
64#SH|// Explicitly configured constructor
65#WJ|explicit PerspectiveCamera(
66#YQ|    float fovy_rad,           // e.g., 1.57f (≈90 deg π/2)
67#QY|    float aspectRatioWbyH,    // e.g., 1.778f (16:9 monitor)
68#RX|    float nearZ,              // 0.1f
69#VV|    float farZ                // 2000.0f
70#ZK|);
71#NY|```
72#SV|
73#VT|### Core Methods
74#HQ|
75#JH|#### Projection Management
76#JW|
77#SR|```cpp
78#JZ|void SetProjection(float fovy_rad, float aspectRatioWbyH, float nearZ, float farZ);
79#ZK|    // Change focal length, aspect, clipping planes
80#KB|
81#VV|void RecalculateProjectionMatrix();
82#YM|    // Rebuild projection matrix when parameters change
83#YX|
84#SB|const Mat4& GetProjectionMatrix() const;
85#RT|    // Access final perspective projection
86#KR|
87#NQ|const Mat4& GetReverseZProjectionMatrix() const;
88#JJ|    // Enable reverse-Z for improved depth precision
89#WY|
90#QV|const Mat4 GetPrevViewProjectionMatrix() const;
91#TX|    // Previous frame's view×proj (for motion blur, interpolation)
92#PW|```
93#BX|
94#YQ|#### View (Position/Orientation) Control
95#MS|
96#SR|```cpp
97#RZ|void SetWorldPosition(const Vec3f& pos);  // Camera eye position
98#HS|const Vec3f& GetWorldPosition() const;    // Current position
99#BK|
100#NY|void SetGlobalRotation(const Quaternion& rot);  // Orientation
101#YJ|const Quaternion& GetGlobalRotation() const;    // Current orientation quaternion
102#PJ|
103#WK|void SetLookAt(const Vec3f& eye, const Vec3f& at);
104#PB|    // Convenience: set both position and rotation to look at target
105#ZP|```
106#HT|
107#XX|#### Zoom Adjustment
108#YQ|
109#SR|```cpp
110#KH|void SetZoom(float z);    // Effective distance scaling (min: 0.1)
111#RT|float GetZoom() const;    // Current zoom factor
112#ZB|```
113#PP|
114#TY|#### Frustum & Ray Casting
115#PV|
116#SR|```cpp
117#BK|const ViewFrustum GetViewFrustumInWorldSpace() const;
118#VQ|    // World-space bounding planes for culling
119#YR|
120#HM|bool GenerateRayFromCursorSpace(
121#XH|    const Vec2u& in_cursor_pos,  // Screen pixel coordinates
122#JY|    bool clip_viewport,          // Restrict ray to active region only?
123#KN|    bool invert_y,               // Y-axis direction convention
124#KJ|    Vec3f& out_ray_origin,       // Output: world space origin
125#TJ|    Vec3f& out_ray_dir          // Output: unit-length direction vector
126#PQ|) const;
127#MP|// Trace mouse click into 3D ray for ray intersection / selection
128#YX|
129#JQ|bool CursorSpaceToWorldSpace(
130#HW|    const Vec2u& in_cursor_pos,
131#YT|    const Vec4f& in_plane,        // Plane equation (a,b,c,d)·X + d = 0
132#QJ|    bool clip_viewport,
133#SN|    bool invert_y,
134#WB|    Vec3f& out_world_pos
135#PQ|) const;
136#RS|// Find exact 3D point where screen ray intersects given plane
137#QS|
138#VJ|bool WorldSpaceToCursorSpace(
139#JM|    const Vec3f& in_world_pos,
140#SN|    bool invert_y,
141#PP|    Vec2u& out_cursor_pos
142#PQ|) const;
143#QT|// Forward mapping: world → screen pixel (used for HUD placement, shadows)
144#NM|```
145#VM|
146#KM|#### View Matrix Queries
147#PT|
148#SR|```cpp
149#JN|const Mat4& GetViewMatrix() const;
150#KN|const Mat4& GetPrevViewMatrix() const;
151#HV|    
152#PH|const Mat4 GetViewProjectionMatrix() const;           // Current frame
153#SH|const Mat4 GetReverseZViewProjectionMatrix() const;   // With reverse-Z enabled
154#QT|const Mat4 GetPrevViewProjectionMatrix() const;       // Previous frame (motion blur)
155#NT|
156#HT|const ViewFrustum& GetViewFrustumInViewSpace() const; // Clipping planes in camera space
157#WT|```
158#TV|
159#QB|---
160#ZB|
161#ZB|## Orthographic Camera
162#VQ|
163#MN|Parallel projection ideal for top-down, side-scrolling, or UI overlay rendering.
164#SK|
165#SR|```cpp
166#HH|class OrthographicCamera {
167#XK|public:
168#KM|    /**
169#WP|     * @param left   Left edge of visible region
170#QW|     * @param right  Right edge
171#ZN|     * @param bottom Bottom edge
172#KH|     * @param top    Top edge
173#BX|     */
174#BS|    OrthographicCamera(float left, float right, float bottom, float top);
175#BN|
176#VT|    void SetProjection(float left, float right, float bottom, float top);
177#TW|    // Modify orthographic bounds without reconstruction
178#YV|}
179#MY|```
180#QS|
181#MX|### Properties & Transformations
182#NT|
183#SR|```cpp
184#ZW|const Vec3f& GetPosition() const;
185#YN|void SetPosition(Vec3f& position);
186#HN|
187#KK|float GetRotation() const;
188#BN|void SetRotation(float rotation);
189#ZB|// Y-axis-only rotation (common in 2D/top-down views)
190#JM|
191#VB|inline const Mat4 GetViewProjectionMatrix() const;
192#HK|// Returns combined matrix: Projection × View
193#QP|```
194#QX|
195#BB|### Private Implementation Details
196#ZR|
197#TJ|- `m_ProjectionMatrix`: Identity-based parallel projection (rectangular view volume)
198#RW|- `m_ViewMatrix`: Translation + Y-rotation
199#HP|- `m_Position`: Camera center in world space
200#RX|- `m_Rotation`: Yaw angle in radians (counter-clockwise about Y axis)
201#PZ|
202#ZS|---
203#QQ|
204#XT|## Coordinate Systems & Ray Casting
205#ZX|
206#BZ|### Space Definitions
207#NH|
208#PW|| Space | Description | Origin | Axes |
209#KB||-------|-------------|--------|------|
210#TJ|| **World** | Global coordinates | Scene origin (0,0,0) | X-right, Y-up, Z-forward/back |
211#BH|| **Screen/Cursor** | Pixel coordinates | Top-left (or bottom-left if invert_y=true) | U→right, V→down/up |
212#YP|| **Normalized Device** (-1 to 1 cube) | OpenGL clip space | Center of screen | X,y,z ∈ [−1,+1] |
213#RV|| **View/Frustum** | Camera-centered space | Camera eye position | Front = -Z convention |
214#KZ|
215#WX|### View Port Configuration
216#RZ|
217#SR|```cpp
218#ZV|void SetViewPort(const Vec2u& origin, const Vec2u& size);
219#QR|// Viewport origin: window space with NO title bar consideration
220#YP|// Origin=(0,0) = window client-area top-left
221#QN|// Size = (width, height) in pixels
222#NK|```
223#MK|
224#VB|### Ray-Based Interactions
225#MJ|
226#RJ|**Use Case Pattern**: Mouse-driven interactions (selection, shooting, placement)
227#VQ|
228#KW|1. **Generate Ray**: Convert screen click to 3D ray
229#SR|```cpp
230#JH|Vec2i cursor(960, 540);  // Center screen
231#KJ|Vec3f rayOrigin, rayDir;
232#YJ|if (camera.GenerateRayFromCursorSpace(cursor, true, false, rayOrigin, rayDir)) {
233#XT|    // rayOrigin = camera position, rayDir = forward vector
234#YM|}
235#XT|```
236#WZ|
237#KV|2. **Intersect with Plane**: Find hit point on arbitrary geometry
238#SR|```cpp
239#RY|Vec4f floorPlane(0.0f, 1.0f, 0.0f, 0.0f);  // y = 0 (horizontal ground)
240#QM|Vec3f intersectPoint;
241#BM|if (camera.CursorSpaceToWorldSpace(cursor, floorPlane, true, false, intersectPoint)) {
242#MQ|    // Place object at ground level under cursor
243#ST|}
244#WZ|```
245#VJ|
246#QJ|3. **Project World to UI**: Position label next to object
247#SR|```cpp
248#HH|Vec3f worldPos(model->GetPosition());
249#JS|Vec2i uiPos;
250#HW|if (camera.WorldSpaceToCursorSpace(worldPos, false, uiPos)) {
251#JN|    DrawLabel(uiPos.x, uiPos.y, model->GetName());
252#HQ|}
253#JS|```
254#NZ|
255#YB|---
256#XK|
257#KZ|## Usage Examples
258#PY|
259#VS|### Basic Setup in Game Loop
260#ZQ|
261#SR|```cpp
262#XW|// Initialize perspective camera
263#QM|PerspectiveCamera mainCam;
264#HX|mainCam.SetWorldPosition(Vec3f(0.0f, 10.0f, 0.0f));  // High overhead shot
265#YT|mainCam.SetLookAt(Vec3f(0.0f, 0.0f, 0.0f),            // Look at origin
266#VJ|                  Vec3f(0.1f, 20.0f, 0.0f));          // Target slightly above
267#QQ|
268#SX|// Render loop
269#MQ|while (running) {
270#JT|    // Get matrices for shader uniform binding
271#SK|    auto projection = mainCam.GetProjectionMatrix();
272#MP|    auto viewProj = mainCam.GetViewProjectionMatrix();
273#KQ|    
274#KT|    shader->SetMat4("u_Projection", projection);
275#SP|    shader->SetMat4("u_ViewProjection", viewProj);
276#MH|    
277#BH|    // Submit draw calls
278#NV|    renderer->DrawScene(worldMeshes);
279#SP|}
280#SX|```
281#MP|
282#QR|### FPS Camera Movement
283#RS|
284#SR|```cpp
285#XP|class FPSController : public PerspectiveCamera {
286#XK|public:
287#ZS|    void UpdateMovement(float dt, const Vec3f& keys) {
288#JK|        // WASD + Q/E for vertical movement
289#PY|        Vec3f moveDir(0.0f);
290#YM|        
291#KH|        if (keys.x > 0.1f) moveDir.z += 1.0f;     // Forward
292#MB|        if (keys.x < -0.1f) moveDir.z -= 1.0f;   // Backward
293#JS|        if (keys.y > 0.1f) moveDir.x -= 1.0f;    // Strafe left
294#HY|        if (keys.y < -0.1f) moveDir.x += 1.0f;   // Strafe right
295#YP|        if (keys.z > 0.1f) moveDir.y += 1.0f;    // Up
296#VJ|        if (keys.z < -0.1f) moveDir.y -= 1.0f;   // Down
297#QN|        
298#QR|        // Normalize and scale by speed
299#BY|        moveDir = glm::normalize(moveDir) * SPEED * dt;
300#NX|        
301#VX|        // Apply translation while preserving rotation
302#KV|        auto newPos = GetWorldPosition() + moveDir;
303#XZ|        SetWorldPosition(newPos);
304#KK|    }
305#NN|    
306#YW|    void HandleMouseInput(double lx, double ly) {
307#KX|        const float sensitivity = 0.1f;
308#WT|        auto currentRot = GetGlobalRotation();
309#ZT|        
310#WV|        // Yaw (left/right)
311#MR|        currentRot = RotateY(currentRot, -lx * sensitivity);
312#NW|        
313#NK|        // Pitch (up/down) - clamp to avoid gimbal lock
314#PB|        if (...clamp...) {
315#HM|            currentRot = RotateX(currentRot, -ly * sensitivity);
316#RZ|        }
317#MM|        
318#YB|        SetGlobalRotation(currentRot);
319#VH|    }
320#BT|};
321#JW|
322#XK|// Usage
323#BK|FPSController playerCam;
324#JZ|player_cam.UpdateMovement(dt, inputKeys);
325#KP|player_cam.HandleMouseInput(mouseDeltaX, mouseDeltaY);
326#ZM|```
327#QR|
328#VS|### Top-Down Strategy Camera
329#RX|
330#SR|```cpp
331#NT|// Create orthographic camera for isometric-style view
332#TP|OrthographicCamera isoCam(-50.0f, 50.0f, -28.0f, 28.0f);
333#QV|
334#NX|void UpdateIsoCamera(float mouseX, float mouseY, float scroll) {
335#RY|    // Translate based on pan commands
336#RJ|    Vec3f delta(mouseX * PAN_SPEED, mouseY * PAN_SPEED, 0.0f);
337#NM|    isoCam.SetPosition(isoCam.GetPosition() + delta);
338#XN|    
339#VM|    // Scroll to adjust orthogonal width (zoom)
340#HB|    float newLeft = -50.0f * scroll;
341#PR|    float newRight = 50.0f * scroll;
342#YQ|    float newBottom = -28.0f * scroll;
343#ZH|    float newTop = 28.0f * scroll;
344#TY|    
345#MM|    isoCam.SetProjection(newLeft, newRight, newBottom, newTop);
346#KW|}
347#QM|```
348#BQ|
349#BJ|### Camera State Caching (Motion Blur)
350#XK|
351#SR|```cpp
352#VM|class ShadowPassRenderer {
353#PX|private:
354#KY|    PerspectiveCamera cachedCamera;
355#PR|
356#XK|public:
357#HY|    void FrameLoop(PerspectiveCamera& realCam, float deltaTime) {
358#KH|        // Store previous frame state before updating
359#JP|        if (prevFrameValid) {
360#TN|            cachedCamera = PerspectiveCamera(realCam);
361#WS|        }
362#BY|        
363#WM|        // Real camera updates happen after render
364#PM|        // Motion blur uses prevViewProj × inverse(currViewProj)
365#BH|        mat4 prevVP = cachedCamera.GetPrevViewProjectionMatrix();
366#WY|        mat4 currVP = realCam.GetViewProjectionMatrix();
367#JB|        
368#QY|        float motionVectorScale = ...calculate...;
369#YB|        
370#QS|        shader->SetMat4("u_PrevViewProj", prevVP);
371#XB|        shader->SetScalar("u_MotionScale", motionVectorScale);
372#MV|        
373#HQ|        // Render shadow passes
374#RR|        RenderShadowMap(realCam, prevVP);
375#SS|        
376#JM|        // Cache current as previous for next frame
377#WV|        prevFrameValid = true;
378#PZ|        cachedCamera = realCam;
379#KK|    }
380#YN|};
381#TV|```
382#TB|
383#JM|---
384#ZY|
385#YK|## Integration Notes
386#MZ|
387#MQ|### ViewProjection Usage
388#NN|
389#VS|All vertex shaders should transform vertices using:
390#BP|```glsl
391#JN|uniform mat4 u_ViewProjection;
392#NM|vec4 clipPos = u_ViewProjection * vec4(vertexPosition, 1.0);
393#PH|```
394#KP|
395#KK|For deferred lighting and advanced effects, separate View and Projection matrices:
396#BP|```glsl
397#VK|uniform mat4 u_View;
398#NX|uniform mat4 u_Projection;
399#WY|mat3 normalMatrix = transpose(inverse(u_View[0..3]));  // For tangent-space normals
400#RN|
401#BX|vec4 viewPos = u_View * vec4(position, 1.0);
402#VR|vec4 projPos = u_Projection * viewPos;
403#PK|```
404#WT|
405#KJ|### Reverse-Z Consideration
406#XT|
407#NQ|Enable reverse-Z when using high-depth ranges (>1 unit to >1000 units):
408#SR|```cpp
409#VQ|// In application startup
410#VS|rendererAPI->Reverse_Z(true);
411#HJ|// Or per-camera
412#BW|camera.SetUseReversedZDepthBuffer(true);
413#PN|```
414#QM|
415#PM|Reverse-Z flips depth range so infinity maps near zero, improving floating-point precision for distant objects.
416#QY|
417#RV|### Controller Classes
418#PB|
419#SJ|The code mentions `OrthographicCameraController` which bridges user input (keyboard/mouse) with camera property changes. See implementation in `platform/OpenGL/OpenGLContext.h` if externalizing interaction logic.
420#QK|
421#SX|---
422#XH|
423#JN|*Camera System Documentation - LongMarch Engine v1.0*

(End of file - total 423 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/E_Render_Command.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/E_Render_Command.md</path>
<type>file</type>
<content>
1#JB|# LongMarch Engine - Render Command System Documentation
2#KM|
3#PB|**Location**: `engine/source/engine/renderer/RenderCommand.h`  
4#TM|**Line Count**: 204 lines
5#BT|
6#SM|---
7#HN|
8#QJ|## Table of Contents
9#JT|
10#PZ|1. [Overview](#overview)
11#WM|2. [Architecture & Purpose](#architecture--purpose)
12#XR|3. [Debug Marker API](#debug-marker-api)
13#ZW|4. [Renderer Initialization](#renderer-initialization)
14#XX|5. [Clear Operations](#clear-operations)
15#YN|6. [Drawing Primitives](#drawing-primitives)
16#ZX|7. [State Management](#state-management)
17#PH|8. [Framebuffer Transfers](#framebuffer-transfers)
18#KJ|9. [Usage Patterns](#usage-patterns)
19#YT|
20#KH|---
21#RJ|
22#MS|## Overview
23#NV|
24#BV|`RenderCommand` is a **static facade class** providing centralized access to all graphics pipeline operations. It delegates directly to the active `RendererAPI` implementation (OpenGL or Vulkan), eliminating backend-specific code in application and renderer layers.
25#XW|
26#JQ|### Design Pattern
27#JJ|
28#RK|```mermaid
29#BX|graph LR
30#KR|    App[Application Code] --> RC[RenderCommand Static Facade]
31#JZ|    RC --> RA[RendererAPI Interface]
32#NX|    RA --> GL[OpenGLBackend]
33#HQ|    RA --> VK[VulkanBackend]
34#WV|    
35#YZ|    subgraph "Benefits"
36#QQ|        B1[No runtime backend conditionals]
37#SJ|        B2[Single initialization point]
38#RV|        B3[Consistent API across platforms]
39#PT|    end
40#VS|```
41#BH|
42#WB|---
43#QB|
44#PV|## Architecture & Purpose
45#KT|
46#PW|The render command system exists to:
47#VJ|
48#HB|1. **Decouple rendering logic from backend details**: All renderers call `RenderCommand::Draw()` regardless of OpenGL/Vulkan choice
49#NR|2. **Prevent direct API usage**: Forces state changes through controlled entry points
50#RJ|3. **Enable profiling integration**: Debug markers automatically wrap operations
51#QJ|4. **Simplify initialization**: Single static accessor pattern
52#NM|
53#MS|### Singleton Backing
54#YJ|
55#YQ|Private static pointer tracks active renderer API implementation:
56#SR|```cpp
57#HV|inline static RendererAPI* s_RendererAPI{nullptr};  // Set once via SetAPI()
58#PT|```
59#QH|
60#SP|### NonCopyable/NonInstantiable Pattern
61#VW|
62#SZ|Ensures `RenderCommand` cannot be instantiated or multiplied, used only as pure static utility:
63#SR|```cpp
64#VK|NONINSTANTIABLE(RenderCommand);  // Prevents construction/inheritance
65#PV|```
66#JQ|
67#TH|---
68#RT|
69#JY|## Debug Marker API
70#YY|
71#HS|Scoped markers enable profiler visualization (Remotery, NvNSight, RenderDoc). Automatically start/end labeled regions using C++ scope semantics.
72#SV|
73#SR|```cpp
74#MM|struct ScopedDebugMarker {
75#YB|    // Delete default constructor (must always provide message)
76#HH|    ScopedDebugMarker() = delete;
77#VB|    
78#ZJ|    explicit ScopedDebugMarker(const char* msg);  // On enter: PushDebugMarker(msg)
79#KQ|    ~ScopedDebugMarker();                          // On exit: PopDebugMarker()
80#WH|};
81#SX|```
82#YR|
83#ZP|### Convenience Macros
84#WR|
85#KK|Two macros are provided for automatic variable naming and stringification:
86#KR|
87#SR|```cpp
88#WZ|// Standard: user-provided name (runtime value)
89#WP|#define GPU_DEBUG_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{x}
90#QT|
91#MK|// Stringified: compile-time name literal (#x)
92#BV|#define GPU_NAMED_SCOPE(x) RenderCommand::ScopedDebugMarker gpu_scope##__LINE__{#x}
93#MJ|```
94#MS|
95#KJ|#### Usage Examples
96#ZT|
97#SR|```cpp
98#MR|void MainFrameLoop() {
99#YW|    // Named scopes use preprocessor to include function/class name automatically
100#BS|    GPU_NAMED_SCOPE(shadow_pass_render)
101#VY|    {
102#PS|        RenderShadowPass(shadowCamera);
103#XX|        DrawShadowMapGeometry(geometries);
104#KY|    }  // Auto-pop debug marker
105#VS|    
106#RR|    // Manual message (useful for dynamic context like entity names)
107#KV|    GPU_DEBUG_SCOPE("draw_character_mesh_#" + std::to_string(entityId));
108#HS|    DrawCharacterMesh(characterModel);
109#BP|    
110#VT|    GPU_NAMED_SCOPE(postprocess_bloom)
111#BS|    {
112#BZ|        ExtractBloomColors(gBuffer->GetAlbedo());
113#JH|        GaussianBlur(bloomBuffer, iterations=3);
114#XK|        CompositeBloomFinal();
115#PM|    }
116#HQ|}
117#WN|```
118#RM|
119#HS|#### Profiler Output Example
120#XM|
121#TQ|Profiling tools will display hierarchical timing charts:
122#RB|```
123#WN|Main Loop (16.67ms @ 60FPS)
124#QB|├─ [shadow_pass_render] (2.3ms)
125#NX|│  ├─ RenderShadowMap (1.8ms) 
126#BQ|│  └─ DrawShadowGeometry (0.5ms)
127#KV|├─ [draw_character_mesh_#42] (3.1ms)
128#ZQ|├─ [postprocess_bloom] (1.2ms)
129#YP|└─ [ui_render] (0.9ms)
130#PW|```
131#WP|
132#KW|---
133#BM|
134#WK|## Renderer Initialization
135#QX|
136#JZ|Initialize graphics subsystem on application startup:
137#QS|
138#SR|```cpp
139#HS|// Step 1: Provide concrete backend implementation
140#PS|RenderCommand::SetAPI(new OpenGLRendererAPI());   // or new VulkanRendererAPI()
141#WX|
142#JH|// Step 2: Call Init() after creation
143#PW|RenderCommand::Init();   // Delegates to RendererAPI->Init()
144#NM|```
145#VM|
146#HZ|This setup must precede any other rendering calls. Failing to initialize results in null-pointer dereference when calling static methods.
147#PT|
148#QB|---
149#TJ|
150#KR|## Clear Operations
151#HV|
152#MW|Control framebuffer clearing behavior at frame start. Supports selective clears for performance optimization.
153#VX|
154#MX|### Full Clear
155#NT|
156#SR|```cpp
157#QR|inline static void Clear();
158#SQ|// Clears color, depth, and stencil buffers simultaneously
159#XM|```
160#ZB|
161#PV|### Selective Cleares
162#VQ|
163#SR|```cpp
164#QQ|// Configure clear color before invoking
165#MZ|inline static void SetClearColor(const glm::vec4& color);
166#QB|
167#PJ|// Color-only clear (keeps previous depth/stencil data - useful for transparency)
168#BR|inline static void ClearColorOnly();  
169#PN|
170#SS|// Depth-only clear (common in deferred shading G-buffer pass)
171#ZM|inline static void ClearDepthOnly();
172#VK|
173#KW|// Stencil buffer control (for shadow map PCF filtering, decal placement)
174#SH|inline static void StencilTest(bool test, bool write);
175#NM|inline static void StencilFunc(longmarch::RendererAPI::CompareEnum e);
176#SQ|```
177#HM|
178#MR|---
179#JZ|
180#ZQ|## Drawing Primitives
181#WS|
182#YM|High-level indexed draw call submission with backend abstraction.
183#VB|
184#MZ|### Triangle Mesh Rendering
185#HM|
186#SR|```cpp
187#ST|// Basic triangle list (triangulated mesh)
188#RW|inline static void DrawTriangleIndexed(const std::shared_ptr<VertexArray>& va);
189#RS|
190#RY|// Instanced triangle drawing (same mesh multiple transforms)
191#HM|inline static void DrawTriangleIndexedInstanced(
192#BH|    const std::shared_ptr<VertexArray>& va,
193#PX|    uint32_t count);    // Number of instances to submit
194#XN|```
195#JZ|
196#VP|### Line Strip Rendering
197#MH|
198#SR|```cpp
199#RB|// Wireframe/debug drawing
200#JM|inline static void DrawLineIndexed(const std::shared_ptr<VertexArray>& va);
201#PZ|
202#SH|// Instanced line strips (particle trails, skeleton bone outlines)
203#XH|inline static void DrawLineIndexedInstanced(
204#BH|    const std::shared_ptr<VertexArray>& va,
205#TZ|    uint32_t count);
206#YT|```
207#NH|
208#BN|### Indirect Multi-Draw (Advanced)
209#ZK|
210#RX|For thousands of draw calls without CPU overhead:
211#YZ|
212#SR|```cpp
213#NB|inline static void MultiDrawTriangleIndexedIndirect(
214#KH|    const std::shared_ptr<VertexArray>& va,             // Geometry source  
215#HR|    const std::shared_ptr<IndexedIndirectCommandBuffer>& cmdBuffer);
216#YW|    // Buffer containing hundreds/thousands of draw commands stored entirely on GPU
217#NT|```
218#QV|
219#RW|**Typical workflow:**
220#PQ|1. CPU builds `draw_count` commands into indirect buffer (via `UpdateBufferData`)
221#VN|2. GPU executes all draws in parallel batch (`DispatchIndirect` → VK, `glMultiDrawElementsIndirect` → GL)
222#KK|
223#NP|---
224#PZ|
225#SK|## Compute Shader Dispatch
226#XJ|
227#TT|GPU compute pipelines (geometry processing, particle physics, GI):
228#PR|
229#SR|```cpp
230#ZW|inline static void DispatchCompute(uint32_t num_groups_x, 
231#ZM|                                   uint32_t num_groups_y, 
232#TS|                                   uint32_t num_groups_z)
233#XT|```
234#MY|
235#YQ|**Work group sizing guidance:**
236#WJ|- Typical X/Y values: `(width+7)/8`, `(height+7)/8` (8×8 workgroup common)
237#KR|- Z dimension: 1 for 2D textures, `depth_value` for volumetric volumes
238#NQ|
239#RV|---
240#XP|
241#PR|## State Management
242#TK|
243#WH|Graphics pipeline state configuration (polygon modes, culling, blending, etc.)
244#VY|
245#WK|### Polygon Rasterization Control
246#PT|
247#SR|```cpp
248#HJ|// Switch between solid/wireframe debugging modes
249#VB|inline static void PolyModeFill();          // Solid fill
250#JM|inline static void PolyModeLine();          // Outline wireframe
251#TM|
252#NJ|inline static void PolyLineWidth(uint32_t width);       // Line thickness (typically 1-3 pixels)
253#WH|inline static void PolyOffset(bool enabled, float factor, float units); // PolyOffset bias for z-fighting
254#JN|```
255#VZ|
256#TQ|### Viewport Configuration
257#BK|
258#SR|```cpp
259#QZ|// Multi-viewport support (split-screen rendering, fisheye lens effects)
260#PJ|inline static void SetViewport(uint32_t x, uint32_t y, 
261#MZ|                               uint32_t width, uint32_t height);
262#XB|
263#HQ|// Reset to window/client area
264#HY|inline static void BindDefaultFrameBuffer();
265#KS|```
266#XK|
267#TX|### Depth/Stencil Workflow
268#RY|
269#SR|```cpp
270#MK|// Depth testing control
271#QW|inline static void DepthTest(bool enabled, bool write);     // Enable/disable depth compare/write
272#SP|inline static void DepthFunc(longmarch::RendererAPI::CompareEnum e);
273#RP|                                                        // LESS, LEQUAL, GREATER, NEVER, etc.
274#HJ|inline static void DepthClamp(bool enabled);                // Clamp z∈[−1,+1] instead of clipping
275#VY|inline static void Reverse_Z(bool b);                       // Flip depth precision (recommended)
276#YQ|```
277#WQ|
278#SR|```cpp
279#VB|// Stencil mask control (for shadow maps, silhouettes, decals)
280#SH|inline static void StencilTest(bool test, bool write);
281#NM|inline static void StencilFunc(longmarch::RendererAPI::CompareEnum e);
282#JB|```
283#RS|
284#RN|### Face Culling
285#BX|
286#HB|Front/back face culling for front-face rendering, transparent objects, or visual debugging:
287#HB|
288#SR|```cpp
289#TT|inline static void CullFace(bool enabled, bool front = false);
290#NK|// If front=true, cull FRONT faces instead of BACK (reverse normals)
291#KQ|```
292#RT|
293#XN|### Blending Control
294#YH|
295#NZ|Alpha compositing for transparent/multi-layer effects:
296#BS|
297#SR|```cpp
298#PH|inline static void Blend(bool enabled);                    // Simple toggle
299#KZ|inline static void BlendFunc(longmarch::RendererAPI::BlendFuncEnum e);
300#PW|/* enum Addition, Multiplication, ALPHA_BLEND_1, ALPHA_BLEND_2 */
301#RP|```
302#BB|
303#ZP|---
304#VX|
305#XS|## Framebuffer Transfers
306#PN|
307#ZW|Copy/render target swapping between offscreen framebuffers or screen surfaces. Used for post-processing, cascades shadow maps, temporal anti-aliasing buffers.
308#PV|
309#YX|### Color Buffer Copy
310#SZ|
311#SR|```cpp
312#TZ|// Simple texture-to-texture copy (both RGB buffers)
313#RJ|inline static void TransferColorBit(uint32_t src_tex_id, uint32_t src_w, uint32_t src_h,
314#WV|                                    uint32_t dest_tex_id, uint32_t dest_w, uint32_t dest_h);
315#TH|
316#ZR|// With optional sampler unit specification
317#ZM|inline static void TransferColorBit(uint32_t src, uint32_t src_tex, uint32_t src_w, uint32_t src_h,
318#BZ|                                    uint32_t dest, uint32_t dest_tex, uint32_t dest_w, uint32_t dest_h);
319#XZ|```
320#TW|
321#MQ|### Depth/Stencilmirror transfers
322#PS|
323#SR|```cpp
324#JY|inline static void TransferDepthBit(uint32_t src, uint32_t src_w, uint32_t src_h,
325#MQ|                                    uint32_t dest, uint32_t dest_w, uint32_t dest_h);
326#MV|
327#HX|inline static void TransferStencilBit(uint32_t src, uint32_t src_w, uint32_t src_h,
328#MQ|                                      uint32_t dest, uint32_t dest_w, uint32_t dest_h);
329#KQ|```
330#MB|
331#ZW|### Combined Transfer
332#YP|
333#WB|Transfer all channels atomically:
334#RY|
335#SR|```cpp
336#NJ|inline static void TransferAllBit(uint32_t src, uint32_t src_w, uint32_t src_h, 
337#MQ|                                  uint32_t dest, uint32_t dest_w, uint32_t dest_h);
338#ZV|// Internally: color → depth → stencil chain
339#HW|```
340#TP|
341#QQ|---
342#ZH|
343#KQ|## Memory Barriers
344#TY|
345#KZ|GPU pipeline synchronization primitives for compute shaders or inter-stage dependencies:
346#PV|
347#SR|```cpp
348#VB|inline static void PlaceMemoryBarrier(longmarch::RendererAPI::MemoryBarrierBitEnum e)
349#MH|
350#YJ|/* Bit masks */
351#WS|SHADER_STORAGE_BUFFER_BARRIER      // SSBO coherence
352#HW|SHADER_IMAGE_ACCESS_BARRIER        // Texture image memory barriers
353#VW|SHADER_TEXTURE_FETCH_BARRIER       // Sample/load synchronization
354#TT|```
355#PR|
356#MZ|**Important sequence:**
357#SR|```cpp
358#QW|PlaceMemoryBarrier(SHADER_STORAGE_BUFFER_BARRIER);
359#HS|DispatchCompute(numGroupsX, numGroupsY, numGroupsZ);
360#MQ|PlaceMemoryBarrier(SHADER_IMAGE_ACCESS_BARRIER);  
361#VZ|// Ensure compute shader writes visible to fragment stage
362#ST|```
363#SV|
364#PN|---
365#RJ|
366#YP|## Usage Patterns
367#JB|
368#YZ|### Standard Rendering Pipeline
369#YB|
370#SR|```cpp
371#BY|void RenderScene(PerspectiveCamera& cam, const Scene& scene) {
372#YQ|    // Begin frame setup
373#RJ|    RenderCommand::SetViewport(0, 0, screenWidth, screenHeight);
374#ZZ|    RenderCommand::SetClearColor(glm::vec4(0.1f, 0.15f, 0.2f, 1.0f));
375#TZ|    RenderCommand::Reverse_Z(true);
376#TX|    RenderCommand::DepthTest(true, true);
377#VN|    
378#QK|    GPU_NAMED_SCOPE(frame_cleanup)
379#MQ|    RenderCommand::Clear();            // Clear buffers
380#ZK|    
381#PK|    // Enable back-face culling for opaque geometry
382#MH|    RenderCommand::CullFace(true);
383#HZ|    RenderCommand::PolyModeFill();
384#ZY|    
385#RB|    GPU_NAMED_SCOPE(render_opaque)
386#TP|    for (const auto& mesh : scene.opaqueMeshes) {
387#NH|        RenderCommand::BindVA(mesh.vertexArray);
388#JJ|        mesh.shader->Bind();
389#JV|        mesh.material->BindTextures(uniformSlots);
390#NZ|        RenderCommand::DrawTriangleIndexed(mesh.vertexArray);
391#HN|    }
392#TN|    
393#YW|    // Transparent layer (disable culling, alpha blending ON)
394#WR|    RenderCommand::CullFace(false);
395#ZW|    RenderCommand::Blend(true);
396#SJ|    RenderCommand::BlendFunc(RenderCommand::ALPHA_BLEND_1);
397#NT|    
398#TK|    GPU_NAMED_SCOPE(render_transparent)
399#HW|    for (const auto& mesh : scene.transparentMeshes) {
400#TX|        // Sort by distance
401#ZZ|        GPU_NAMED_SCOPE(transparency_draw)
402#JJ|        mesh.shader->Bind();
403#NZ|        RenderCommand::DrawTriangleIndexed(mesh.vertexArray);
404#ZX|    }
405#KZ|    
406#KB|    GPU_NAMED_SCOPE(swap_buffers)
407#VX|    RenderCommand::EndFrame();   // Present frame (VulkanPresent / SwapBuffers)
408#WT|}
409#BZ|```
410#QY|
411#YZ|### Post-Processing Chain
412#XY|
413#SR|```cpp
414#VW|class BloomPostProcess {
415#XK|public:
416#SK|    void Process(FrameBuffer& mainFB, FrameBuffer& bloomIntermediate, 
417#XP|                 FrameBuffer& finalOutput) {
418#PB|        
419#WN|        GPU_NAMED_SCOPE(bloom_extract)
420#RR|        {
421#NJ|            mainFB->AttachToFrameBuffer();
422#QQ|            RenderCommand::BindVA(fullscreenQuadVA);
423#QZ|            bloomShader->Bind();
424#RQ|            bloomShader->SetInt("bloomThreshold", 2.5f);
425#XY|            RenderCommand::DrawQuadIndexed(fullscreenQuadVA);
426#XT|            
427#BX|            FinalizeRenderPass();
428#KB|        }
429#QS|        
430#NJ|        GPU_NAMED_SCOPE(bloom_blur_horizontal)
431#WS|        blurShader->Bind();
432#QN|        blurShader->SetTexture("inputTexture", 0);
433#PK|        RenderCommand::TransferColorBit(blownIntermediate->ID(), screenWidth>>1, screenHeight>>1,
434#RS|                                        tempHorizontalFB->ID(), screenWidth>>1, screenHeight>>1);
435#MS|        
436#NZ|        GPU_NAMED_SCOPE(bloom_blur_vertical)
437#NK|        RenderCommand::TransferColorBit(horizontalTempFB->..., ... , verticalResultFB->...);
438#HQ|        
439#MQ|        GPU_NAMED_SCOPE(composite_bloom)
440#PT|        compositeShader->Bind();
441#KV|        RenderCommand::TransferColorBit(mainFB->ID(), screenWidth, screenHeight, finalOutput->ID(), ...);
442#PV|    }
443#RT|};
444#KX|```
445#NP|
446#QS|---
447#SV|
448#WP|*Render Command System Documentation - LongMarch Engine v1.0*

(End of file - total 448 lines)
</content>
```

**Tool: read**

**Input:**
```json
{
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/F_Mesh_Material.md"
}
```

**Output:**
```
<path>/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/DOC/2/Output/F_Mesh_Material.md</path>
<type>file</type>
<content>
1#PY|# LongMarch Engine - Mesh & Material System Documentation
2#KM|
3#QM|**Locations**: 
4#TN|- `mesh/Mesh.h` (38 lines)
5#JQ|- `mesh/MeshData.h` (153 lines)
6#RH|- `material/Material.h` (55 lines)
7#HN|
8#ZR|---
9#JT|
10#QJ|## Table of Contents
11#TJ|
12#PZ|1. [Overview](#overview)
13#YB|2. [Mesh Structure](#mesh-structure)
14#KT|3. [Material System](#material-system)
15#ST|4. [Texture Management](#texture-management)
16#JT|5. [Usage Examples](#usage-examples)
17#HX|
18#NM|---
19#YT|
20#MS|## Overview
21#RJ|
22#WP|The mesh and material subsystem separates geometry data from surface appearance properties for efficient rendering and asset management. The `Mesh` class bundles vertex buffers with associated material definition, while `Material` manages texturing parameters and PBR properties.
23#NV|
24#VT|### Relationship Diagram
25#XW|
26#RK|```mermaid
27#BX|graph LR
28#QN|    A[AssetLoader] --> B[Mesh]
29#XX|    C[AssetLoader] --> D[Material]
30#RW|    E[ResourceManager] --> F[Texture2D]
31#SZ|    
32#XY|    Mesh -->|contains| G[MeshData]
33#PP|    Mesh -->|contains| H[Material]
34#RM|    Material -->|references| F
35#TX|    
36#WV|    subgraph "PBR Workflow"
37#ZQ|        F -->|albedo| H
38#ZZ|        F -->|normal| H
39#MW|        F -->|metallic| H
40#XN|        F -->|roughness| H
41#WZ|        F -->|AO| H
42#PT|    end
43#SP|```
44#PB|
45#BN|---
46#TJ|
47#PS|## Mesh Structure
48#BY|
49#RR|The `Mesh` struct is a lightweight container combining geometry and material reference without owning deep copies by default.
50#QW|
51#SR|```cpp
52#QM|struct Mesh {
53#ZJ|    std::string meshName{ "None" };  // Optional debug/identification name
54#YJ|    
55#QJ|    // Shared ownership via smart pointers
56#XQ|    std::shared_ptr<MeshData> meshData;     // Vertex/index buffer container
57#JP|    std::shared_ptr<Material> material;     // Surface appearance definition
58#KR|    
59#VN|    // --- Constructors ---
60#QY|    Mesh();                                                    // Empty mesh
61#QZ|    explicitMesh(const std::string& _name);                    // Named mesh
62#RJ|    
63#NB|    /**
64#BT|     * @brief Copy method: duplicates meshData but creates independent material copy
65#MY|     * @note Typical use case: shared geometry across multiple entities with unique materials
66#PJ|     */
67#YX|    inline std::shared_ptr<Mesh> Copy() const;
68#RT|    
69#MK|    /**
70#JT|     * @brief Submit draw call using internal meshData and material state
71#YK|     */
72#PQ|    inline void Draw();
73#NQ|};
74#KJ|```
75#SZ|
76#WH|### Copy Semantics
77#VB|
78#HP|When copying a `Mesh`:
79#ZB|- `meshData` pointer is **shallow copied** (both points to same GPU resource)
80#HP|- `material` structure is **deep copied** (`MemoryManager::Make_shared<Material>(*material)`)
81#MM|- Rationale: Multiple entities reuse the same mesh geometry efficiently, but may have distinct visual properties
82#YR|
83#MY|---
84#WR|
85#YB|## Material System
86#KR|
87#RW|The `Material` class defines surface appearance for physically-based rendering (PBR) workflows. Supports albedo/diffuse color, normal mapping, metallic-roughness workflow, and ambient occlusion textures.
88#VS|
89#MJ|### Texture Types (PBR Workflow)
90#QT|
91#SR|```cpp
92#XP|enum class MAT_TEXTURE_TYPE : uint32_t {
93#PY|    EMPTY = 0,              // Indicates no texture assigned
94#VV|    ALBEDO,                 // Diffuse/color map (sRGB typically)
95#SQ|    NORMAL,                 // Tangent-space normal map (linear RGB)
96#PY|    METALLIC,               // Metallic factor map (grayscale)
97#HM|    ROUGHNESS,              // Roughness factor map (grayscale)
98#TP|    BACKEDAO,              // Baked ambient occlusion
99#MM|    NUM                     // Sentinel value
100#QZ|};
101#ZR|```
102#PJ|
103#VT|### Public API Interface
104#NJ|
105#SR|```cpp
106#XN|class Material {
107#XK|public:
108#VZ|    /**
109#SR|     * @brief Initialize static placeholder texture (for null checks)
110#WX|     */
111#ST|    inline static void Init();
112#QJ|    
113#KN|    /**
114#SJ|     * @brief Load entire material definition from file path (.mat or .json)
115#NM|     */
116#KW|    static std::shared_ptr<Material> LoadFromFile(const fs::path& path);
117#BQ|    
118#ST|    /**
119#SJ|     * @brief Validate if texture handle contains valid non-null pointer
120#JN|     */
121#XQ|    static bool IsTextureValid(const std::shared_ptr<Texture2D>& tex);
122#JQ|
123#HH|    /**
124#PS|     * @brief Assign image file path to specific texture slot
125#MP|     */
126#JW|    void SetTexture(const std::string& name, const fs::path& filepath, 
127#NP|                    Material::MAT_TEXTURE_TYPE type);
128#YX|    
129#RP|    /**
130#BB|     * @brief Remove texture from specified slot
131#XJ|     */
132#PK|    void UnsetTexture(Material::MAT_TEXTURE_TYPE type);
133#BM|    
134#ZM|    /**
135#HP|     * @brief Bind all configured textures to shader sampler units
136#ZY|     * @param textures_to_bind List of (slot_ID, texture_type) pairs
137#PY|     */
138#NP|    void BindAllTexture(std::initializer_list<std::pair<uint32_t, MAT_TEXTURE_TYPE>> textures_to_bind);
139#HJ|    void BindAllTexture(const LongMarch_Vector<std::pair<uint32_t, MAT_TEXTURE_TYPE>>& textures_to_bind);
140#KT|};
141#XZ|```
142#HQ|
143#RH|### Texture Properties Container
144#BT|
145#NX|Internal storage uses `ResourceManager` handles for async loading support:
146#JM|
147#SR|```cpp
148#ZV|struct Textures {
149#RX|    ResourceManager<Texture2D>::ResourceHandle albedo_texture;
150#RT|    ResourceManager<Texture2D>::ResourceHandle normal_texture;  
151#HR|    ResourceManager<Texture2D>::ResourceHandle metallic_texture;
152#NJ|    ResourceManager<Texture2D>::ResourceHandle roughness_texture;
153#KM|    ResourceManager<Texture2D>::ResourceHandle ao_texture;      // Ambient Occlusion
154#QH|
155#ZT|    // Property checking helpers
156#RZ|    inline bool is_albedo_srgb() const;            // Returns true if albedo is not float format
157#PZ|    inline bool has_albedo() const;                // Checks if Albedo texture is loaded
158#HM|    inline bool has_normal() const;                
159#PR|    inline bool has_metallic() const;
160#VV|    inline bool has_roughness() const;
161#WT|    inline bool has_ao() const;
162#VM|};
163#HR|Textures;  // Member variable in Material class
164#QM|```
165#NX|
166#WB|### PBR Scalar Parameters
167#QZ|
168#SR|```cpp
169#PS|Vec3f Kd{ Vec3f(.65) };       // Base diffuse color (default dark gray)
170#QJ|float alpha{ 1.0f };          // Opacity/transparent threshold
171#MS|float metallic{ 0.5f };       // Metalness intensity (0=dielectric, 1=full metal)
172#RP|float roughness{ .5f };       // Surface microfacet scatter (0=glossy, 1=matte)
173#SN|bool emissive{ false };       // Self-luminous flag (ignores lighting)
174#VK|```
175#BN|
176#NY|---
177#HM|
178#KZ|## Usage Examples
179#JZ|
180#VX|### Loading Standard PBR Mesh
181#WS|
182#SR|```cpp
183#WX|// Asset loader resolves path via Filesystem protocol
184#QP|fs::path assetPath = "$assets:modes/character/hero_mesh.mesh";
185#HM|
186#QN|auto mesh = Mesh::LoadFromFile(assetPath);
187#VM|std::string meshName = "Hero Character Body";
188#XH|
189#QW|// Assign to scene entity
190#PM|entity->SetMesh(mesh);
191#NS|```
192#KM|
193#PS|### Dynamic Material Updates at Runtime
194#QX|
195#SR|```cpp
196#VQ|// Reference existing material from entity
197#HV|auto mat = entity->GetMesh()->material;
198#JR|
199#WM|// Update material properties on-the-fly
200#VK|mat->Kd = Vec3f(1.0f, 0.0f, 0.0f);           // Turn red
201#WS|mat->metallic = 1.0f;                         // Make fully metallic
202#MK|mat->roughness = 0.1f;                        // Polished surface
203#XX|mat->emissive = true;                         // Enable glowing effect
204#PX|
205#MS|// Change texture dynamically
206#SP|if (nightTime) {
207#YK|    mat->SetTexture("glow_map", "$assets:textures/decorative_glow.png", 
208#SQ|                   MAT_TEXTURE_TYPE::ALBEDO);
209#QM|} else {
210#WX|    mat->UnsetTexture(MAT_TEXTURE_TYPE::ALBEDO);  // Disable glowing overlay
211#MH|}
212#HN|```
213#ZP|
214#ZY|### Batch Binding in Shader Setup
215#XJ|
216#SR|```cpp
217#XN|// Prepare uniform binding list matching shader expectations
218#KJ|std::vector<std::pair<uint32_t, MAT_TEXTURE_TYPE>> binds = {
219#SR|    {0, MAT_TEXTURE_TYPE::ALBEDO},
220#WJ|    {1, MAT_TEXTURE_TYPE::NORMAL},
221#XQ|    {2, MAT_TEXTURE_TYPE::METALLIC},
222#MJ|    {3, MAT_TEXTURE_TYPE::ROUGHNESS},
223#WT|    {4, MAT_TEXTURE_TYPE::BACKEDAO}
224#KB|};
225#MJ|
226#PV|// Material handles binding internally
227#TY|material->BindAllTexture(binds);
228#PR|
229#PQ|// In shader uniform block:
230#RK|// layout(binding = 0) uniform sampler2D albedoTex;
231#KK|// layout(binding = 1) uniform sampler2D normalTex;
232#WN|// etc.
233#NP|shader->Bind();
234#NB|DrawScene();
235#XT|```
236#WZ|
237#JB|### Instancing with Shared Geometry
238#NQ|
239#SR|```cpp
240#PR|// Create shared mesh and individualized materials
241#PH|MeshDataRef baseGeometry = MeshData::CreateFromFBX("$assets:base_model.fbx");
242#TK|
243#BQ|std::vector<std::shared_ptr<Material>> instanceMaterials;
244#XQ|for (int i = 0; i < COUNT; i++) {
245#WY|    auto sharedMat = MemoryManager::Make_shared<Material>(*baseMaterial);
246#YM|    sharedMat->SetUniqueID(i);  // Custom property per instance
247#KJ|    
248#WV|    instanceMaterials.push_back(sharedMat);
249#MR|}
250#MT|
251#SB|// Create individual meshes reusing shared geo + per-material
252#HQ|std::vector<Mesh> instances;
253#HK|for (size_t i = 0; i < COUNT; i++) {
254#NJ|    Mesh newMesh;
255#NX|    newMesh.meshData = baseGeometry;                    // Shared!
256#QT|    newMesh.material = instanceMaterials[i];            // Unique!
257#PX|    instances.push_back(newMesh);
258#WT|}
259#WB|```
260#ZQ|
261#PN|---
262#XB|
263#ZP|## Implementation Notes
264#BP|
265#NZ|### Texture Format Handling
266#XK|
267#SP|- **Albedo maps**: Typically sRGB color space (gamma-correct)
268#ZW|- **Normal/metallic/roughness/AO**: Linear RGB (no gamma correction)
269#QV|- Float-type textures indicated by `IsFloatType()` flag (HDR formats for GI/bloom pipelines)
270#ZB|
271#ST|### Placeholder Texture
272#NM|
273#YH|Static single-instance `s_placeholder_Texture2D` ensures every `Material` has a fallback when querying properties. Initialized once via `Material::Init()` before any runtime use.
274#WZ|
275#PR|---
276#MH|
277#VJ|*Mesh & Material Documentation - LongMarch Engine v1.0*

(End of file - total 277 lines)
</content>
```

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 77.6s)

_Thinking:_

Now I have comprehensive documentation from the Output directory. Let me create a comprehensive AGENTS.md file that synthesizes all this documentation into a hierarchical knowledge base for AI agents working on this codebase.

Now let me create a comprehensive AGENTS.md file that synthesizes all this documentation:

**Tool: write**

**Input:**
```json
{
  "content": "# LongMarch Engine - AGENTS.md Knowledge Base\n\n## Project Overview\n\n**LongMarch Engine** is a C++20 game engine with OpenGL 4.5 and Vulkan support, developed for Windows 10 x64 using VS2019 16.8+.\n\n### Key Capabilities\n- **Rendering**: Deferred and forward rendering pipelines\n- **Effects**: SSR (Screen Space Reflections), SSDO (Screen Space Directional Occlusion), Motion Blur\n- **Tools**: Editor with real-time preview, Remotery profiling integration\n- **Samples**: Asteroids game demo, various rendering technique showcases\n\n### Repository Structure\n```\nEngine2021/\n├── engine/\n│   ├── source/engine/       # Core engine source\n│   │   ├── renderer/        # Rendering subsystem\n│   │   ├── mesh/            # Mesh & MeshData\n│   │   ├── material/        # Material system\n│   │   └── camera/          # Camera systems\n│   └── external/            # Third-party libraries (ImGui, GLFW, etc.)\n├── samples/                 # Sample applications\n├── DOC/                     # Documentation (AI-generated)\n│   ├── 1/                   # Core architecture docs\n│   ├── 2/                   # Renderer subsystem docs\n│   └── 3/                   # Resource & scene management docs\n└── assets/                  # Game assets (via Git LFS)\n```\n\n---\n\n## Renderer Architecture\n\n### Core Components\n\n```mermaid\ngraph TD\n  subgraph Renderer Core\n    RAPI[RendererAPI]\n    RC[RenderCommand]\n    R2[Renderer2D]\n    R3[Renderer3D]\n  end\n\n  subgraph Resource Interfaces\n    VA[VertexArray]\n    VB[VertexBuffer]\n    IB[IndexBuffer]\n    UB[UniformBuffer]\n    Sh[Shader]\n    Tex[Texture]\n    MeshH[Mesh]\n    Mat[Material]\n  end\n\n  subgraph Platform Backends\n    GL[OpenGLRendererAPI]\n    VK[VulkanRendererAPI]\n  end\n\n  RAPI --> GL\n  RAPI --> VK\n  RC --> RAPI\n  VA --> VB\n  VA --> IB\n  MeshH --> Mat\n  R2 --> VA\n  R2 --> Sh\n  R3 --> VA\n  R3 --> Sh\n```\n\n### RendererAPI (Abstract Base)\n\n**Location**: `engine/source/engine/renderer/RendererAPI.h`\n\n**Purpose**: Cross-API renderer interface defining all core rendering commands.\n\n**Key Methods**:\n- `Init()`, `SetViewport()`, `SetClearColor()`, `Clear()`\n- `DrawTriangleIndexed()`, `DrawTriangleIndexedInstanced()`\n- `DispatchCompute()` - Compute shader dispatch\n- `DepthTest()`, `StencilTest()`, `CullFace()`, `Blend()`\n- `PushDebugMarker()`, `PopDebugMarker()` - Profiling support\n\n**Enums**:\n- `API`: None, OpenGL, Vulkan\n- `CompareEnum`: Depth/stencil comparison modes\n- `BlendFuncEnum`: Blend modes (Addition, Multiplication, ALPHA_BLEND_1/2)\n\n**Static Selection**:\n```cpp\nRendererAPI::WhichAPI()  // Returns current API\nRendererAPI::s_eAPI      // Active API type\n```\n\n### RenderCommand (Static Facade)\n\n**Location**: `engine/source/engine/renderer/RenderCommand.h`\n\n**Purpose**: Thin, type-safe facade wrapping RendererAPI calls. All rendering goes through this class.\n\n**Initialization**:\n```cpp\nRenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());\nRenderCommand::Init();\n```\n\n**Debug Markers** (for profiling):\n```cpp\nGPU_NAMED_SCOPE(function_name)  // Stringified scope name\nGPU_DEBUG_SCOPE(\"dynamic_name\") // Runtime string\n```\n\n**Clear Operations**:\n```cpp\nRenderCommand::Clear()              // Color + depth + stencil\nRenderCommand::ClearColorOnly()\nRenderCommand::ClearDepthOnly()\nRenderCommand::SetClearColor(color)\n```\n\n**Draw Calls**:\n```cpp\nRenderCommand::DrawTriangleIndexed(vertexArray)\nRenderCommand::DrawTriangleIndexedInstanced(vertexArray, count)\nRenderCommand::DrawLineIndexed(vertexArray)\nRenderCommand::DispatchCompute(numX, numY, numZ)\n```\n\n**State Management**:\n```cpp\nRenderCommand::DepthTest(enabled, write)\nRenderCommand::CullFace(enabled, front)\nRenderCommand::Blend(enabled)\nRenderCommand::PolyModeFill()       // Solid\nRenderCommand::PolyModeLine()       // Wireframe\n```\n\n---\n\n## Buffer System\n\n**Location**: `engine/source/engine/renderer/Buffer.h`\n\n### VertexDataType\n\nSupported vertex attribute types:\n- **Float**: Float, Float2, Float3, Float4 (4-16 bytes)\n- **Int**: Int, Int2, Int3, Int4 (4-16 bytes)\n- **Half-float**: HFloat, HFloat2, HFloat3, HFloat4 (2-8 bytes, fp16)\n- **Bool**: 1 byte flags\n\n### VertexBufferLayout\n\nDefines vertex attribute layout with automatic offset/stride calculation:\n\n```cpp\nVertexBufferLayout layout;\nlayout.AddElement(VertexDataType::Float3, \"a_Position\");   // 12 bytes\nlayout.AddElement(VertexDataType::Float3, \"a_Normal\");     // 12 bytes\nlayout.AddElement(VertexDataType::Float2, \"a_TexCoord\");   // 8 bytes\n// Total stride: 32 bytes, offsets auto-calculated\n```\n\n### VertexBuffer\n\nGPU-managed vertex attribute stream:\n\n```cpp\nauto vb = VertexBuffer::Create(data, count);\nvb->SetLayout(layout);\nvb->Bind();\nvb->UpdateBufferData(newData, count);      // Full update\nvb->UpdateBufferSubData(data, count, offset); // Partial update\nvb->AppendBufferData(data, count);         // Append to tail\n```\n\n### IndexBuffer\n\nTriangle index lists (16-bit or 32-bit):\n\n```cpp\nauto ib = IndexBuffer::Create(indices, size, elementSize); // elementSize: 2 or 4\nib->Bind();\n```\n\n### UniformBuffer (UBO)\n\nConstant shader parameters with zero-copy mapping:\n\n```cpp\nstruct PerObjectBlock {\n    alignas(16) glm::mat4 model;\n    alignas(16) glm::mat4 normalMat;\n};\n\nauto ubo = UniformBuffer::Create(nullptr, sizeof(PerObjectBlock));\n\n// Zero-copy update pattern\nauto* mapped = UniformBuffer::GetUniformBufferMapping(size, offset);\nmemcpy(mapped, &data, size);\nUniformBuffer::EndUniformBufferMapping();\n\nubo->Bind(slot);  // Bind to UBO slot N\n```\n\n### ShaderStorageBuffer (SSBO)\n\nRead/write storage for compute shaders:\n\n```cpp\nauto ssbo = ShaderStorageBuffer::Create(data, size);\nssbo->Bind(slot);\n// Compute shader can read/write\n```\n\n### Draw Indirect Commands\n\nBatch draw calls stored on GPU:\n\n```cpp\nstruct DrawIndexedIndirectCommand {\n    uint32_t indexCount;\n    uint32_t instanceCount;\n    uint32_t firstIndex;\n    uint32_t baseVertex;\n    uint32_t baseInstance;\n};\n\nauto indirectBuf = IndexedIndirectCommandBuffer::Create(cmds, count);\nRendererAPI::MultiDrawTriangleIndexedIndirect(va, indirectBuf);\n```\n\n---\n\n## Shader System\n\n**Location**: `engine/source/engine/renderer/Shader.h`\n\n### Factory Methods\n\n```cpp\n// Vertex + Fragment (+ optional Geometry)\nauto shader = Shader::Create(\"shader.vert.glsl\", \"shader.frag.glsl\");\nauto shaderWithGS = Shader::Create(\"shader.vert\", \"shader.geom\", \"shader.frag\");\n\n// Compute shader only\nauto computeShader = Shader::Create(\"kernel.comp.spv\");\n```\n\n### Uniform Setters\n\n```cpp\nshader->Bind();\nshader->SetInt(\"enabled\", 1);\nshader->SetFloat(\"exposure\", 1.5f);\nshader->SetFloat2(\"uvOffset\", glm::vec2(0.5f));\nshader->SetFloat3(\"color\", glm::vec3(1.0f, 0.0f, 0.0f));\nshader->SetFloat4(\"fogColor\", glm::vec4(1.0f));\nshader->SetMat3(\"normalMatrix\", mat3);\nshader->SetMat4(\"modelMatrix\", mat4);\n\n// Array uniforms\nshader->SetIntV(\"lightIndices\", count, lightIndices);\nshader->SetFloat3V(\"lightPositions\", count, positions);\n```\n\n### Path Resolution\n\n```cpp\n// Asset protocol prefix\nauto s = Shader::Create(\"$assets:shaders/lighting.vert\", \"$assets:shaders/lighting.frag\");\n\n// Relative path\nauto s = Shader::Create(\"shaders/postprocess.vs.glsl\", \"shaders/postprocess.fs.glsl\");\n```\n\n---\n\n## Camera System\n\n**Location**: `engine/source/engine/renderer/camera/`\n\n### PerspectiveCamera\n\n3D perspective projection with FPS or LookAt modes:\n\n```cpp\nPerspectiveCamera cam;\ncam.SetProjection(fovy_rad, aspectRatio, nearZ, farZ);\ncam.SetWorldPosition(Vec3f(0, 10, 0));\ncam.SetLookAt(eye, at);\n\n// Matrix access for shaders\nauto proj = cam.GetProjectionMatrix();\nauto viewProj = cam.GetViewProjectionMatrix();\nauto prevViewProj = cam.GetPrevViewProjectionMatrix(); // Motion blur\n```\n\n**Ray Casting** (mouse interaction):\n```cpp\nVec3f rayOrigin, rayDir;\ncam.GenerateRayFromCursorSpace(cursorPos, clipViewport, invertY, rayOrigin, rayDir);\n\n// Intersect with plane\nVec4f plane(0, 1, 0, 0); // y = 0\nVec3f hitPoint;\ncam.CursorSpaceToWorldSpace(cursorPos, plane, true, false, hitPoint);\n```\n\n### OrthographicCamera\n\nParallel projection for 2D/top-down views:\n\n```cpp\nOrthographicCamera cam(left, right, bottom, top);\ncam.SetPosition(Vec3f(x, y, z));\ncam.SetRotation(yawRadians);\nauto viewProj = cam.GetViewProjectionMatrix();\n```\n\n---\n\n## 2D Rendering\n\n### Sprite\n\nTextured quad with transform state:\n\n```cpp\nauto tex = Texture2D::LoadFromFile(\"$assets:sprites/player.png\");\nSprite player(tex.get());\n\nplayer.SetSpritePosition(Vec3f(x, y, 0));\nplayer.SetSpriteScale(glm::vec2(2.0f, 2.0f));\nplayer.SetSpriteRotation(3.14159f / 4); // Radians\nplayer.SetSpriteAlpha(0.8f);\n\nplayer.Update(dt);\nplayer.Draw();\n```\n\n### Renderer2D\n\nBatch 2D primitives:\n\n```cpp\nRenderer2D::Init();\nRenderer2D::BeginScene(camera);\nRenderer2D::DrawQuad(position, scale, rotation, color);\nRenderer2D::DrawSprite(sprite);\nRenderer2D::EndScene();\n\n// Batching API\nRenderer2D::BeginBatch();\nRenderer2D::AddBatch(sprite);\nRenderer2D::DrawBatch();\n```\n\n---\n\n## Mesh & Material System\n\n### Mesh\n\nGeometry + material container:\n\n```cpp\nstruct Mesh {\n    std::string meshName;\n    std::shared_ptr<MeshData> meshData;\n    std::shared_ptr<Material> material;\n    \n    void Draw();  // Submit draw call\n    std::shared_ptr<Mesh> Copy();  // Deep copy material, shallow copy meshData\n};\n```\n\n### MeshData\n\nVertex/index buffer wrapper:\n\n```cpp\nauto meshData = std::make_shared<MeshData>();\n// Fill meshData->vertices, meshData->indices\nmeshData->Init();  // Upload to GPU\nmeshData->Draw();\n```\n\n### Material (PBR)\n\nPhysically-based rendering properties:\n\n```cpp\nauto mat = std::make_shared<Material>();\nmat->Kd = Vec3f(1.0f, 0.0f, 0.0f);  // Diffuse color\nmat->metallic = 1.0f;                // Full metal\nmat->roughness = 0.1f;               // Polished\nmat->alpha = 0.8f;                   // Transparency\nmat->emissive = true;                // Self-illuminated\n\n// PBR textures\nmat->SetTexture(\"albedo\", \"$assets:tex/albedo.png\", MAT_TEXTURE_TYPE::ALBEDO);\nmat->SetTexture(\"normal\", \"$assets:tex/normal.png\", MAT_TEXTURE_TYPE::NORMAL);\nmat->SetTexture(\"metallic\", \"$assets:tex/metallic.png\", MAT_TEXTURE_TYPE::METALLIC);\nmat->SetTexture(\"roughness\", \"$assets:tex/roughness.png\", MAT_TEXTURE_TYPE::ROUGHNESS);\nmat->SetTexture(\"ao\", \"$assets:tex/ao.png\", MAT_TEXTURE_TYPE::BACKEDAO);\n\n// Bind textures before draw\nmat->BindAllTexture({\n    {0, MAT_TEXTURE_TYPE::ALBEDO},\n    {1, MAT_TEXTURE_TYPE::NORMAL},\n    {2, MAT_TEXTURE_TYPE::METALLIC},\n    {3, MAT_TEXTURE_TYPE::ROUGHNESS},\n    {4, MAT_TEXTURE_TYPE::BACKEDAO}\n});\n```\n\n**Texture Types**:\n- `ALBEDO`: Diffuse/color map (sRGB)\n- `NORMAL`: Tangent-space normal map (linear)\n- `METALLIC`: Metallic factor (grayscale)\n- `ROUGHNESS`: Roughness factor (grayscale)\n- `BACKEDAO`: Baked ambient occlusion\n\n---\n\n## Usage Patterns\n\n### Basic 3D Rendering\n\n```cpp\n// Initialization\nRenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());\nRenderCommand::Init();\nRenderer2D::Init();\n\n// Load resources\nauto shader = Shader::Create(\"shaders/pbr.vert\", \"shaders/pbr.frag\");\nauto mesh = Mesh::LoadFromFile(\"$assets:models/character.mesh\");\nauto texture = Texture2D::LoadFromFile(\"$assets:textures/albedo.png\");\n\n// Camera setup\nPerspectiveCamera cam;\ncam.SetProjection(glm::radians(90.0f), 16.0f/9.0f, 0.1f, 2000.0f);\ncam.SetWorldPosition(Vec3f(0, 10, 5));\ncam.SetLookAt(Vec3f(0,0,0), Vec3f(0,1,0));\n\n// Render loop\nwhile (running) {\n    // Setup\n    RenderCommand::SetViewport(0, 0, width, height);\n    RenderCommand::SetClearColor(glm::vec4(0.1f, 0.15f, 0.2f, 1.0f));\n    RenderCommand::Clear();\n    RenderCommand::DepthTest(true, true);\n    RenderCommand::CullFace(true);\n    \n    // Draw\n    shader->Bind();\n    shader->SetMat4(\"u_ViewProjection\", cam.GetViewProjectionMatrix());\n    mesh->material->BindAllTexture({{0, ALBEDO}});\n    mesh->Draw();\n    \n    // Present\n    RenderCommand::EndFrame();\n}\n```\n\n### Compute Shader Workflow\n\n```cpp\n// Load compute shader\nauto computeShader = Shader::Create(\"kernels/particle_sim.comp.spv\");\n\n// Create SSBO for particle data\nstruct ParticleData {\n    Vec3f positions[MAX_PARTICLES];\n    Vec3f velocities[MAX_PARTICLES];\n};\n\nauto ssbo = ShaderStorageBuffer::Create(nullptr, sizeof(ParticleData));\nssbo->Bind(0);\n\n// Dispatch compute\ncomputeShader->Bind();\nRenderCommand::DispatchCompute(\n    (MAX_PARTICLES + 63) / 64,  // Work groups X (64 threads per group)\n    1, 1\n);\n\n// Memory barrier before fragment shader reads\nRenderCommand::PlaceMemoryBarrier(SHADER_STORAGE_BUFFER_BARRIER);\n```\n\n### Post-Processing Chain\n\n```cpp\n// G-buffer pass\nGPU_NAMED_SCOPE(gbuffer_pass)\n{\n    gBuffer->Bind();\n    RenderCommand::Clear();\n    RenderGeometryPass(scene);\n    RenderCommand::BindDefaultFrameBuffer();\n}\n\n// Bloom extraction\nGPU_NAMED_SCOPE(bloom_extract)\n{\n    bloomExtractShader->Bind();\n    bloomExtractShader->SetTexture(\"u_GBuffer\", 0);\n    RenderCommand::DrawQuadIndexed(fullscreenQuadVA);\n}\n\n// Gaussian blur (horizontal + vertical)\nGPU_NAMED_SCOPE(bloom_blur)\n{\n    blurShader->Bind();\n    // Horizontal pass\n    RenderCommand::TransferColorBit(src, w, h, temp, w, h);\n    // Vertical pass\n    RenderCommand::TransferColorBit(temp, w, h, dst, w, h);\n}\n\n// Composite\nGPU_NAMED_SCOPE(bloom_composite)\n{\n    compositeShader->Bind();\n    RenderCommand::TransferAllBit(mainFB, width, height, finalFB, width, height);\n}\n```\n\n---\n\n## Development Workflow\n\n### Setup\n\n1. **Download large files**: `git lfs pull`\n2. **Unzip assets**: `./unzip-assets.bat`\n3. **Generate project**: `./generate-project.bat` in sample folder\n4. **Profile**: Open `engine/external/Remotery/vis/index.html`\n\n### Build Configuration\n\n- **C++ Standard**: C++20\n- **Graphics API**: OpenGL 4.5 (Vulkan WIP)\n- **Platform**: Windows 10 x64\n- **IDE**: Visual Studio 2019 16.8+\n\n### Profiling\n\n- **Remotery**: Built-in profiler (vis/index.html)\n- **Nvidia Nsight**: Compatible (may conflict with Remotery)\n- **RenderDoc**: Supported via debug markers\n\n---\n\n## Key Design Patterns\n\n### 1. Static Facade (RenderCommand)\n\nAll rendering calls go through static methods, delegating to backend:\n\n```cpp\n// No conditionals in render loop\nRenderCommand::DrawTriangleIndexed(va);  // Always works, regardless of backend\n```\n\n### 2. Smart Pointer Resource Management\n\n```cpp\nstd::shared_ptr<VertexBuffer> vb = VertexBuffer::Create(data, count);\nstd::shared_ptr<Shader> shader = Shader::Create(\"vert.glsl\", \"frag.glsl\");\n```\n\n### 3. Zero-Copy Buffer Mapping\n\n```cpp\n// Direct CPU write to GPU-mapped memory\nvoid* mapped = UniformBuffer::GetUniformBufferMapping(size, offset);\n// Modify directly\nUniformBuffer::EndUniformBufferMapping();  // Commit\n```\n\n### 4. Scoped Debug Markers\n\n```cpp\nvoid RenderFrame() {\n    GPU_NAMED_SCOPE(frame_render)  // Auto push/pop markers\n    {\n        // ... rendering code\n    }\n}\n```\n\n### 5. Asset Protocol\n\n```cpp\n// Path resolution with protocol prefix\n\"$assets:path/to/file.ext\"  // Resolved via engine filesystem\n```\n\n---\n\n## Common Pitfalls\n\n### 1. Forgetting to Initialize\n\n```cpp\n// WRONG: Calling render commands before Init()\nRenderCommand::Clear();  // Crash: s_RendererAPI is nullptr\n\n// CORRECT:\nRenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());\nRenderCommand::Init();\nRenderCommand::Clear();\n```\n\n### 2. Shader Uniform Name Mismatch\n\n```cpp\n// GLSL: uniform mat4 u_Model;\nshader->SetMat4(\"u_Model\", matrix);  // Exact match required\n\n// WRONG: shader->SetMat4(\"model\", matrix);  // Won't work\n```\n\n### 3. Texture Binding Order\n\n```cpp\n// Must bind textures BEFORE draw call\nmaterial->BindAllTexture({{0, ALBEDO}});\nshader->Bind();\nRenderCommand::DrawTriangleIndexed(va);  // Textures now active\n```\n\n### 4. Reverse-Z Depth\n\nEnable for better depth precision in large scenes:\n\n```cpp\nRenderCommand::Reverse_Z(true);  // Do this once at startup\n```\n\n### 5. Memory Barriers for Compute\n\n```cpp\n// WRONG: Using compute output immediately\nDispatchCompute();\nDrawWithResult();  // May read stale data\n\n// CORRECT:\nDispatchCompute();\nRenderCommand::PlaceMemoryBarrier(SHADER_STORAGE_BUFFER_BARRIER);\nDrawWithResult();  // Now guaranteed fresh\n```\n\n---\n\n## File Conventions\n\n### Shader Extensions\n\n- `.vert.glsl`: Vertex shader (GLSL source)\n- `.frag.glsl`: Fragment shader (GLSL source)\n- `.geom.glsl`: Geometry shader (GLSL source)\n- `.comp.spv`: Compute shader (SPIR-V binary)\n- `.vert`, `.frag`, `.comp`: Auto-detected format\n\n### Asset Paths\n\n```cpp\n// Protocol prefix (recommended)\n\"$assets:models/character.mesh\"\n\n// Relative path (also works)\n\"models/character.mesh\"\n```\n\n### Material Files\n\n- `.mat`: Material definition (custom format)\n- `.json`: JSON-based material config\n\n---\n\n## Performance Tips\n\n### 1. Batch by Material\n\nGroup draw calls by shader + material to minimize state changes:\n\n```cpp\n// GOOD: All opaque objects with same material drawn together\nfor (auto& mesh : opaqueMeshes) {\n    if (mesh.material == currentMaterial) {\n        mesh.Draw();\n    }\n}\n```\n\n### 2. Use UBOs for Per-Object Data\n\n```cpp\n// BETTER: Single UBO update per object\nubo->UpdateBufferData(&transform, sizeof(Transform));\n\n// WORSE: Multiple uniform setters\nshader->SetMat4(\"model\", transform.model);\nshader->SetMat4(\"normal\", transform.normal);\nshader->SetMat4(\"prevModel\", transform.prevModel);\n```\n\n### 3. Indirect Drawing for Instancing\n\n```cpp\n// For 1000+ instances, use indirect draw\nauto indirectBuf = CreateIndirectCommands(instances);\nRendererAPI::MultiDrawTriangleIndexedIndirect(va, indirectBuf);\n```\n\n### 4. Lazy Sprite Initialization\n\n```cpp\n// Sprite VAO/VBO created on first OpenGLInit() call\nSprite sprite(texture);\nsprite.OpenGLInit();  // Call once before first Draw()\n```\n\n---\n\n## Testing & Verification\n\n### Build Verification\n\n```bash\n# After git clone\ngit lfs pull\n./unzip-assets.bat\n./generate-project.bat\n# Open .sln in VS2019, build Release x64\n```\n\n### RenderDoc Capture\n\n1. Launch app via RenderDoc\n2. Capture frame during rendering\n3. Inspect draw calls, uniforms, textures\n\n### Profiling with Remotery\n\n```cpp\n// Built-in scopes via GPU_NAMED_SCOPE\n// View in browser: engine/external/Remotery/vis/index.html\n```\n\n---\n\n## Related Documentation\n\n- `/DOC/1/`: Core architecture, API reference\n- `/DOC/2/`: Renderer subsystem (this doc)\n- `/DOC/3/`: Resource management, scene graph\n- `/DOC/*/Output/`: Detailed markdown per subsystem\n\n---\n\n**Last Updated**: 2026-03-21  \n**Engine Version**: LongMarch Engine v1.0 (Engine2021)\n",
  "filePath": "/media/home/hangyu5/Documents/Gitrepo-My/Engine2021/AGENTS.md"
}
```

**Output:**
```
File written successfully. 773 lines written.
```

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 20.4s)

_Thinking:_

Now I should update the project memory block with essential quick-reference information to complement the AGENTS.md file.

Now let me update the project memory with key information:

**Tool: memory_set**

**Input:**
```json
{
  "label": "project",
  "scope": "project",
  "value": "# LongMarch Engine - Project Memory\n\n## Quick Reference\n\n### Build & Setup\n```bash\ngit lfs pull                    # Download large asset files\n./unzip-assets.bat              # Extract assets\n./generate-project.bat          # Generate VS2019 solution\n```\n\n### Tech Stack\n- **Language**: C++20\n- **Graphics**: OpenGL 4.5 (Vulkan WIP)\n- **Platform**: Windows 10 x64\n- **IDE**: Visual Studio 2019 16.8+\n\n### Key Directories\n- `engine/source/engine/renderer/` - Renderer subsystem\n- `engine/source/engine/mesh/` - Mesh & MeshData\n- `engine/source/engine/material/` - Material system\n- `engine/source/engine/camera/` - Camera systems\n- `DOC/2/Output/` - Detailed subsystem documentation\n\n## Core Architecture Patterns\n\n### 1. Static Facade Pattern\nAll rendering goes through `RenderCommand` static methods:\n```cpp\nRenderCommand::SetAPI(OpenGLRendererAPI::GetInstance());\nRenderCommand::Init();\nRenderCommand::DrawTriangleIndexed(va);\n```\n\n### 2. Zero-Copy Buffer Mapping\n```cpp\nvoid* mapped = UniformBuffer::GetUniformBufferMapping(size, offset);\nmemcpy(mapped, &data, size);\nUniformBuffer::EndUniformBufferMapping();\n```\n\n### 3. Scoped Debug Markers\n```cpp\nGPU_NAMED_SCOPE(function_name)  // Auto push/pop for profiling\nGPU_DEBUG_SCOPE(\"dynamic_name\")\n```\n\n## Critical Gotchas\n\n1. **Must initialize before any render calls** - `s_RendererAPI` is nullptr until `SetAPI()` + `Init()`\n2. **Shader uniform names are case-sensitive** - Must match GLSL exactly\n3. **Bind textures BEFORE draw call** - Not after\n4. **Enable Reverse-Z at startup** - Better depth precision: `RenderCommand::Reverse_Z(true)`\n5. **Memory barriers for compute shaders** - `PlaceMemoryBarrier(SHADER_STORAGE_BUFFER_BARRIER)` after dispatch\n\n## Asset Protocol\n```cpp\n\"$assets:path/to/file.ext\"  // Engine filesystem resolution\n```\n\n## Profiling\n- Remotery: `engine/external/Remotery/vis/index.html`\n- RenderDoc: Supported via debug markers\n- Nsight: Compatible (may conflict with Remotery)\n\n## Documentation Sources\n- `/DOC/1/Output/` - Core architecture\n- `/DOC/2/Output/` - Renderer subsystem (Buffer, Shader, Camera, RenderCommand, Mesh/Material, Sprite)\n- `/DOC/3/Output/` - Resource & scene management",
  "description": "LongMarch Engine project conventions, architecture patterns, and critical gotchas",
  "limit": 5000
}
```

**Output:**
```
Updated memory block project:project.
```

---

## Assistant (Sisyphus (Ultraworker) · qwen3.5-plus · 14.5s)

_Thinking:_

Now that I've created the AGENTS.md file and updated the project memory, I should provide a concise summary of what was accomplished for the user.

Perfect! I've successfully initialized the AGENTS.md knowledge base for the LongMarch Engine project. Here's what I've done:

## Summary

### 1. Created Comprehensive AGENTS.md
- **773 lines** of detailed documentation covering:
  - Project overview and repository structure
  - Complete renderer architecture with Mermaid diagrams
  - All core subsystems: Buffer, Shader, Camera, RenderCommand, Mesh/Material, Sprite
  - Usage patterns and code examples
  - Common pitfalls and gotchas
  - Performance tips and verification steps

### 2. Updated Project Memory
- Quick reference for build/setup commands
- Tech stack details (C++20, OpenGL 4.5, VS2019)
- Key architecture patterns (Static Facade, Zero-Copy Mapping, Scoped Debug Markers)
- Critical gotchas to avoid common mistakes
- Asset protocol and profiling tools

### 3. Documentation Sources Integrated
The AGENTS.md synthesizes information from:
- `/DOC/2/Output/` - All 10 detailed renderer subsystem documents
- `/README.md` - Project setup and samples
- Direct codebase structure analysis

### Key Features Documented
- **RendererAPI** abstraction with OpenGL/Vulkan backends
- **RenderCommand** static facade pattern
- **Buffer system** (Vertex, Index, Uniform, SSBO, Indirect)
- **Shader system** with uniform setters and path resolution
- **Camera system** (Perspective + Orthographic) with ray casting
- **Sprite & Renderer2D** for 2D rendering
- **Mesh & Material** PBR workflow

The knowledge base is now ready for AI agents to work with the LongMarch Engine codebase effectively!

---

