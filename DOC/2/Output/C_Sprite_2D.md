# LongMarch Engine - Sprite & 2D Rendering Documentation

**Location**: `engine/source/engine/renderer/Sprite.h`  
**Line Count**: 62 lines

---

## Table of Contents

1. [Overview](#overview)
2. [Sprite Class Interface](#sprite-class-interface)
3. [Properties & State Management](#properties--state-management)
4. [Rendering Lifecycle](#rendering-lifecycle)
5. [Usage Examples](#usage-examples)

---

## Overview

The `Sprite` class provides a high-level 2D rendering primitive for displaying textured rectangles on screen. It encapsulates texture management, vertex buffer generation, transform state (position/scale/rotation), and per-sprite alpha compositing. Optimized for immediate-mode rendering in UI systems, debug overlays, and 2D game objects.

### Dependencies
- `Texture2D`: Source texture data
- `VertexArray`: GPU geometry container
- `VertexBuffer`: Vertices storage
- `Shader`: Sprite-specific shader program

---

## Sprite Class Interface

```cpp
class ENGINE_API Sprite {
public:
    // --- Constructors/Destructor ---
    
    Sprite();                                              // Default empty sprite
    Sprite(Texture2D* texture2D);                          // Initialize with texture
    ~Sprite();                                             // Cleanup GPU resources
    
    /**
     * @brief OpenGL-specific initialization (lazy load)
     */
    void OpenGLInit();
    
    /**
     * @brief Update internal state (animation, time-based effects)
     * @param ts Time step in seconds
     */
    void Update(double ts);
    
    /**
     * @brief Submit draw call to active renderer
     */
    void Draw();                                         // Public render entry point
    
    // Internal low-level rendering
    void DrawInternal(const glm::vec2& rect,               // Texture rectUV
                      const glm::vec2& texCoord,           // Sampling coordinates
                      const glm::vec2& texCoordOffset);   // Texture offset
    
    // --- Setters (see below) ---
    // --- Getters (see below) ---
};
```

---

## Properties & State Management

### Texture Management

```cpp
void SetSpriteTexture(const std::shared_ptr<Texture2D>& texture2D);
// Replacement of current sprite texture
```

```cpp
uint32_t GetTextureWidth() const;      // Returns width in pixels
uint32_t GetTextureHeight() const;     // Returns height in pixels
```

### Transform Properties

#### Position (2D Screen Space)
```cpp
void SetSpritePosition(const Vec3f& pos);
// Sets sprite world position (z-component unused for sprites typically)
Vec3f m_Position;  // Direct access to member for debugging
```

#### Dimensions & Local Coordinates
```cpp
uint32_t GetSpriteWidth() const;       // Current rendered width
uint32_t GetSpriteHeight() const;      // Current rendered height

void SetSpriteWidth(int w);            // Logical dimensions (for clipping/collision)
void SetSpriteHeight(int h);
```

#### Screen Placement
```cpp
void SetSpriteX(int x);                // X coordinate (screen space)
void SetSpritey(int y);                // Y coordinate (screen space)
```

#### Scaling & Rotation
```cpp
void SetSpriteScale(const glm::vec2& scale);  // 2D scale factor (x,y)
void SetSpriteRotation(float rotation);        // Rotation in radians
                                            // Positive = counter-clockwise
                                            ``` 

### Appearance Control

#### Alpha Blending
```cpp
void SetSpriteAlpha(float alpha);         // Opacity (0.0 = transparent → 1.0 = opaque)
float GetSpriteAlpha();                   // Get current alpha value
```

#### Shader Override
```cpp
void SetSpriteShader(const std::string& name);  // Custom shader (path/name)
void ResetSpriteShader();                       // Revert to default sprite shader
```

---

## Rendering Lifecycle

### Initialization Flow

1. **Construction**: Either default (`Sprite()`) or with pre-loaded texture (`Sprite(texture)`)
2. **Lazy Init**: First call to `OpenGLInit()` sets up VAO/VBO
3. **State Updates**: Modify properties (position/scale/rotation) as needed
4. **Render Loop**: Call `Update(dt)` then `Draw()` each frame

### Vertex Buffer Structure

Internally, `m_VertexData` and `m_TexCoord` vectors store quad geometry:

```cpp
// Typical quad vertex format (6 vertices for two triangles):
struct Vertex {
    Vec3f position;      // xyz screen position
    Vec2f texCoord;      // uv texture coordinates
    uint8_t color[4];    // rgba packing (optional, not shown)
};
```

`s_SpriteVertexArray` manages this data on GPU via VertexBuffer binding.

---

## Usage Examples

### Basic Static Sprite

```cpp
// Create sprite from texture
auto tex = Texture2D::LoadFromFile("$assets:sprites/player.png");
Sprite player(tex.get());

// Configure appearance
player.SetSpritePosition(Vec3f(1920 / 2, 1080 / 2, 0.0f));  // Center screen
player.SetSpriteScale(glm::vec2(2.0f, 2.0f));              // Double size
player.SetSpriteAlpha(1.0f);

// Draw in main loop
while (gameRunning) {
    player.Update(deltaTime);
    player.Draw();
}
```

### Animated Sprite Sheet

```cpp
// Single sprite instance reused for animation frames
Sprite animSprite(nullptr);  
animSprite.SetSpriteShader("shaders/sprite_alpha_test.vs.glsl|fs.glsl");

// Setup for specific tile from sprite sheet
void Animate(Sprite& sprite, int tileIndex, int tilesX, float tileSize, double dt) {
    int row = tileIndex / tilesX;
    int col = tileIndex % tilesX;
    
    // Calculate texture rectangle (clamped to valid region)
    float u = col * tileSize;
    float v = row * tileSize;
    
    // Update transformation
    sprite.SetSpritePosition(characterPos);
    
    // Internally call DrawInternal (or expose higher-level API)
    sprite.DrawInternal(
        glm::vec2(tileSize),           // Display rect
        glm::vec2(tileSize, tileSize), // Full texture UV
        glm::vec2(u, v)                // Offset to current frame
    );
}
```

### Sprite Batching (Multiple Sprites)

```cpp
// Batched rendering pattern - one sprite per draw call
// For better performance, consider using Renderer2D's batch API

std::vector<Sprite> sprites;
for (int i = 0; i < COUNT; i++) {
    auto s = new Sprite(Texture2D::LoadFromFile(...).get());
    s->SetSpritePosition(Vec3f(i * 100.0f, 100.0f, 0.0f));
    sprites.push_back(*s);
}

// Individual draw calls
for (auto& s : sprites) {
    s.Update(dt);
    s.Draw();
}

// Recommended alternative: use Renderer2D::Submit(SpritesBatch)
// which handles culling and batching internally
```

### UI Element Integration

```cpp
class Button : public Sprite {
public:
    void RenderUIButton(const Vec2f& screenPos, 
                        const std::string& hintText) {
        SetSpritePosition(Vec3f(screenPos.x, screenPos.y, 0.0f));
        
        // Hover hover effect: scale slightly
        if (IsMouseOver(mousePos)) {
            SetSpriteScale(glm::vec2(1.05f, 1.05f));
        } else {
            SetSpriteScale(glm::vec2(1.0f, 1.0f));
        }
        
        // Semi-transparent background
        SetSpriteAlpha(0.6f);
        
        Draw();  // Submits button quad
    }
};
```

---

## Implementation Details

### Private Member Variables

| Variable | Type | Purpose |
|----------|------|---------|
| `m_Texture2D` | `shared_ptr<Texture2D>` | Backing sprite texture |
| `m_SpriteVertexArray` | `shared_ptr<VertexArray>` | GPU mesh container |
| `m_SpriteVertexBuffer` | `shared_ptr<VertexBuffer>` | Vertex attribute stream |
| `m_Vertices` | `vector<float>` | CPU-side vertex pool |
| `m_Position` | `Vec3f` | World/screen position |
| `m_SpriteWidth`, `m_SpriteHeight` | `uint32_t` | Logical dimensions |
| `m_SpriteX`, `m_SpriteY` | `uint32_t` | Screen positioning |
| `m_Scale` | `glm::vec2` | Scale multiplier |
| `m_Rotation` | `float` | Rotation angle (radians) |
| `m_ShaderName` | `string` | Active shader identifier |
| `m_alpha` | `float_t` | Opacity value |
| `m_init` | `bool` | Lazy init flag |
| `m_VertexData` | `vector<Vec3f>` | Vertex positions |
| `m_TexCoord` | `vector<glm::vec2>` | Texture UV coordinates |

### `DrawInternal()` Low-Level API

Used by UI frameworks and custom rendering pipelines:

```cpp
void DrawInternal(const glm::vec2& rect,           // Size to render
                  const glm::vec2& texCoord,       // Total texel coverage
                  const glm::vec2& texCoordOffset) // Offset into texture atlas
```

This bypasses automatic UV calculation, allowing direct control over sprite slicing/clipping.

---

## Optimization Tips

1. **Reuse Instances**: Avoid deleting/recreating sprite objects; update properties instead
2. **Batch Similar Sprites**: Group by texture/shader before calling `Draw()`
3. **Cull Off-Screen**: Skip `Draw()` when sprite outside viewport
4. **Use Renderer2D**: For large numbers of sprites, prefer `Renderer2D::Submit(SpriteBatch&)`

---

## Comparison with Renderer2D

While `Sprite` is single-object immediate mode, consider these alternatives for bulk rendering:

| Use Case | Recommended Approach |
|----------|---------------------|
| Single sprite (debug, UI) | `Sprite::Draw()` |
| Many sprites with same texture | `Renderer2D::Submit(SpriteBatch&)` |
| Dynamic text/images | `Renderer2D::AddText()`, `AddImageBatch()` |
| Animated sprite sheets | Use `Animation2D` + `Renderer2D` |

---

*Sprite System Documentation - LongMarch Engine v1.0*
