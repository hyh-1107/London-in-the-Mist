# 雾岸伦敦 · London in the Mist

沿着泰晤士河走一段，从金禧步行桥回望伦敦眼，穿过桥下市集，在码头登船。按 **Esc** 试试蓝调时刻，再从桥上看两岸的灯。

**[下载 1.0 · Windows / UE / Blender](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0)**　·　[操作指南](docs/Mist_Quickstart.txt)　·　[打开工程](docs/BUILD.md)　·　[1080p 性能测试](docs/PERFORMANCE.md)　·　[来源和署名](docs/Mist_Credits.txt)

![雾岸伦敦的启动界面，夕阳下的伦敦眼与金禧步行桥](docs/screens/start.jpg)

## 肯辛顿与滑铲整合版 v5

本分支为原 PlaneWalk 增加可选的[肯辛顿地图与传送](docs/KENSINGTON_PLAY.md)。安装新区并完成 UE 编译后，按 **M** 打开城市地图，点击「肯辛顿地图」或直接搜索 IC、South Kensington、Bayswater。选择图钉或列表地点，在原版详情卡片点击「前往」。也可步行到南肯站 1、2 号站台或威斯敏斯特站售票厅闸机前，按 **E** 黑屏往返。按 **Home** 回河岸。河岸和肯辛顿共用第一人称身体、奔跑和滑铲。源码已将平地滑铲改为短距离提速，按 Shift 奔跑后点按 Ctrl 可滑得更远。通过地图或地铁传送时清除滑行惯性，保留当前视角。

v5 在肯辛顿近景遮去河岸地图的远景楼体和水面，补充皇家阿尔伯特音乐厅、Exhibition Road 铺装及人车路线。Mac 已回读 370 块数据。Windows 仍为 v4，尚未编译或实机验证 v5。下方 1.0 下载仍为原版。

## 在河岸自由行走

玩家可以离开导览路线，自由选择方向。按 **M** 打开城市地图，**V** 切换视角，**E** 与门、舷梯和座舱互动。**J**、**K** 分别前往游船和伦敦眼，**B** 离开乘坐位置。按 **F** 进入自由摄影。

这一版重点描绘威斯敏斯特、南岸和两岸相连的步行区。沿 14 条导览线各向外延伸 48 米，合并重叠部分后，重点区约为 **0.342 平方公里**。它用于决定近景布置和动态人车的范围，玩家仍然可以走到外围。外围保留既有街区、静态人物和车辆。部分街面、店铺和建筑仍在制作中，模型及天气包含艺术推断。

![在金禧步行桥上用第三人称眺望威斯敏斯特](docs/screens/walk.jpg)

### 第一人称身体、奔跑与滑铲

第一人称低头能看见原角色的大衣、手套和鞋子。走起来后点按左或右 **Ctrl** 短滑，按住 **Shift + W** 跑起来再点按 **Ctrl** 能滑得更远。3% 以内的微坡按平地处理，连续下坡达到 6% 并滑过 35 cm 后可持续滑行，回到平地逐渐减速。按 **空格** 跳起，按 **V** 切换视角，按 **F** 进入自由摄影。步行与导览已移除 Ctrl 慢走。

源码包 `Kensington-Playable-Source-v5.zip` 内含肯辛顿数据。使用 `scripts/kensington_play.ps1` 构建后，角色材质和新区地图随 PlaneWalk 主游戏打包。已发布的 1.0 下载仍为旧版。新版完成离线检查，待 Windows 编译、Cook 和实机验收。[实现与构建步骤](docs/BUILD.md#第一人称身体与步态)

## 下载哪一份

| 用途 | 从 [Releases](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0) 获取 | 操作 |
| --- | --- | --- |
| 直接游玩 | `London-in-the-Mist-1.0-Win64.zip.001` 和 `.002` 两卷，共 3.83 GB | 两卷放进同一文件夹，使用 7-Zip 打开 `.001` 并完整解压，双击 **雾岸伦敦.exe**。也可用下方的合并脚本。 |
| 在 UE 中编辑 | 本仓库源码、`PlaneWalk-Scene-1.0.zip` 和 `PlaneWalk-Meshes-1.0.zip` | 将两个独立 ZIP 解压到仓库根目录，合并 `Thames/Content`。安装 UE 5.8 和匹配的 NVIDIA 插件后编译编辑器。 |
| 在 Blender 中编辑 | `Blender-Survey-1.0.zip` | 解压后用 Blender 4.5 LTS 打开 `Blender/Thames_Survey.blend`。独立资产库在 `Blender/library/ThamesAssets.blend`。 |

GitHub 自动生成的 **Source code** 压缩包只含仓库文件。游戏、地图和 Blender 文件在同一发行页的附件中。请保留下载文件的原名。

如果只有 Windows 自带的解压功能，可以在仓库根目录用 PowerShell 合并两卷。脚本会先检查每卷的 SHA-256，再核对完整压缩包，已有文件会受到保护。

```powershell
.\scripts\Join-Game.ps1 -Directory "$HOME\Downloads"
```

[各附件校验值](docs/SHA256SUMS.txt) · 完整 Windows ZIP 的 SHA-256 为 `7ea92487b844e35b4e7f1ebe2545ee70e3204a04e0d38ba9462a24745c00ef12`。

## 同一条河的六种光线

在设置页悬停可预览，单击应用，也可按 **1–6** 切换雨后阴天、晨雾、落日、蓝调时刻、夜雨与晴日。以下画面取自实际运行的 Windows 版本。

![自然环境设置页，蓝调时刻和六种河景预览](docs/screens/weather.jpg)

## 性能分支

独立包的分段步行已启用[按移动方向限流和取消预取](docs/PERFORMANCE.md#步行预取的请求节奏与取消)。路线 11 第 21–24 秒的局部峰值中位数从 12.60 降到 10.17 ms，前段增加约 1 ms。两次折返都在掉头帧取消了在途请求。全程内存峰值未降低。用 `-THNoWalkPacing` 关闭。

[肯辛顿行人碰撞包 v1](docs/PERFORMANCE.md#肯辛顿行人碰撞包-v1)包含 370 个分块，另分五层补入 11 个定制主体、South Kensington 站内通道、地标、街道设施和岸线。35 条测试线双向离线检查通过。当前分支的独立导入流程只使用该版本的行人碰撞。

[肯辛顿步行碰撞候选](docs/PERFORMANCE.md#肯辛顿步行碰撞候选)只用于离线试验。370 块数据中，街面和地标屋顶试验把单块最大三角形数从 8,364 降到 3,416。现有游戏碰撞未变，尚未测量新区的运行时性能。

[与发行版 1.0 的游戏内对照](docs/PERFORMANCE.md#发行版与优化版游戏内对照)在 RTX 4060 Laptop 上使用 1080p、DLSS Quality、关闭帧生成的 Shipping 程序。路线 15 花园从 44.20 提升到 57.98 FPS，P99 从 34.90 降到 21.98 ms。路线 11 从 122.01 提升到 129.90 FPS，最慢帧从 25.15 增至 36.78 ms。两段工作集峰值中位数均下降约 50 MiB。发行页仍提供原版。

[漫游画质](docs/PERFORMANCE.md#距离画面和显存)缩短部分远处植被的绘制和风动距离，摄影模式保留原范围。[动画采样](docs/PERFORMANCE.md#动画采样内存)共享相同曲线，全部 2,823,743 个采样点逐字节核验通过，数组由 107.73 MiB 减至 67.57 MiB。[旧性能分支对照](docs/PERFORMANCE.md#漫游植被和内存的配对结果)中有一次 129.82 ms 长帧与垃圾回收重叠，另有[路线 11 固定位置的波动](docs/PERFORMANCE.md#按位置复核路线-11)。

[路线 11 卡顿定位](docs/PERFORMANCE.md#路线-11-卡顿定位)在六次编辑器长帧中找到相同的 14 个步行碰撞网格。[Shipping 分区实测](docs/PERFORMANCE.md#shipping-两格预取实测)显示，提前预取会让局部峰值从约 22.5 秒移到约 19.8 秒。错开两格加载未稳定降低峰值，保留默认策略。[GC 分段记录](docs/PERFORMANCE.md#回收阶段与长帧)显示，一次 84.82 ms 长帧中的 82.39 ms 出现在可达性分析结束之前。保留并行 GC 和 20 秒间隔。

[单独追踪 14 个碰撞网格](docs/PERFORMANCE.md#单独追踪-14-个碰撞网格)时，提前逐个请求把路线 11 原卡点的局部峰值中位数从 13.67 降至 9.99 ms。全程 P99 接近，显存和工作集更早增加。仅在专用测试中启用，下一步追踪两块大网格的资源初始化和帧末等待。

性能分支已完成[独立 Development 包对照](docs/PERFORMANCE.md#独立-development-包对照)。路线 11 的两次分段流送热运行 P99 为 11.84 和 11.94 ms，首轮为 22.42 ms。这几轮 Development 测试未复现编辑器 22 秒附近的长帧。

随后加入了 [Cook 阶段生成的灯光缓存](docs/PERFORMANCE.md#灯光缓存对照)。同一 Development 包四对热启动实测，启用缓存后启动到就绪每次缩短 0.67–0.94 秒，游戏线程等待灯光数据的中位数从 660 ms 降至 32 ms。步行帧时间接近。

[Windows 可见窗口启动对照](docs/PERFORMANCE.md#shipping-启动器对照)使用发行版 1.0 和性能分支的 Shipping 启动器。1080p 三对热运行中，从启动到首页可见的中位数分别为 9.85 和 9.52 秒，确认自由漫游后约 0.20 秒显示街景。

## 工程结构

| 目录 | 内容 |
| --- | --- |
| [Thames/Source/Thames](Thames/Source/Thames) | 移动、碰撞、动态交通、乘船、摩天轮、天气、界面和地图 |
| [Thames/Source/ThamesForge](Thames/Source/ThamesForge) | 工程自有的编辑器导入模块、网格与材质构建流程 |
| [scripts/green](scripts/green) | 沿岸街道、建筑及街景细节的分模块制作脚本 |
| [scripts/shaders](scripts/shaders) | 表面着色、湿度、地形和动态材质 |
| [Blender/scripts](Blender/scripts) | Blender 场景生成、资产制作、机位和测绘工具 |
| [Blender/docs](Blender/docs) | 资产依赖、机位、测绘及声音来源记录 |

### English

**London in the Mist** is a single-player, walkable recreation of a stretch of the Thames in central London. The first edition covers Westminster and the South Bank. Walk off the guided routes, board a riverboat or ride the London Eye. The map extends beyond the detailed riverfront, and some surrounding streets are still in development.

For the Windows build, download **both** Win64 parts from the [release](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0). Open the first volume in 7-Zip and extract the whole folder before launching `雾岸伦敦.exe`. For the editable project, see the [build guide](docs/BUILD.md). The game UI is in Simplified Chinese.

---

© OpenStreetMap contributors · [ODbL](https://www.openstreetmap.org/copyright). Contains public sector information licensed under the [Open Government Licence v3.0](https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/). [Credits](docs/Mist_Credits.txt) cover additional materials, people, audio, Unreal Engine and NVIDIA technology. Public access to this repository does not change the terms of third-party assets or grant a general licence to the project.
