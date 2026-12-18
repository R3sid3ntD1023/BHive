# BHive

## About
A game engine created for educational purposes to learn how game frameworks and engines work on the backend. Created with C++ and OpenGL for graphics, it's one of my personal projects that I enjoyed working on and put most of time into.

<li>Worlds, Components, Game Objects</li>
<li>Physics simulations (PhysX)</li>
<li>Sprites, Flipbooks, Sprite Sheets</li>
<li>3D meshes and Animations</li>
<li>Level Editor</li>
<li>Realtime Content Browser</li>
<li>Editors for Assets</li>
<li>Project Management</li>
<li>CMake</li>
<li>Vulkan for Shaders</li>

## Editor icons

Register editor icons in `EditorLayer::OnAttach` using `ThumbnailCache::RegisterIcon`.
Asset types use their own registered icon or the nearest registered base-type icon;
unregistered types use the generic file icon.

## Screenshots
<details>
<summary>Screenshots</summary>

![level_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/level_editor.png?raw=true)
![project_window](https://github.com/R3sid3ntD1023/BHive/blob/main/images/project_selector.png?raw=true)
![asset_window](https://github.com/R3sid3ntD1023/BHive/blob/main/images/AssetWindow.png?raw=true)

### Components
![components](https://github.com/R3sid3ntD1023/BHive/blob/main/images/Components.png?raw=true)
![box_component](https://github.com/R3sid3ntD1023/BHive/blob/main/images/BoxComponent.png?raw=true)
![sphere_component](https://github.com/R3sid3ntD1023/BHive/blob/main/images/SphereComponent.png?raw=true)
![capsule_component](https://github.com/R3sid3ntD1023/BHive/blob/main/images/CapsuleComponent.png?raw=true)
![sprite_component](https://github.com/R3sid3ntD1023/BHive/blob/main/images/SpriteComponent.png?raw=true)
![text_component](https://github.com/R3sid3ntD1023/BHive/blob/main/images/TextComponent.png?raw=true)

### Editors
![flipbook_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/FlipbookEditor.png?raw=true)
![sprite_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/SpriteEditor.png?raw=true)
![sprite_sheet_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/SpriteSheetEditor.png?raw=true)
![input_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/InputEditor.png?raw=true)
![texture_editor](https://github.com/R3sid3ntD1023/BHive/blob/main/images/TextureEditor.png?raw=true)

### Example Scene
![example](https://github.com/R3sid3ntD1023/BHive/blob/main/images/TestWorld.png?raw=true)


</details>

## Third Party

- [GLFW](https://github.com/glfw/glfw)
- Glad
- [EnTT](https://github.com/skypjack/entt)
- [msdfgen](https://github.com/Chlumsky/msdfgen)
- [msdf-atlas-gen](https://github.com/Chlumsky/msdf-atlas-gen)
- [Openal-Soft](https://github.com/kcat/openal-soft)
- [Rttr](https://github.com/rttrorg/rttr)
- [Physx](https://github.com/NVIDIA-Omniverse/PhysX)
- [ImGui](https://github.com/ocornut/imgui/)
- [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo/)
