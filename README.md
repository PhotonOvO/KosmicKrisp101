# KosmicKrisp101

通过一系列由浅入深的 Sample 学习 KosmicKrisp 的资源管理、命令执行、Shader 编译和同步机制。

## Sample 学习路线

| 顺序 | Sample | 学习内容 | 状态 |
| --- | --- | --- | --- |
| 01 | Buffer Copy：[Vulkan](samples/buffer_copy/buffer_copy.cpp) / [Metal 4（metal-cpp）](samples/buffer_copy/buffer_copy_metal4.cpp) | Buffer 创建、GPU 拷贝与 CPU 结果校验，对照两种 API | Vulkan 已验证；Metal 4 待 Mac 验证 |
| 02 | Staging Buffer | 上传 Buffer、Device Local 内存与数据回读 | 计划中 |
| 03 | Compute Buffer Add | Compute Pipeline、Descriptor 与 Dispatch | 计划中 |
| 04 | Image Copy | Image 创建、布局转换与 Buffer / Image 拷贝 | 计划中 |
| 05 | Compute Texture Sampling | 纹理、Image View、Sampler 与采样结果校验 | 计划中 |
| 06 | Offscreen Triangle | 离屏 Render Target、Graphics Pipeline 与 Draw | 计划中 |
| 07 | Textured Triangle | 顶点与索引 Buffer、纹理绑定与光栅化 | 计划中 |
| 08 | Window and Present | Surface、Swapchain 与画面呈现 | 计划中 |
| 09 | Shader Translation | SPIR-V、NIR lowering 与生成的 MSL | 计划中 |
| 10 | Synchronization | 多次提交、Barrier、Fence 与 Semaphore | 计划中 |
| 11 | GPU Capture and Profiling | Metal GPU 捕获、执行路径与性能分析 | 计划中 |

后续 Sample 按学习进展逐步补充；计划顺序可随依赖和驱动能力调整。
