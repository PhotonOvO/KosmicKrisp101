# 本地验证记录

日期：2026-12-02

- Windows，MSVC 19.38，Visual Studio 2022，Vulkan SDK 1.4.335.0，Debug 构建成功。
- NVIDIA GeForce RTX 5060 Ti，NVIDIA 驱动 616.92。
- buffer_copy：4096 bytes / 1024 uint32，逐元素校验通过，退出码 0。
- 开启 VK_LAYER_KHRONOS_validation 和 VK_LAYER_VALIDATE_SYNC=1 后通过，未观察到验证层诊断。
- --list / --help 正常；未知 Sample、缺少 Sample 参数返回 1。
- 当前 Windows 上指定 --require-kosmickrisp 返回 1，正确拒绝 NVIDIA 驱动。
- C++ 审查已检查同步、资源生命周期、异常清理；直接头文件依赖问题已修复。

尚未在 macOS 上构建，也未在 KosmicKrisp 上运行或观察 Metal GPU 执行。
Windows 的通过结果只验证通用 Vulkan 路径，不能代替上述检查。

复现同步验证（PowerShell）：

```powershell
$env:VK_LAYER_VALIDATE_SYNC = '1'
.\build\Debug\kk101.exe --sample buffer_copy --validation
Remove-Item Env:\VK_LAYER_VALIDATE_SYNC
```
