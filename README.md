# AimLab Trainer Android

独立的离线靶场训练模拟器。只在应用内部生成虚拟目标，不读取屏幕、不控制其他应用、不连接 VALORANT 或任何线上游戏。

## 构建

需要 JDK 17、Gradle 8.11.1、Android SDK Platform 35。执行：

```bash
gradle assembleDebug
```

APK 输出：`app/build/outputs/apk/debug/app-debug.apk`

## GitHub Actions

推送到 `main` 后，Actions 会自动构建 APK。也可以在 Actions 页面手动运行 `Build AimLab APK`。完成后从该次运行的 Artifacts 下载 `AimLabTrainer-debug-v1.1`。

本项目使用独立仓库，与 SparkAuto 完全分开。


## Build trigger
The APK build workflow is enabled for pushes to `main`.
