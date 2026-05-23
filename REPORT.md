# 幽灵任务特效 Shader 项目报告

## 摘要
本项目实现了一个用于演示“幽灵任务（Ghost）”视觉特效的 OpenGL 演示程序。场景采用左右对比渲染：左视图为标准不透明材质，右视图为幽灵特效（半透明、边缘发光与顶点脉动）。项目包含 glTF 模型加载、GLSL 着色器实现、ImGui 运行时参数调节与中文显示支持，并打包为可构建的 CMake 工程。

## 目标与需求
- 实现基于 OpenGL 的幽灵特效 shader（半透明 + rim lighting + 顶点脉动）。
- 提供左右对比渲染窗口（左：原样、不透明；右：幽灵效果）。
- 集成 ImGui，实现实时调参（例如透明度、边缘强度、脉动速度）。
- 支持中文 UI（优先从 `assets/fonts` 加载字体）。
- 能加载 `assets/33.glb`（glTF/glb）模型并正确处理 indices、interleaved buffers 与纹理 sRGB 上传。

## 开发环境
- 操作系统：Windows
- 语言与标准：C++17
- 构建：CMake（FetchContent 管理依赖）
- 依赖库：GLFW, GLAD, GLM, tinygltf, ImGui
- 仓库：https://github.com/ksyou233/GhostEffect

## 项目结构（重要文件）
- `src/main.cpp`: 程序入口、GLFW/GLAD/ImGui 初始化、渲染循环、ImGui 面板逻辑。
- `src/model.cpp` / `src/model.h`: 基于 `tinygltf` 的模型加载器（支持 indices、byteStride、sRGB 纹理上传、VAO/VBO/EBO）。
- `src/shader.cpp` / `src/shader.h`: 着色器编译、链接与 uniform 辅助函数。
- `shaders/standard.vert|.frag`: 标准对比渲染 shader。
- `shaders/ghost.vert|.frag`: 幽灵特效 shader（实现透明、rim、pulse）。
- `assets/33.glb`: 示例模型（已包含）。
- `assets/fonts/msyh.ttc`: 中文字体备用（用于 ImGui）。

（在代码中有关文件位置请参见仓库根目录。）

## 并行渲染与变换
两个实例共用同一模型数据：左侧使用标准 shader，右侧使用幽灵 shader。模型绕自身重心旋转的变换形式为 T(c) * R * T(-c)，其中 c 为模型质心。

## 幽灵特效实现要点
1. 半透明控制：片段着色器中使用 uniform `uAlpha` 与顶点/脉动因子 `pulse` 相乘控制最终透明度。渲染时启用 `GL_BLEND`，使用 `glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA)` 以获得较合理的颜色合成。
2. 边缘发光（Rim Lighting）：在片段着色器中通过视角相关的 rim 计算实现：rim = pow(1.0 - max(dot(normal, viewDir), 0.0), rimPower) * rimIntensity。rim 与 baseColor 做加法或叠加以实现明亮边缘。
3. 顶点脉动（Vertex Pulse）：在顶点着色器中用顶点法线方向与 time 作偏移（或通过顶点位移比例乘以 sin(time*freq+phase)）来实现模型轻微膨胀/收缩的视觉效果，同时把脉动系数传给片段着色器影响透明度。
4. 纹理支持：若模型含 baseColor 纹理（sRGB），在上传时使用 sRGB 内部格式（例如 `GL_SRGB8_ALPHA8`），以保证颜色空间正确。

## ImGui 功能
- 可调参数：`UseTexture`（是否采样纹理）、`uAlpha`（整体透明度），`rimIntensity`/`rimPower`，`pulseSpeed`/`pulseAmplitude`，`autoRotate` 等。
- 中文显示：程序优先从 `assets/fonts/` 加载字体（例如 `msyh.ttc`）；若不可用则回退系统字体。

## 构建与运行（快速）
1. 创建构建目录并配置：
```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
2. 运行：
```powershell
.\build\Release\GhostEffect.exe
```
程序会在启动时在控制台打印模型加载信息与 ImGui 字体加载信息，例如："正在加载模型：assets/33.glb"、"已加载 ImGui 字体：assets/fonts/msyh.ttc"。

## 已知问题与解决
- SSH 连接被本地网络/防火墙拦截：项目推送已改为 HTTPS remote，可通过 `gh` 或 PAT 配置完成远程操作。
- tinygltf 使用要求：在单一翻译单元中定义 `TINYGLTF_IMPLEMENTATION` 与 stb 图像库宏，避免链接错误；已在 `src/model.cpp` 中处理。
- 纹理颜色偏差：若未使用 sRGB 内部格式上传，会出现色彩偏差，已修正为 sRGB 上传。
- Model 资源释放：`Model` 类析构中资源释放（纹理/缓冲）尚需完善（未来工作）。

## 结果展示
运行时可在窗口中实时比较左右视图：左为原样不透明材质（standard），右为幽灵特效（ghost）。ImGui 面板可实时调整参数并观察效果变化。项目已生成并可在 GitHub 仓库查看源代码： https://github.com/ksyou233/GhostEffect

## 未来工作
- 可选后处理：为幽灵发光实现 FBO 高斯模糊（bloom）以增强边缘光晕（之前实验性实现已回退，后续可优化）。
- 在 `Model` 析构中添加显式释放（glDeleteBuffers / glDeleteTextures）。
- 增加更多交互：导出参数配置、截屏、对比渲染不同光照条件等。

## 致谢
参考并使用了下列开源项目/库：GLFW, GLAD, GLM, tinygltf, ImGui。项目遵循其各自许可协议。

---
如需我把报告进一步润色为英文、或把关键代码片段插入报告（并在仓库中添加截图），我可以继续完成这些任务并提交变更。
