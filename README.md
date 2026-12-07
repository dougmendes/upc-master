<p align="center">
  <img src="canary.png" width="200" alt="Canary Engine logo">
</p>

# Canary Engine

A small DirectX 12 engine developed for the Game Engines course of the UPC master's degree.
This first version (Assignment 1) is a 3D quad and texture viewer.

GitHub: https://github.com/dougmendes/upc-master

## Author

- Douglas Mendes ([dougmendes](https://github.com/dougmendes))

## How to use

Run `CanaryEngine.exe`. The texture `Assets/texture.jpg` is loaded at start and shown on a quad
at the origin of the world, together with a grid on the XZ plane and the world axis.

### Camera controls

| Input | Action |
|---|---|
| Hold **Right mouse button** + move mouse | Free look |
| Hold **Right mouse button** + **W / A / S / D** | FPS-like movement |
| **Mouse wheel** | Zoom in / out |
| **Alt + Left mouse button** + move mouse | Orbit around the object (the last focused target) |
| **F** | Focus the camera on the geometry |
| Hold **Shift** | Double movement and zoom speed |

Camera input is ignored while the mouse or keyboard is being used by an ImGui window.

### Scene window (ImGui)

- **FPS**: frames per second and average frame time in milliseconds.
- **Show grid / Show axis**: toggle the debug grid and the world axis.
- **Texture sampler**: switch between *Wrap + Bilinear*, *Clamp + Bilinear*, *Wrap + Point*
  and *Clamp + Point*. The quad UVs go slightly beyond [0, 1] so the difference between
  wrap and clamp is visible at the borders.

## Additional functionality

- **Depth buffer**: the grid and the axis are depth tested against the quad; the parts of the
  axis hidden behind the quad are drawn dashed.
- **Texture loading**: accepts `.dds`, `.tga` and any WIC format (`.png`, `.jpg`, `.bmp`...).
  If the file has a single mip level, the full mip chain is generated with DirectXTex.
- **Focus** frames the bounding sphere of the geometry using the camera field of view,
  so the object always fits on screen.
- **Zoom** never goes past the orbit pivot, so the camera cannot cross the object.
- **Resizing** the window recreates the back buffers and the depth buffer, and the projection
  uses the current aspect ratio, so the image never deforms.

## Notes for the teachers

### Architecture

The engine is built from modules. `Application` owns every module, calls
`init / update / preRender / render / postRender` on all of them in creation order, and
calls `cleanUp` and deletes them in reverse order.

![alt text](diagram.png)

### Design decisions

- **Single frame owner**: `D3D12Module::preRender` opens the frame (fence wait, reset,
  barrier, clear) and `D3D12Module::postRender` closes it (barrier, execute, present, signal).
  The other modules only record commands in `render`.
- **Ownership**: raw pointers are non-owning (borrowed through `app->getX()`); ownership is
  always expressed with `ComPtr` or `std::unique_ptr`.
- **Resource release**: modules whose GPU objects are used every frame have no `cleanUp`.
  Their `ComPtr` members are released in the destructor, after `D3D12Module::cleanUp` has
  flushed the GPU.
- **Uploads**: `ModuleResources` has its own command list and waits for the GPU after each
  upload. This is only done at load time, never per frame.
- **Shader-visible heaps**: one CBV/SRV/UAV heap (shared with ImGui) and one sampler heap
  with the four sampler combinations, selected at draw time through a descriptor table.

### Source layout

| Folder | Content |
|---|---|
| `Core/` | Entry point, `Application`, `Module` interface |
| `Platform/` | Input |
| `Render/` | D3D12 device and frame, resources, descriptor heaps, samplers, debug draw |
| `Scene/` | Scene and camera |
| `Editor/` | ImGui editor |
| `Shaders/` | HLSL shaders (compiled to `.cso` with Shader Model 6.0) |
| `3rdParty/` | External libraries |

### Building

Open `Source/Engine.sln` with Visual Studio 2022 and build the `x64` configuration.
DirectXTex is built automatically as a project dependency.

## Third-party libraries

| Library | license |
|---|---|
| [DirectXTex](https://github.com/microsoft/DirectXTex) | MIT |
| [DirectXTK](https://github.com/microsoft/DirectXTK) (Keyboard, Mouse, GamePad, SimpleMath) | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) | MIT |
| [debug-draw](https://github.com/glampert/debug-draw) | Public domain |
| [WinPixEventRuntime](https://devblogs.microsoft.com/pix/winpixeventruntime/) | See `licenses/` |

The full license texts are in the `licenses` folder.