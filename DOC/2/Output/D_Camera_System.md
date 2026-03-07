# LongMarch Engine - Camera System Documentation

**Location**: `engine/source/engine/renderer/camera/*.h`  
**Files**: PerspectiveCamera.h (125 lines), OrthographicCamera.h (32 lines)  
**Includes**: Camera controllers - OrthographicCameraController.h, OrthographicCamera.h, PerspectiveCamera.h

---

## Table of Contents

1. [Overview](#overview)
2. [Perspective Camera](#perspective-camera)
3. [Orthographic Camera](#orthographic-camera)
4. [Coordinate Systems & Ray Casting](#coordinate-systems--ray-casting)
5. [Usage Examples](#usage-examples)

---

## Overview

The camera sub-system provides two projection modes: **Perspective** (realistic 3D view) and **Orthographic** (2D/top-down views). Both cameras compute View and Projection matrices required for rendering.

### Common Components

| Component | Purpose |
|-----------|---------|
| `View Matrix` | Transforms world coordinates to camera space |
| `Projection Matrix` | Maps 3D scene to normalized device coordinates |
| `ViewProjection` = Proj × View | Combined matrix for MVP pass |
| `ReverseZ` | Optimized depth buffer with better precision |

---

## Perspective Camera

Supports realistic 3D viewing with field-of-view control and first-person/look-at modes.

```cpp
enum class PerspectiveCameraType {
    FIRST_PERSON,   // FPS-style movement (mouse controls look, keyboard/wasd moves)
    LOOK_AT         // Third person or fixed camera looking at target
};
```

### Configuration Structure

```cpp
struct PerspectiveCameraSetting {
    float aspectRatioWbyH;      // Width / Height ratio
    float fovy_rad;             // Vertical FOV in radians (default: PI * 0.5 ≈ 90°)
    float nearZ;                // Near clipping plane (default: 0.1)
    float farZ;                 // Far clipping plane (default: 2000.0)
    Vec2u viewportOrigin;       // Top-left corner of render area
    Vec2u viewportSize;         // Width/Height in pixels (default: 1920x1080)
};
```

### Constructor Variants

```cpp
// Default constructor with default settings
PerspectiveCamera();

// Explicitly configured constructor
explicit PerspectiveCamera(
    float fovy_rad,           // e.g., 1.57f (≈90 deg π/2)
    float aspectRatioWbyH,    // e.g., 1.778f (16:9 monitor)
    float nearZ,              // 0.1f
    float farZ                // 2000.0f
);
```

### Core Methods

#### Projection Management

```cpp
void SetProjection(float fovy_rad, float aspectRatioWbyH, float nearZ, float farZ);
    // Change focal length, aspect, clipping planes

void RecalculateProjectionMatrix();
    // Rebuild projection matrix when parameters change

const Mat4& GetProjectionMatrix() const;
    // Access final perspective projection

const Mat4& GetReverseZProjectionMatrix() const;
    // Enable reverse-Z for improved depth precision

const Mat4 GetPrevViewProjectionMatrix() const;
    // Previous frame's view×proj (for motion blur, interpolation)
```

#### View (Position/Orientation) Control

```cpp
void SetWorldPosition(const Vec3f& pos);  // Camera eye position
const Vec3f& GetWorldPosition() const;    // Current position

void SetGlobalRotation(const Quaternion& rot);  // Orientation
const Quaternion& GetGlobalRotation() const;    // Current orientation quaternion

void SetLookAt(const Vec3f& eye, const Vec3f& at);
    // Convenience: set both position and rotation to look at target
```

#### Zoom Adjustment

```cpp
void SetZoom(float z);    // Effective distance scaling (min: 0.1)
float GetZoom() const;    // Current zoom factor
```

#### Frustum & Ray Casting

```cpp
const ViewFrustum GetViewFrustumInWorldSpace() const;
    // World-space bounding planes for culling

bool GenerateRayFromCursorSpace(
    const Vec2u& in_cursor_pos,  // Screen pixel coordinates
    bool clip_viewport,          // Restrict ray to active region only?
    bool invert_y,               // Y-axis direction convention
    Vec3f& out_ray_origin,       // Output: world space origin
    Vec3f& out_ray_dir          // Output: unit-length direction vector
) const;
// Trace mouse click into 3D ray for ray intersection / selection

bool CursorSpaceToWorldSpace(
    const Vec2u& in_cursor_pos,
    const Vec4f& in_plane,        // Plane equation (a,b,c,d)·X + d = 0
    bool clip_viewport,
    bool invert_y,
    Vec3f& out_world_pos
) const;
// Find exact 3D point where screen ray intersects given plane

bool WorldSpaceToCursorSpace(
    const Vec3f& in_world_pos,
    bool invert_y,
    Vec2u& out_cursor_pos
) const;
// Forward mapping: world → screen pixel (used for HUD placement, shadows)
```

#### View Matrix Queries

```cpp
const Mat4& GetViewMatrix() const;
const Mat4& GetPrevViewMatrix() const;
    
const Mat4 GetViewProjectionMatrix() const;           // Current frame
const Mat4 GetReverseZViewProjectionMatrix() const;   // With reverse-Z enabled
const Mat4 GetPrevViewProjectionMatrix() const;       // Previous frame (motion blur)

const ViewFrustum& GetViewFrustumInViewSpace() const; // Clipping planes in camera space
```

---

## Orthographic Camera

Parallel projection ideal for top-down, side-scrolling, or UI overlay rendering.

```cpp
class OrthographicCamera {
public:
    /**
     * @param left   Left edge of visible region
     * @param right  Right edge
     * @param bottom Bottom edge
     * @param top    Top edge
     */
    OrthographicCamera(float left, float right, float bottom, float top);

    void SetProjection(float left, float right, float bottom, float top);
    // Modify orthographic bounds without reconstruction
}
```

### Properties & Transformations

```cpp
const Vec3f& GetPosition() const;
void SetPosition(Vec3f& position);

float GetRotation() const;
void SetRotation(float rotation);
// Y-axis-only rotation (common in 2D/top-down views)

inline const Mat4 GetViewProjectionMatrix() const;
// Returns combined matrix: Projection × View
```

### Private Implementation Details

- `m_ProjectionMatrix`: Identity-based parallel projection (rectangular view volume)
- `m_ViewMatrix`: Translation + Y-rotation
- `m_Position`: Camera center in world space
- `m_Rotation`: Yaw angle in radians (counter-clockwise about Y axis)

---

## Coordinate Systems & Ray Casting

### Space Definitions

| Space | Description | Origin | Axes |
|-------|-------------|--------|------|
| **World** | Global coordinates | Scene origin (0,0,0) | X-right, Y-up, Z-forward/back |
| **Screen/Cursor** | Pixel coordinates | Top-left (or bottom-left if invert_y=true) | U→right, V→down/up |
| **Normalized Device** (-1 to 1 cube) | OpenGL clip space | Center of screen | X,y,z ∈ [−1,+1] |
| **View/Frustum** | Camera-centered space | Camera eye position | Front = -Z convention |

### View Port Configuration

```cpp
void SetViewPort(const Vec2u& origin, const Vec2u& size);
// Viewport origin: window space with NO title bar consideration
// Origin=(0,0) = window client-area top-left
// Size = (width, height) in pixels
```

### Ray-Based Interactions

**Use Case Pattern**: Mouse-driven interactions (selection, shooting, placement)

1. **Generate Ray**: Convert screen click to 3D ray
```cpp
Vec2i cursor(960, 540);  // Center screen
Vec3f rayOrigin, rayDir;
if (camera.GenerateRayFromCursorSpace(cursor, true, false, rayOrigin, rayDir)) {
    // rayOrigin = camera position, rayDir = forward vector
}
```

2. **Intersect with Plane**: Find hit point on arbitrary geometry
```cpp
Vec4f floorPlane(0.0f, 1.0f, 0.0f, 0.0f);  // y = 0 (horizontal ground)
Vec3f intersectPoint;
if (camera.CursorSpaceToWorldSpace(cursor, floorPlane, true, false, intersectPoint)) {
    // Place object at ground level under cursor
}
```

3. **Project World to UI**: Position label next to object
```cpp
Vec3f worldPos(model->GetPosition());
Vec2i uiPos;
if (camera.WorldSpaceToCursorSpace(worldPos, false, uiPos)) {
    DrawLabel(uiPos.x, uiPos.y, model->GetName());
}
```

---

## Usage Examples

### Basic Setup in Game Loop

```cpp
// Initialize perspective camera
PerspectiveCamera mainCam;
mainCam.SetWorldPosition(Vec3f(0.0f, 10.0f, 0.0f));  // High overhead shot
mainCam.SetLookAt(Vec3f(0.0f, 0.0f, 0.0f),            // Look at origin
                  Vec3f(0.1f, 20.0f, 0.0f));          // Target slightly above

// Render loop
while (running) {
    // Get matrices for shader uniform binding
    auto projection = mainCam.GetProjectionMatrix();
    auto viewProj = mainCam.GetViewProjectionMatrix();
    
    shader->SetMat4("u_Projection", projection);
    shader->SetMat4("u_ViewProjection", viewProj);
    
    // Submit draw calls
    renderer->DrawScene(worldMeshes);
}
```

### FPS Camera Movement

```cpp
class FPSController : public PerspectiveCamera {
public:
    void UpdateMovement(float dt, const Vec3f& keys) {
        // WASD + Q/E for vertical movement
        Vec3f moveDir(0.0f);
        
        if (keys.x > 0.1f) moveDir.z += 1.0f;     // Forward
        if (keys.x < -0.1f) moveDir.z -= 1.0f;   // Backward
        if (keys.y > 0.1f) moveDir.x -= 1.0f;    // Strafe left
        if (keys.y < -0.1f) moveDir.x += 1.0f;   // Strafe right
        if (keys.z > 0.1f) moveDir.y += 1.0f;    // Up
        if (keys.z < -0.1f) moveDir.y -= 1.0f;   // Down
        
        // Normalize and scale by speed
        moveDir = glm::normalize(moveDir) * SPEED * dt;
        
        // Apply translation while preserving rotation
        auto newPos = GetWorldPosition() + moveDir;
        SetWorldPosition(newPos);
    }
    
    void HandleMouseInput(double lx, double ly) {
        const float sensitivity = 0.1f;
        auto currentRot = GetGlobalRotation();
        
        // Yaw (left/right)
        currentRot = RotateY(currentRot, -lx * sensitivity);
        
        // Pitch (up/down) - clamp to avoid gimbal lock
        if (...clamp...) {
            currentRot = RotateX(currentRot, -ly * sensitivity);
        }
        
        SetGlobalRotation(currentRot);
    }
};

// Usage
FPSController playerCam;
player_cam.UpdateMovement(dt, inputKeys);
player_cam.HandleMouseInput(mouseDeltaX, mouseDeltaY);
```

### Top-Down Strategy Camera

```cpp
// Create orthographic camera for isometric-style view
OrthographicCamera isoCam(-50.0f, 50.0f, -28.0f, 28.0f);

void UpdateIsoCamera(float mouseX, float mouseY, float scroll) {
    // Translate based on pan commands
    Vec3f delta(mouseX * PAN_SPEED, mouseY * PAN_SPEED, 0.0f);
    isoCam.SetPosition(isoCam.GetPosition() + delta);
    
    // Scroll to adjust orthogonal width (zoom)
    float newLeft = -50.0f * scroll;
    float newRight = 50.0f * scroll;
    float newBottom = -28.0f * scroll;
    float newTop = 28.0f * scroll;
    
    isoCam.SetProjection(newLeft, newRight, newBottom, newTop);
}
```

### Camera State Caching (Motion Blur)

```cpp
class ShadowPassRenderer {
private:
    PerspectiveCamera cachedCamera;

public:
    void FrameLoop(PerspectiveCamera& realCam, float deltaTime) {
        // Store previous frame state before updating
        if (prevFrameValid) {
            cachedCamera = PerspectiveCamera(realCam);
        }
        
        // Real camera updates happen after render
        // Motion blur uses prevViewProj × inverse(currViewProj)
        mat4 prevVP = cachedCamera.GetPrevViewProjectionMatrix();
        mat4 currVP = realCam.GetViewProjectionMatrix();
        
        float motionVectorScale = ...calculate...;
        
        shader->SetMat4("u_PrevViewProj", prevVP);
        shader->SetScalar("u_MotionScale", motionVectorScale);
        
        // Render shadow passes
        RenderShadowMap(realCam, prevVP);
        
        // Cache current as previous for next frame
        prevFrameValid = true;
        cachedCamera = realCam;
    }
};
```

---

## Integration Notes

### ViewProjection Usage

All vertex shaders should transform vertices using:
```glsl
uniform mat4 u_ViewProjection;
vec4 clipPos = u_ViewProjection * vec4(vertexPosition, 1.0);
```

For deferred lighting and advanced effects, separate View and Projection matrices:
```glsl
uniform mat4 u_View;
uniform mat4 u_Projection;
mat3 normalMatrix = transpose(inverse(u_View[0..3]));  // For tangent-space normals

vec4 viewPos = u_View * vec4(position, 1.0);
vec4 projPos = u_Projection * viewPos;
```

### Reverse-Z Consideration

Enable reverse-Z when using high-depth ranges (>1 unit to >1000 units):
```cpp
// In application startup
rendererAPI->Reverse_Z(true);
// Or per-camera
camera.SetUseReversedZDepthBuffer(true);
```

Reverse-Z flips depth range so infinity maps near zero, improving floating-point precision for distant objects.

### Controller Classes

The code mentions `OrthographicCameraController` which bridges user input (keyboard/mouse) with camera property changes. See implementation in `platform/OpenGL/OpenGLContext.h` if externalizing interaction logic.

---

*Camera System Documentation - LongMarch Engine v1.0*
