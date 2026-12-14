# Velo

Velo is a GPU-native UI and document runtime: a retained, uGUI-inspired scene tree with a programmable Slang shader pipeline and a hybrid declarative/C++ authoring model.

## Status

M4: SDL3 window, slang-rhi clear/present loop, retained component tree with anchor layout, an SDF rounded-rect and text renderer driven by Slang, per-element Slang materials, a document compiler with hot reload, and pointer input with hit testing, `Button`/`Pulse` components, and runtime spawn/clear.

## Build

Prerequisites: Visual Studio 2026 C++ tools, CMake 3.25+, Ninja, and network access during the first configure (dependencies are fetched).

From a Visual Studio developer shell:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Run:

```powershell
.\build\velo.exe --backend=d3d12
.\build\velo.exe --backend=vulkan
```

Other options: `--validation`, `--width=N`, `--height=N`, `--frames=N`, `--font=path/to/font.ttf`, `--ui=path/to/ui.vui`, `--help`.

Run the CPU-side UI tests with `ctest` (use the CMake-bundled `ctest.exe` if it is not on PATH):

```powershell
ctest --test-dir build --output-on-failure
```

## UI documents

UI is described in `.vui` files:

```xml
<Canvas>
  <Panel anchor="stretch" margin="24" color="#12141a" radius="28">
    <Text anchor="top-stretch" height="72" font-size="22">Hello, Velo</Text>
    <Shader material="gradient" colorTop="#2e5a85" colorBottom="#14171f" />
  </Panel>
</Canvas>
```

Built-in elements are `Canvas`, `Node`, `Panel`, `Text`, and `Button`. `Shader` and `Pulse` are components attached to their parent. Layout attributes include `anchor`, `margin`, `size`, `width`, `height`, `position`, `offset`, `pivot`, `visible`, `hit-testable`, and `name`. Shader attributes become typed material parameters (scalars, 2–4 component vectors, or `#rrggbb[aa]` colors).

Pointer input is hit-tested against the retained tree in reverse draw order and dispatched to components. Named nodes can be looked up from C++ with `Node::findByName` to attach behavior; the demo wires `spawn-button` and `clear-button` to runtime tree mutation.

The app watches the active document and reloads it when the file changes. Unknown elements or bad attributes are reported as errors without discarding the last good scene. Custom elements and components are registered through `doc::Compiler::registerElement` and `registerComponent`.

## Pinned dependencies

- SDL3 `release-3.4.22`
- slang-rhi commit `3cee449353151df9b8c914922dc1713ad69bda6b`
- Slang is fetched by slang-rhi (`2026.24` at this revision)
- FreeType `VER-2-15-0`
- HarfBuzz `15.2.0`
- Roboto variable font (SIL Open Font License) in `assets/fonts`

slang-rhi is an implementation detail behind `velo::gpu`; it can be replaced without touching the app or UI layers.

## Direction

- Retained uGUI-like tree with anchors and runtime spawn/despawn
- Custom shader components and arbitrary passes, not a fixed effect enum
- SDF text pipeline inspired by Unity's TextMeshPro
- 2D-first layout with a 3D-capable transform model
- Hybrid authoring: declarative document plus the full C++ runtime API
