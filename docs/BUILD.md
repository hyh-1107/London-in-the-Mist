# 打开《雾岸伦敦》1.0 工程

本版对应 UE 地图 `/Game/Thames/Maps/PlaneWalk`。项目内部模块一直沿用 `Thames`，改动模块名或挪动地图会破坏资产引用。下载请使用 [v1.0.0 发行页](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0)。[附件 SHA-256](SHA256SUMS.txt) 可用于检查下载是否完整。

## 肯辛顿与滑铲整合版 v5

首次运行先准备下文的 1.0 基础内容和插件，再按[肯辛顿构建与实测流程](KENSINGTON_PLAY.md)在独立目录执行 `scripts/kensington_play.ps1`。Forge v3 数据包包含分区底图、导览和人车路线。脚本编译编辑器、导入分块，测试跨区搜索、收藏、图钉和列表选中、原版「前往」及河岸往返。整合版在烘焙新区前刷新 M_Avatar 的滑铲姿势。十处地图落点通过后，再验证 Westminster 闸机与南肯浅层站台的 E 键交互、落脚和肯辛顿分块释放。最后用 `kensington_slide.cues` 从闸机前往站台，在滑铲过程中再次乘车，检查返回后的速度、站姿与资源释放。Mac 已完成离线导出和回读。Windows 仅构建过 v4。v5 需要重新烘焙、编译和实机验收，尤其要检查叠加原版远景后的站内画面。

## 在 Windows 上游玩已发布的 1.0

下载两个名字分别以 `.001` 和 `.002` 结尾的 Win64 文件，保持原名并放到同一目录。使用 7-Zip 解压第一卷，或在仓库根目录中运行以下脚本，再用 Windows 完整解压合并后的 ZIP。

```powershell
.\scripts\Join-Game.ps1 -Directory "$HOME\Downloads"
```

解压后，从 `London_in_the_Mist_1.0` 目录运行 **雾岸伦敦.exe**。程序需要旁边的 `Engine` 和 `Thames` 目录。若系统提示缺少 VC++ 运行库，可用 `Support` 内随包提供的微软运行库。请保留 `Credits` 和 `NOTICES.txt`。

## 在 Unreal Engine 中编辑

1. 克隆此仓库，或下载该发行版的 Source code 并解压。建议选择较短的本地路径。
2. 分别解压 `PlaneWalk-Scene-1.0.zip`、`PlaneWalk-Meshes-1.0.zip` 到仓库根目录，合并同名文件夹。两个压缩包是独立的，不能拼接。
3. 使用 Windows 64 位、Unreal Engine 5.8、Visual Studio 2022 C++ 游戏开发工具和 Windows SDK。另从 [NVIDIA 开发者页面](https://developer.nvidia.com/rtx/dlss/get-started) 获取匹配 UE 5.8 的官方插件。本版开发使用 DLSS 4.5。项目模块依赖 DLSS、StreamlineCore、StreamlineDLSSG、StreamlineReflex 和 StreamlineNGXCommon。将插件文件夹置于 `Thames/Plugins/`，确认各自包含 `.uplugin` 文件。
4. 按下面的路径检查文件，设置引擎目录，再编译编辑器目标。打开项目时先等初次着色器编译完成。

```text
Thames/
  Thames.uproject
  Config/
  Source/
  Plugins/
  Content/
    Survey/Population.json
    Thames/Maps/PlaneWalk.umap
    Thames/Mesh/
    Thames/Surfaces/
    Thames/World/
    __ExternalActors__/Thames/Maps/PlaneWalk/
```

```powershell
# 改为本机 UE 5.8 安装目录内的 Engine 文件夹
$env:LONDON_UE_ENGINE = 'D:\Unreal\UE_5.8\Engine'
.\scripts\compile.ps1 -Target ThamesEditor -Config Development
# 双击 Thames\Thames.uproject，打开 PlaneWalk 后使用 Play
```

Scene 包提供地图、外部 Actor、材质和运行数据。Meshes 包提供当前地图引用的 11,548 个网格资源。World Partition 在编辑器里可能只显示部分街区。如有需要，在 World Partition 窗口选中伦敦眼与威斯敏斯特桥一带，加载所选区域。

编译后可按 [1080p 性能测试](PERFORMANCE.md) 建立本机资源索引，再按固定路线对比分区策略。

## 第一人称身体与步态

[ThamesWalker.cpp](../Thames/Source/Thames/ThamesWalker.cpp) 根据最终视角选择人物的显示方式。步行时可低头看到双手和鞋子，长外套会遮住部分裤腿。平视时手臂自然垂在视野下方。摄影飞行、固定机位、载入和标题界面隐藏人物。第三人称碰到遮挡、镜头缩到 46 cm 以内时沿用隐藏规则。启动参数 `-THNoFirstPersonBody` 可关闭第一人称身体并使用原来的脚步声计时，便于做对照。

- [ThamesLife.cpp](../Thames/Source/Thames/ThamesLife.cpp) 异步读取原版冬装角色和 `M_Avatar`，两种视角共用一个无碰撞组件。材质继续通过 `Locomotion` 与 `PreviousLocomotion` 采样 `T_Motion`。面部补光只在第三人称启用。首次加载完成前可能暂时看不到人物。日志出现 `THAMES_AVATAR missing` 时检查资源包及 Cook 清单。
- [ThamesBody.h](../Thames/Source/Thames/ThamesBody.h) 使用[原角色动画](../Blender/scripts/promenade.py)的 14 个姿势和 12 Hz 采样。正常第一人称步行时模型原点沿水平方向后移 30.5 cm，保留视线、地面检测、交互和移动碰撞的原坐标。按实际速度推进动作，倒退反向播放，横移用有限的转身角度近似。腾空保持步态，落地恢复。第一人称脚步声取自半周期落脚点。奔跑复用同一组动作，速度在 2.0–3.7 m/s 之间时逐步提高摆幅、步频和腾空高度。仅渲染模型上抬，最高 2.8 cm。没有新动作贴图、独立侧步或地形足部 IK。
- 步行达到 1.25 m/s 后点按任一 **Ctrl** 即可滑铲。按住 **Shift + W** 加速后起滑距离更长。按下时锁定上一帧实际位移方向，松键保留惯性，按住不会连发。跳起或受阻会中断滑铲。导览、乘坐和摄影不能起滑。自由摄影保留 Ctrl 精细移动。
- 默认平地起滑瞬间为原地速的 126%，减速至 101% 时退出，平均为原速的 113.5%。默认步行滑行 0.42 s、约 0.77 m，奔跑滑行 0.86 s、约 4.28 m。最高 6.8 m/s，冷却 0.45 s。滑行中松开方向键会保留滑行惯性，结束后不再额外滑步。沿用站立碰撞，不能钻过低矮障碍。镜头平滑下降 68 cm，保持玩家视线方向，滑行期间停止脚步声。
- [ThamesWalker.cpp](../Thames/Source/Thames/ThamesWalker.cpp) 在原有碰撞子步上读取地面高度差和接触法线。两者均指示沿途下降时才减小摩擦。沿移动方向的坡度在 ±3% 以内按平地处理，3% 到 6% 的缓下坡仍持续减速。达到 6% 且连续下滑至少 35 cm 才可保持滑行。低于该阈值立即清除累计距离，到坡底后按实际余速减速，限制高速下坡后的平地滑行距离。上坡额外减速，横穿坡面和单次下台阶不计下坡助力。无固定滑行时限。
- [Displace.hlsl](../scripts/shaders/Displace.hlsl) 仅在玩家材质中将原步态混合到伸腿、屈膝和后仰姿势。使用本地顶点坐标和 `Locomotion.zw` 的滑行权重与坡度。镜头、角色模型与碰撞独立。该姿势按原版冬装模型比例设计，仍需在 UE 中核对衣摆、阴影、坡顶坡底和贴墙时的穿插。
- 在仓库根目录运行 `python3 -B -m unittest discover -s scripts`。其中 [test_first_person.py](../scripts/test_first_person.py) 会用本机 C++ 编译器检查显示规则、步态周期、方向、停止、跳跃、起滑门槛、冷却与滑行距离。滑行积分测试在 24、30、60 和 144 Hz 下分别插入一次 120 ms 长帧。

用更新后的 ThamesEditor 编译结果重新生成原版角色材质。编辑器单独验收前在仓库根目录执行以下命令。正常打包时 `scripts/package.ps1` 对 PlaneWalk 自动刷新该材质，并在 Cook 时纳入主游戏。继续沿用原启动入口。仅替换 1.0 的 EXE 或复用旧 Cook 缓存会缺失屈膝姿势。

```powershell
.\scripts\editor.ps1 RefreshAvatar '-run=SurveyBake' '-Pass=Shaders' '-Only=Avatar' '-AllowCommandletRendering' '-CoreLimit=4'
```

在 Windows PowerShell 运行[第一人称检查路线](../scripts/first_person.cues)。沿项目路线 1 起点走几步，依次检查站立、行走、后退、横移、第三人称、返回第一人称、自由摄影、Ctrl 步速、奔跑、滑行、起身、跳跃和第三人称右 Ctrl 滑行。

```powershell
$Project = (Resolve-Path .\Thames\Thames.uproject).Path
$Cues = (Resolve-Path .\scripts\first_person.cues).Path
$Out = Join-Path (Get-Location) 'captures\FirstPerson'
& "$env:LONDON_UE_ENGINE\Binaries\Win64\UnrealEditor.exe" $Project /Game/Thames/Maps/PlaneWalk -game -SurveyTest -THFirst "-THRehearse=$Cues" "-THFolder=$Out" -THLimit=60 -windowed -ResX=1600 -ResY=900 -log
```

检查输出目录中的 `body.csv` 和 `finish.json`，在启用日志的版本中确认 `THAMES_BODY` 各项均有 `pass=1`，再查看输出目录中的 `W1_C0901.png` 至 `W1_C0917.png`。自动检查覆盖组件可见性、动画权重与第一人称碰撞设置。截图需人工确认手脚交替、无头部遮挡、切换时没有重影，实机还要核对脚步声。将 `$Cues` 换为 [slide_jump.cues](../scripts/slide_jump.cues)，选用另一个输出目录重跑，可检查滑铲中起跳和空中再次点按 Ctrl。检查 `air` 行的 `active` 为 0，落地后恢复站姿。无需重建地图、重烘动作贴图或增加插件。上一份 Windows Shipping 为 v4，尚未包含 v5 的提速与缩距调整。

## 在 Blender 中编辑

将 `Blender-Survey-1.0.zip` 解压到同一个仓库根目录。用 Blender 4.5 LTS 打开 `Blender/Thames_Survey.blend`，也可从 `Blender/library/ThamesAssets.blend` 追加单独的资产。校验时主场景读出 7,130 个对象，资产库读出 381 个对象。两份文件都可以在禁用自动执行脚本的情况下打开。

## 源码与制作过程

仓库提供当前已生成的工程和制作工具。开发中使用的原始航测、完整 OSM 下载、参考照片、机器缓存、历史地图和测试构建未同步。部分历史生成脚本使用制作机器上的目录或中间数据，适合查阅制作过程。编辑已打包的关卡无需从测绘数据重新制作城市。修改 Blender 后须重新导出并导入 UE，两个编辑器不会自动同步。

从干净的工程重新打包时，需要本地先安装引擎、插件并编译成功。应使用 `scripts/package.ps1` 指定 `-MapName PlaneWalk`、`-Config Shipping` 和一个新的 `-Stage` 名称完成 Cook。制作过程中使用的 `mist_package.ps1` 会复用本地已有的 Cook 结果，仅适用于已有匹配缓存的环境。

性能分支的 `package.ps1` 会把 `-THBakeLights` 传给 Cook。脚本跳过编辑器编译，更新灯光代码后请先重新编译 `ThamesEditor`。在打包日志中查找 `THAMES_LIGHT_BAKE`，确认生成了 `Thames/Content/Survey/ThamesLights.bin`。它与原始 `Lights.json` 一起打包，不能删除 JSON。缓存缺失、源数据校验不符或缓存损坏时，游戏回退到后台解析 JSON。修改灯具分类规则或序列化布局时需同步更新 `ThamesLighting.cpp` 中的 `Version` 并重新 Cook。可用[灯光缓存对照](PERFORMANCE.md#灯光缓存对照)检查实际读取路径。

本次验证覆盖原 Windows 发布包启动、界面切换、压缩包校验和 Blender 文件读取。尚未在另一台电脑上从公开仓库完整编译，也没有本版的帧率承诺。

### English summary

Unpack **both** independent PlaneWalk archives into the repository root to populate `Thames/Content`. Obtain the matching UE 5.8 NVIDIA plugins separately and compile the `ThamesEditor` target for Win64 Development. Open `Thames/Thames.uproject` and load `PlaneWalk`. To edit the Blender scene, extract the Blender archive separately and open `Blender/Thames_Survey.blend`. No additional development tools are required to play the packaged Windows build.
