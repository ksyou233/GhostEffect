# GhostEffect

OpenGL demo that renders a model with a ghost shader alongside an opaque comparison. Includes ImGui controls for parameters and support for Chinese UI fonts.

How to build:

```powershell
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

Run:

```powershell
./build/Release/GhostEffect.exe
```
# GhostEffect

基于 OpenGL Shader 的幽灵任务特效示例工程。使用 C++、GLFW、GLAD、tinygltf 加载 `assets/33.glb` 模型，着色器实现半透明与边缘发光（Rim Lighting）效果，并集成 ImGui 实时调参。

构建示例：

```bash
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

运行可执行文件后将打开窗口并显示模型（如果 `assets/33.glb` 可用），右侧 ImGui 面板可调节 `Alpha`、`Rim Power` 等参数。
