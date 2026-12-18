# AimLab Trainer 2.0 · 室内靶场

面向 Android 横屏设备的独立离线游戏。版本号 2.0，内部版本 200。项目只在游戏场景里判断圆靶命中，不读取屏幕，不接管其他应用，也不连接在线游戏。所有模型和音效都由代码生成。

## 两个项目

| 目录 | 包名 | 作用 |
| --- | --- | --- |
| `UE5/AimLabUE` | `com.aimlab.trainer.ue5` | UE 5.8 C++ 工程，使用引擎的相机、实例化网格、灯光、HUD 和本地存档 |
| `AndroidPreview` | `com.aimlab.trainer.preview` | 独立的 Android 试玩包，C++ / OpenGL ES 3.0 渲染，直接使用同一套玩法、布局和几何数据 |

旧版 1.x 的包名为 `com.aimlab.trainer`。三个包可保留各自的应用数据，不共享布局和成绩。安装试玩版时不用卸载旧版。临时测试签名每次构建可能变化，持续覆盖更新需要同一个签名密钥。

UE 工程目前是待 Unreal Build Tool 编译验证的源代码。仓库托管的 Android 工作流只生成独立试玩 APK。两个渲染器的光照、字体、材质和性能可能不同。

## 开始玩

进入固定靶房间后，拖动左下摇杆移动，在空白处划动转向。右侧带橙色圆点的大按键负责发射，手指按住后仍可划动转向。右上圆环切换聚焦，右下上下箭头控制跳跃和蹲下。左侧双箭头快切装备，底部装备栏打开选择界面。

- M4 霜蓝与 AK 赤曜可按住连发，两者的节奏、能量容量和相机回弹不同。P9 星芒每次点按发射一次。采用虚构脉冲与镜头弹簧效果。
- 点右上角「模式」选择固定、移动、反应、混合四类圆靶。可选不限时、30 秒或 60 秒。反应靶每次只亮一个，亮起 1.65 秒后换位。
- 每次命中 100 分，靶心 150 分。连续命中从第二次起每次再加 5 分，单次加分上限为 50。不限时训练可在暂停后主动结算。计时挑战分别保存各模式和时长的最高分。
- 点「设置」调整画质、帧率上限、转向灵敏度、音效与实时帧率。上限有 30、45、60、90 和 120 帧，实际帧率受设备、温度和系统刷新率限制。
- 在「设置」中点「自定义触控布局」，先选布局，再拖动按键，或用左下的按键名称切换选中项。可以改大小、透明度和显示状态。工具栏挡住按钮时点「面板下移」。点「保存并返回」写入当前布局。切换布局前请先保存。暂停和设置入口保持固定，以便找回隐藏的游戏按键。
- 切后台会暂停训练。设置、布局与计时纪录保存在本机，未结束的局次不会跨进程恢复。

## UE 5.8 工程

`RangeCore.h` 处理移动、圆靶、镜头、回弹、能量、模式与计分。 `RangeScene.h` 构造木结构大厅、天窗、侧廊、计分牌、圆靶和三套第一人称装备。 `RangeUI.h` 统一布局编辑、触摸命中和界面绘制。

默认地图使用 `/Engine/Maps/Entry`。游戏模式负责创建出生点。角色启动时创建房间，用引擎基础网格和材质构建场景，不需要手工放置物件。编辑器可用鼠标模拟单指触摸，完整多指操作需在触屏设备上验证。

准备带 Android 平台支持的 UE 5.8 和对应工具链，可参考 [Epic Android 开发要求](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-development-requirements-for-unreal-engine?application_version=5.8)。在当前目录执行下列命令，路径请指向包含 Engine 子目录的安装根目录。

```powershell
python BuildAndroid.py --engine "D:\Epic Games\UE_5.8"
```

脚本会先编译编辑器模块，再运行 BuildCookRun 烘焙 Entry 地图并将 ARM64 开发版归档到 `Saved/AndroidBuild`。最后检查 APK 内的 `libUnreal.so`。仅运行 `python BuildAndroid.py --check` 只核对配置。

## 原生试玩与验证

从仓库根目录执行。Linux 试玩包构建使用 JDK 17、Android SDK 35、Build Tools 35 或更新版本、NDK r28 或更新版本，以及 Python 3 和 zip。确保 ANDROID_HOME 已设置。可用环境变量 LOFT_KEYSTORE 和 LOFT_STORE_PASS 指向受保护的本地测试签名，切勿将私钥或密码提交到仓库。

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -IUE5/AimLabUE/Source/AimLabUE Tests/RangeTests.cpp -o /tmp/loft-tests
/tmp/loft-tests
bash AndroidPreview/build.sh
```

输出位于 `AndroidPreview/out/AimLabTrainer-v2.0-Preview.apk`。安装包无需联网、录屏、辅助功能或悬浮窗权限。CI 的模拟器脚本只面向临时创建的 Android 虚拟设备。

在带有 Mesa、Pillow 与 Noto Sans CJK 的 Linux 环境上，可进行离屏渲染测试。输出包含九张 PPM 画面。

```bash
work=$(mktemp -d)
python3 Tests/MakeFont.py "$work/font.bin"
g++ -std=c++17 -O2 -IUE5/AimLabUE/Source/AimLabUE -IAndroidPreview Tests/RenderSmoke.cpp -l:libEGL.so.1 -l:libGLESv2.so.2 -o "$work/render"
(cd "$work" && ./render font.bin 1560)
```
