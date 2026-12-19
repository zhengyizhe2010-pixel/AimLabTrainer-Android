# AimLab Trainer 2.60 · 松湾小镇

面向 Android 横屏设备的独立离线游戏。版本号 2.60，内部版本 260。三个原创场景共用同一套触控设置，所有计分和命中判定只在本游戏里进行。音效来源见[声音说明](../../AUDIO.md)。

### 2.60 的移动和视角

左摇杆向前推至外圈会疾跑。普通点按「蹲 / 滑」立即蹲下，再点可站起。连续两次按下间隔不超过 320 毫秒时，角色顺着摇杆方向滑铲，静止时顺着朝向滑铲。滑铲持续约 0.76 秒，遇到正面障碍会提前结束，也可以跳跃打断。原来的自定义蹲键位置、大小与透明度都会保留。

人机会随转弯幅度调整速度，落地时屈膝，抬头与肩腰扭转分开计算。均衡和高画质的室外场景使用动态角色阴影。弹印按表面材质和命中角度生成不同的崩边、缺口和裂纹。

### 松湾小镇

点「模式」选择「松湾小镇」，再点「开始新一轮」。24 个独立的训练人机会在街巷和草地上自主奔跑、转向、跳跃，不会向玩家开火。小地图标出玩家朝向、房屋、树木、围墙和人机位置。每个人机有 100 HP，归零后在另一处空地恢复满血。每次命中按实际扣血计分，击倒额外加 100 分。巡游、疾跑、跳跃和混合四种模式各有独立的限时纪录。

点下方装备栏可查看七种装备的游戏数值，数值分为头部、胸部、腹部、手臂、腿部和三个圆靶环区。S5 流星为连发，R8 远山为单发。B3 暮鸦为 24 发三连发，L6 霜原为 45 发连发。训练人机的碰撞范围跟随当前动作。顶部显示最近一次的实际扣血及剩余血量，命中处显示短暂的数字和斜线提示。圆靶仍按靶心、连中规则计分，伤害数字供比较。


## 两个项目

| 目录 | 包名 | 作用 |
| --- | --- | --- |
| `UE5/AimLabUE` | `com.aimlab.trainer.ue5` | UE 5.8 C++ 工程，使用引擎的相机、实例化网格、灯光、HUD 和本地存档 |
| `AndroidPreview` | `com.aimlab.trainer.studio` | 独立的 Android 试玩包，C++ / OpenGL ES 3.0 渲染，直接使用同一套玩法、布局和几何数据 |

1.x 的包名为 `com.aimlab.trainer`，2.0 试玩版为 `com.aimlab.trainer.preview`，2.1 测试包为 `com.aimlab.trainer.courtyard`，2.2 为 `com.aimlab.trainer.courtyardfx`，2.3 为 `com.aimlab.trainer.vista`。2.37 为 `com.aimlab.trainer.flight`。2.60 沿用 2.40 和 2.50 的包名和存档，能读取旧布局、外观和两张原有地图的限时成绩。CI 默认使用临时测试签名，每次构建都会变更。覆盖安装要求包名、签名一致且版本号合适。

UE 工程目前是待 Unreal Build Tool 编译验证的源代码。仓库托管的 Android 工作流只生成独立试玩 APK。两个渲染器的光照、字体、材质和性能可能不同。

## 开始玩

默认使用角色正后方、头顶上方的第三人称镜头。右上方的 TPP 或 FPP 切换视角。开镜时过渡到第一人称，收镜后恢复选择的视角。点「角色」进入展示，横向拖动环绕，纵向拖动俯仰，左下角可切换全身和近景。左侧提供夜巡、沙隼、霜雪、赤焰、青藤和紫电六套外观。各套使用独立的头饰、服装配色与背号，当前外观会保存在本机。

点左侧「飞行」进入自由视角，训练时间暂停，松湾小镇的 24 个人机仍会继续移动、跳跃和重生。用左摇杆沿镜头方向移动，拖动空白处转向，按住「上升」或「下降」改变高度。速度有 1X、3X 和 8X 三档。可以穿过围墙或飞出地图。点「俯瞰」回到庭院上空，点「隐藏」后轻触恢复，点「返回角色」恢复训练。地图外只有有限的远景。

进入庭院后，拖动左下摇杆移动，在空白处划动转向。右侧带橙色圆点的大按键负责发射，手指按住后仍可划动转向。左侧小发射键可以与右手转向配合使用。右上圆环切换开镜，右下上箭头控制跳跃，旁边是蹲下和滑铲共用键。左侧双箭头快切装备，底部装备栏打开选择界面。

- M4 夜巡与 AK 胡桃可按住连发。AK 持续连发时镜头会逐步上抬，向下拖动可抵消上抬。P9 玄铁每次点按发射一次。移动和跳跃会增加虚拟散布，准星随之张开。停稳时恢复中心判定，镜头有短暂回弹。所有参数仅用于游戏手感。
- 原生版会显示短促的枪口火光、金属反光、翻转的弹壳和逐渐散开的烟雾。金属靶会迸出火星，砖墙与地面会溅出细碎颗粒并扬尘。「设置」里的「开火特效」可切换到柔和模式，降低亮度和火星强度。
- 每局保留最近 80 个弹印。击中靶面会在对应位置留下印记，复位后仍可见，并随移动靶一起运动。墙面、地砖和门板的印记固定在命中位置。天空和树冠不留印记。开新局会清空弹印。
- 点左上方的场景名或右上角「模式」，选择红瓦庭院、穹顶靶馆或松湾小镇，再点「开始新一轮」。切换会重置当局成绩与弹印。三张场景分别保存限时纪录。
- 在原有两张地图中，点右上角「模式」选择固定、移动、反应、混合四类圆靶。可选不限时、30 秒或 60 秒。反应靶每次只亮一个，亮起 1.65 秒后换位。
- 圆靶每次命中 100 分，靶心 150 分。连续命中从第二次起每次再加 5 分，单次加分上限为 50。不限时训练可在暂停后主动结算。计时挑战分别保存各模式和时长的最高分。
- 点「设置」调整画质、帧率上限、普通、开镜与移动摇杆灵敏度（默认分别为 100%、65% 和 135%）、音效与实时帧率。上限有 30、45、60、90 和 120 帧，实际帧率受设备、温度和系统刷新率限制。
- 在「设置」中点「自定义触控布局」，先选布局，再拖动十二个游戏按键，或用左下的按键名称切换选中项。可以改大小、透明度和显示状态。工具栏挡住按钮时点「面板下移」。点「保存并返回」一次保存三套布局，并使用当前选中的一套。暂停和设置入口保持固定，以便找回隐藏的游戏按键。
- 切后台会暂停训练。设置、布局与计时纪录保存在本机，未结束的局次不会跨进程恢复。

## UE 5.8 工程

`RangeGloves.inl` 单独生成掌面、指节、手腕和表带。`RangeOperator.h` 用曲面和关节位置生成原创角色，包括衣物、护甲、头盔、护目镜、鞋靴和随移动调整的肢体。`RangeCore.h` 处理移动、散布、表面相交、弹印、镜头、模式与计分。 `RangeScene.h` 构造住宅、院墙、植被、移动圆靶和五套第一人称装备。 `RangeUI.h` 统一布局编辑、触摸命中和界面绘制。

默认地图使用 `/Engine/Maps/Entry`。游戏模式负责创建出生点。角色启动时创建庭院，用引擎基础网格和材质构建场景，不需要手工放置物件。Android 原生试玩版的砖石、玻璃、枝叶等由专用 OpenGL ES 着色器绘制，UE 工程使用基础着色材质和动态点光源，复用弹壳、碎屑与弹印的位置计算。原生版的半透明烟尘与火焰着色器位于 `AndroidPreview/Effects.h`。编辑器可用鼠标模拟单指触摸，完整多指操作需在触屏设备上验证。

准备带 Android 平台支持的 UE 5.8 和对应工具链，可参考 [Epic Android 开发要求](https://dev.epicgames.com/documentation/en-us/unreal-engine/android-development-requirements-for-unreal-engine?application_version=5.8)。在当前目录执行下列命令，路径请指向包含 Engine 子目录的安装根目录。

```powershell
python BuildAndroid.py --engine "D:\Epic Games\UE_5.8"
```

脚本会先编译编辑器模块，再运行 BuildCookRun 烘焙 Entry 地图并将 ARM64 开发版归档到 `Saved/AndroidBuild`。最后检查 APK 内的 `libUnreal.so`。仅运行 `python BuildAndroid.py --check` 只核对配置。

## 原生版资源

原生版在构建阶段使用 [Poly Haven 的 CC0 材质](https://polyhaven.com/license)，包含砖墙、灰泥、陶瓦、铺路石、木材、金属、亚麻、皮革、草地、混凝土、天空和枝叶。材质名、作者、原始链接和 SHA-256 见 [materials.json](../../AndroidPreview/materials.json)。角色、装备和建筑均在本项目中建模。场景通过贴图、法线、粗糙度、环境遮蔽和深度阴影形成表面细节。运行 APK 时不需要网络。

## 2.60 的音频与签名

公开构建自带标准音轨。M4 交替使用 0 和 9 号声音，AK 交替使用 6 和 8 号声音。P9 仍用 7 号声音。私人录音请保存在本地。四个替换音效采用 24 kHz、16 位双声道 PCM WAV 格式。

如需本地混音，在 Linux 构建时指定 `STUDIO_KIT=1`。构建完成后，进入 `AndroidPreview/out/mix-kit`，把四个音效放在工作区外的私有目录里。用环境变量 `CUE_DIR` 指向该目录，`LOFT_KEYSTORE` 指向本地的单密钥 PKCS12 文件，`LOFT_STORE_PASS` 提供密码。

```bash
python3 mix_assets.py studio-unsigned.apk "$CUE_DIR" mix.apk
java -cp ".:apksig.jar" StudioSign mix.apk AimLabTrainer-v2.60-Studio.apk "$LOFT_KEYSTORE"
```

## 原生试玩与验证

从仓库根目录执行。Linux 试玩包构建使用 JDK 17、Android SDK 35、Build Tools 35 或更新版本、NDK r28 或更新版本，以及 Python 3、Pillow 10+、curl 和 zip。确保 ANDROID_HOME 已设置。可用环境变量 LOFT_KEYSTORE 和 LOFT_STORE_PASS 指向受保护的本地测试签名，切勿将私钥或密码提交到仓库。

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -IUE5/AimLabUE/Source/AimLabUE Tests/RangeTests.cpp -o /tmp/loft-tests
/tmp/loft-tests
bash AndroidPreview/build.sh
```

输出位于 `AndroidPreview/out/AimLabTrainer-v2.60-Studio.apk`。安装包无需联网、录屏、辅助功能或悬浮窗权限。CI 的模拟器脚本只面向临时创建的 Android 虚拟设备。

在带有 Mesa、Pillow 与 Noto Sans CJK 的 Linux 环境上，可进行离屏渲染测试。输出包含默认视角、开镜、墙面与靶面弹印等 PPM 画面。

```bash
work=$(mktemp -d)
python3 Tests/MakeFont.py "$work/font.bin"
python3 AndroidPreview/materials.py "$work"
export TRAINER_MAPS="$work/assets"
g++ -std=c++17 -O2 -IUE5/AimLabUE/Source/AimLabUE -IAndroidPreview Tests/RenderSmoke.cpp -l:libEGL.so.1 -l:libGLESv2.so.2 -o "$work/render"
(cd "$work" && ./render font.bin 1560)
```
