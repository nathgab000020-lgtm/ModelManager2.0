# Picker Integration Guide

The `Picker` class provides both Raycast (CPU) and Color-ID (GPU) based selection methods.

## How to use Picker

### 1. Raycast Selection
For single-click selection, use `PickAtScreen`. It is efficient and doesn't require extra render passes.
```cpp
HitInfo hit;
if (Picker::PickAtScreen(mouseX, mouseY, width, height, view, projection, model, hit)) {
    // Select hit.meshIndex
}
```

### 2. Marquee Selection
For multi-selection with a rectangle, use `PickRect`. This currently implements a simplified screen-space center check.
```cpp
auto hits = Picker::PickRect(x0, y0, x1, y1, width, height, view, projection, model);
for (auto& h : hits) {
    // Select h.meshIndex
}
```

### 3. GPU Color-ID Picking (Optional Fallback)
For complex meshes where ray-triangle intersection is slow, use `PickColorID`. It renders the scene to an offscreen buffer where each mesh has a unique color.
```cpp
Picker picker;
unsigned int id = picker.PickColorID(mouseX, mouseY, width, height, view, projection, model);
if (id != 0xFFFFFFFF) {
    // Select id
}
```

## Integration into Render Loop
1. Add `Picker` instance to your `AppState`.
2. Update `GLFW` input callbacks to handle mouse clicks and drags.
3. In the main loop, highlight selected meshes by drawing them with a different tint or outline.
