# LongMarch Engine - Render Pass System Documentation

**Location**: `engine/source/engine/renderer/render-pass/RenderPass3D.h`  
**Line Count**: 58 lines

---

## Table of Contents

1. [Overview](#overview)
2. [Architecture Diagram](#architecture-diagram)
3. [RenderPass3D Base Class](#renderpass3d-base-class)
4. [Culling Parameters](#culling-parameters)
5. [Implementation Pattern](#implementation-pattern)
6. [Usage Examples](#usage-examples)

---

## Overview

The render pass subsystem implements the **abstract strategy pattern** for organizing rendering logic into distinct, reusable stages. Common render passes include:

- Shadow mapping (depth-only scene culling from light view)
- Deferred shading (G-buffer geometry pass + lighting/composite pass)
- Forward+ (forward opaque → additively blended translucent)
- Voxel GI / Ray Marching (compute shader pipeline)

Each pass manages its own framebuffer state, shader configuration, and culling parameters.

---

## Architecture Diagram

```mermaid
graph TB
    gameWorld[GameWorld Layer]
    
    subgraph "High-Level Renderer"
        R2D[Renderer2D]
        R3D[Renderer3D]
    end
    
    subgraph "Render Pass Strategy"
        SP[ShadowPass3D]
        GP[GeometryPass3D/GBuffer]
        LP[LightingPass]
        PP[PostProcessPass]
    end
    
    gameWorld --> R3D
    R3D --> SP
    R3D --> GP
    R3D --> LP
    R3D --> PP
    
    SP -->|uses| VB[ViewportManager]
    GP --> VB
    LP --> VB
    PP --> VB
```

### Pass Ordering Convention

Typical render loop execution order:

1. **Geometry Pass**: Render G-buffer (depth, normals, albedo, metal/rough, velocity)
2. **Shadow Pass**: Depth map pre-pass from each major light source
3. **Lighting Pass**: Compute indirect/direct contributions via deferred/composite shaders
4. **PostProcess Pass**: Bloom, tone-mapping, AA, UI overlay

---

## RenderPass3D Base Class

Abstract template method defining render pass lifecycle and culling hooks.

```cpp
class RenderPass3D : private BaseAtomicClassNC {
protected:
    // Culling parameter storage structures (see below)
    struct VFCParam m_vfcParam;              // ViewFrustum Clipping
    struct DistanceCParam m_distanceCParam;  // Radius-based culling

private:
    GameWorld* m_parentWorld{ nullptr };     // Owner world reference

public:
    /**
     * @brief Set parent game world this pass belongs to
     */
    inline void SetParentWorld(GameWorld* world);
    
    NONCOPYABLE(RenderPass3D);  // Prevent copying strategy objects
    RenderPass3D() = default;
    
    /**
     * @brief Initialize pass-specific resources (framebuffers, samplers, etc.)
     * Called once at pass activation.
     */
    virtual void Init() = 0;                           // Implementation required
    
    /**
     * @brief Begin render step (bind FBO, configure state)
     */
    virtual void BeginRenderPass() = 0;                // Implementation required
    
    /**
     * @brief Finalize render step (restore default FB, reset dirty state)
     */
    virtual void EndRenderPass() = 0;                  // Implementation required

protected:
    /**
     * @brief Update shader uniform bindings for current pass context
     */
    virtual void UpdateShader();                       // Default: does nothing
    
    /**
     * @brief Execute render submission (draw calls within this pass)
     */
    virtual void Render();                             // Default: does nothing

    // --- Culling Methods (overridable optimization hooks) ---
    virtual void SetVFCullingParam(bool enable, const ViewFrustum& VS, 
                                   const Mat4& W2V);   // Configure frustum
    virtual void SetDistanceCullingParam(bool enable, const Vec3f& center, 
                                         float nearZ, float farZ);  // Configure sphere bounds
    virtual bool ViewFustrumCullingTest(...);          // Frustum vs AABB test
    virtual bool DistanceCullingTest(...);             // Sphere distance check
};
```

### Noncopyable Pattern

Prevents accidental deep copies of complex render pass objects which may hold GPU handles or expensive resource references.

### Inherit From Base Atomic Class

`BaseAtomicClassNC` provides thread-safe lock guards necessary when multiple worker threads submit render commands to shared framebuffers.

---

## Culling Parameters

### ViewFrustum Clipping (VFC)

Optimize draw lists by excluding entities outside visible region.

```cpp
struct VFCParam {
    bool enableVFCulling{ false };           // Toggle on/off
    ViewFrustum VFinViewSpace;               // Frustum planes in camera space
    Mat4 WorldSpaceToViewSpace;              // Transform matrix W→V
};
```

#### Usage Logic

```cpp
// In derived ShadowPass3D class
void ShadowPass3D::Setup(const LightInfo& light, const std::vector<Entity>& candidates) {
    SetVFCullingParam(true, light.frustumInWorld, light.viewMatrix.inverse());
    
    // Iterate only visible entities
    for (auto& entity : candidates) {
        auto boundingSphere = entity->GetBoundingSphere();
        
        if (ViewFustrumCullingTest(boundingSphere)) {
            SubmitEntityForShadowRendering(entity);
        }
    }
}
```

### Distance-Based Culling

Radius-based early-out for very distant geometry or particle systems:

```cpp
struct DistanceCParam {
    bool enableDistanceCulling{ false };
    Vec3f center;       // Camera/entity position
    float Near;         // Minimum radius (near clipping)
    float Far;          // Maximum radius (far clipping)
};
```

#### Optimization Hook Example

```cpp
bool PlayerShadowPass::DistanceCullingTest(const std::shared_ptr<Shape>& meshBounds) {
    float distance = glm::length(cameraPos - meshBounds.center);
    
    if (distance < m_distanceCParam.Near || distance > m_distanceCParam.Far) {
        return false;  // Too close/too far to render
    }
    return true;
}
```

---

## Implementation Pattern

### Concrete Render Pass Example: Shadow Mapping

```cpp
class ShadowPass3D : public RenderPass3D {
public:
    void Init() override {
        // Create depth buffer for shadow map
        shadowMapFB = FrameBuffer::Create(2048, 2048, FrameBuffer::FLOAT32_R);
        depthShader = Shader::Create("shaders/shadow_depth.vert", "shaders/shadow_depth.frag");
    }
    
    void BeginRenderPass() override {
        shadowMapFB->AttachToFrameBuffer();
        RenderCommand::ClearDepthOnly();
        RenderCommand::BindDefaultFrameBuffer();  // Override with shadow FBO
        
        GPU_NAMED_SCOPE(shadow_draw)
        DrawAllVisibleEntities();
    }
    
    void EndRenderPass() override {
        RenderCommand::BindDefaultFrameBuffer();  // Restore main window target
        
        // Generate mipmaps if cascade shadow maps enabled
        shadowMapFB->GenerateMipMapLevel();
    }
    
private:
    void DrawAllVisibleEntities() {
        SetVFCullingParam(true, lightFrustum, lightViewMatrix);
        
        for (const auto& entity : GetVisibleEntities()) {
            if (!entity.GetMesh()->material->emissive) {  // Skip self-luminous
                entity.meshData->Draw();
            }
        }
    }
    
    std::shared_ptr<FrameBuffer> shadowMapFB;
    std::shared_ptr<Shader> depthShader;
};
```

---

## Multiple Render Pass Integration

### High-Level Renderer Orchestrating Passes

```cpp
class DeferredRenderer3D : public RenderPass3D {
private:
    std::unique_ptr<ShadowPass3D> shadowPass;      // Sub-pass strategy
    std::unique_ptr<GeometryPass3D> gBufferPass;
    std::unique_ptr<LightingPass3D> lightingPass;
    std::unique_ptr<PostProcessPass> postPass;
    
    GBuffer gBufferResource;                       // Shared framebuffer asset
    
public:
    void BeginScene(Camera& cam) override {
        // Phase 1: Prepare shadow maps
        shadowPass->BeginRenderPass();
        shadowPass->Execute(lightSources);
        shadowPass->EndRenderPass();
        
        // Phase 2: Geometry g-buffer pass
        gBufferPass->Init();
        gBufferPass->BeginRenderPass(gBufferResource);
        gBufferPass->RenderOpaque(scene.opaqueMeshes);
        gBufferPass->RenderTransparent(scene.transparentMeshes);
        gBufferPass->EndRenderPass();
        
        // Phase 3: Lighting/composite
        lightingPass->Activate(gBufferResource, lightSources, camera);
        RenderCommand::Blend(false);
        RenderCommand::PolyModeFill();
        lightingPass->Render();    // Screen-aligned quad + PBR evaluation
        
        // Phase 4: Post-processing chain
        postPass->Run(gBufferResource, colorOutputFB);
    }
};
```

### Pipeline State Management Per-Pass

Each render pass internally controls render state transitions:

| Operation | State Changes Required |
|-----------|----------------------|
| Shadow Pass | Depth-only, no blending, poly-fill |
| Geometry Pass (Deferred) | Enable depth write/read, disable blending |
| Lighting Pass | Disable depth-write, read texture attachments |
| Transparent Overlay | Blend enabled, depth-test disabled, Z-order sorted submits |

---

## Culling Strategies Detail

### Hierarchical Frustum + Distance Culling

Combines both methods for optimal performance:

```cpp
bool OptimizedCullingTest(const AABB& bounds, const std::vector<Sphere>& lights) {
    // Quick reject: screen-space extent too small?
    if (bounds.size.x < thresholdPixels && ...) {
        return false;
    }
    
    // Check against view frustum
    if (m_vfcParam.enableVFCulling && !m_vfcParam.VFinViewSpace.Contains(bounds)) {
        return false;
    }
    
    // Check against light influence radii (for shadow pass specifically)
    for (const auto& light : lights) {
        if (DistanceCullingTest(bounds, light.position, light.radius)) {
            return true;  // Must render for this light's contribution
        }
    }
    
    return false;  // Invisible under all conditions
}
```

---

## Summary

### Key Responsibilities

| Responsibility | Description |
|---------------|-------------|
| Resource Management | Creation/ownership of framebuffers, textures used exclusively by this pass |
| State Isolation | Each pass sets up viewport, clear ops, blend mode appropriately |
| Entity Filtering | Frustum/distance culling reduces overdraw significantly |
| Shader Lifecycle | Bind/unbind pass-specific shaders (shadow depth, PBR lighting, bloom, etc.) |

### Extensibility Best Practices

1. Always derive from `RenderPass3D` rather than implement standalone drawing functions
2. Use `VFCParam`/`DistanceCParam` to avoid unnecessary draw work
3. Minimize state changes between passes (batch similar operations where possible)
4. Leverage `NONCOPYABLE` to prevent accidental handle duplication bugs

---

*Render Pass System Documentation - LongMarch Engine v1.0*
