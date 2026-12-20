# 肯辛顿与滑铲整合版 v5

`codex/kensington-slide` 基于 `codex/kensington-playable` 的 `8833d2a`，接入性能分支 `f391d47` 的奔跑、滑铲和坡度判定。两地共用一个角色和一套输入。目标为 Windows UE 5.8 的 `PlaneWalk`。使用制图分支 `ec7bcdb` 的 SouthKen.blend 和行人碰撞 v1。Mac 已完成导出和离线回读。v5 尚未进行 Windows 编译、UE 着色器编译或实机验证。文末单列 v4 历史结果。原版 1.0 可执行文件不会加载此源码包。

## 首次运行

1. 将 `Kensington-Playable-Source-v5.zip` 解压到 Windows 独立短路径，例如 `F:\Kensington`，进入含 `Thames` 和 `scripts` 的目录。它包含源码和 `reports\Kensington-Forge-v3.zip`。直接用 Git 分支时需另放这个 Forge 数据包。
2. 按 [BUILD.md](BUILD.md) 准备 UE 5.8、VS 2022 和已有 PlaneWalk 工程。参数 `-BaseProject` 指向旧工程**仓库根目录**，其下应有 `Thames\Content` 和 `Thames\Plugins`。脚本仅在新区工程缺少相应目录时复制整份内容，请预留原资产副本、1.07 GB 导出数据、UE 缓存和构建空间。也可自行在新工程装好 1.0 的两个 Content 附件和插件，再省略该参数。不要向旧工程解压源码。确认性能测试已结束，脚本遇到正运行的游戏或编辑器会退出。
3. 在 PowerShell 中运行以下命令。将两处示例路径改成实际安装位置。首次可能需要较长时间编译。

```powershell
$env:LONDON_UE_ENGINE = 'D:\Unreal\UE_5.8\Engine'
.\scripts\kensington_play.ps1 -BaseProject 'F:\London-in-the-Mist' -Play
```

脚本检查数据包 SHA-256，编译 ThamesEditor，使用 `-Pass=Shaders -Only=Avatar` 更新角色材质，调用 `SurveyBake -Pass=Kensington`，核对全部 788 个资产，写入 district.json 与 streets.bin，再以编辑器游戏模式执行 `-SurveyTest -THWestQA`。检查九个新地点及返回金禧步行桥的落点，确认人物能站稳并对每个新区地点调用原角色 Step 检查可迈步方向。随后模拟威斯敏斯特闸机至南肯站台的双向交互，核对两站的落脚、朝出口迈步和分块状态。最后执行[站台滑铲验收](../scripts/kensington_slide.cues)，检查滑铲期间乘车能否正确恢复站姿。通过后 `-Play` 从原版首页开始。如需单独调试南肯站，可在命令行加 `-Stop 3`。脚本未指定 `-Play` 时只构建并检查。重复运行会重新烘焙本分支的肯辛顿资产。

已完成烘焙后，可直接打开工程运行 PlaneWalk，或在编译过的工程根目录执行以下命令直达 IC。

```powershell
& "$env:LONDON_UE_ENGINE\Binaries\Win64\UnrealEditor.exe" "$PWD\Thames\Thames.uproject" -game -THDirect -THKensington=1
```

## 游戏中使用

按 **M** 打开原版城市地图。上方按钮切换「肯辛顿地图」和「河岸地图」，只切换浏览区域。也可从任一分区直接搜索 IC、南肯或 Bayswater。选中图钉或列表项后，点击地点卡片的**前往**才会移动。滚轮缩放、拖动平移、上下键选点、Enter 确认、已保存和最近查看沿用原地图。定位按钮回到人物所在的分区。

在两地都能用 **Ctrl** 短滑或按住 **Shift + W** 奔跑后点按 **Ctrl** 长滑。沿移动方向 3% 以内的坡度按平地处理，6% 及以上连续下坡至少 35 cm 后才可持续滑行。**空格** 可跳起打断。地图「前往」及地铁会清空速度、方向、下坡累计距离和滑铲姿势。

**I** 控制角落小地图。步行时 **Tab** 或 **V** 切换视角，**G** 开始或结束就近导览，**Home** 回到原版起点。肯辛顿没有独立的数字键传送。下表仅供启动脚本的可选调试参数使用。

| 脚本参数 `-Stop` | 地点 |
| --- | --- |
| 1 | Imperial College London 正门 |
| 2 | Queen’s Lawn |
| 3 | South Kensington 站外入口 |
| 4 | Exhibition Road |
| 5 | Albert Memorial |
| 6 | Kensington Gardens 北侧 |
| 7 | Bayswater / Queensway |
| 8 | The Whiteley |
| 9 | Piccadilly 西行站台 |

### 地铁往返

- 从 South Kensington 站拱廊进入售票厅，沿 District / Circle 标识下到 1、2 号站台所在的浅层岛台。走过楼梯后，岛台两侧均可按 **E** 前往 Westminster。下层 Piccadilly 站台没有这条线路。脚本参数 `-Stop 9` 到的是下层。
- 乘车后落在 Westminster 站售票厅中央，面朝 Bridge Street 出口。回程在闸机前按 **E**，抵达南肯 1 号站台，面朝返回大厅的楼梯。原版售票厅后方没有可走的站台。
- 自由步行时沿用原有互动提示。导览、飞行、跳跃和加载中不提供乘车。按键后直接黑屏，地面与分块就绪后淡入。保留第一或第三人称选择。城市地图的「前往」仍可独立使用。
- 此版跳过车厢、行车及中途各站。两个分区之间仍有未制图的空白。新区车辆沿指定路线行驶，扶梯保持静止，店铺没有交互。站内用同一张地面图定位。

## 构建 Win64 Shipping 发布版

完成上文的编辑器构建、分块烘焙和索引写入后，在工程根目录执行以下命令。打包程序会再次刷新角色材质，并构建原地图及肯辛顿资源。

```powershell
.\scripts\package.ps1 -MapName PlaneWalk -Config Shipping -Stage K5A
```

确认 `packages\K5A\build.json` 中的地图为 `PlaneWalk`，配置为 `Shipping`。复制完整的 `packages\K5A\Windows` 目录，双击目录根部的 `Thames.exe`。打包命令不会启动游戏。

## 构建 Win64 Development 包与步行测试

在上述环境下，使用一个未使用过的 Stage 名称。此命令会重新执行编辑器构建和往返检查，随后打包、对成品重复往返检查，再用原有 THFoot 驱动原角色逐段行走。完整九条路线需要时间。省略 `-FullWalk` 会跳过长距离步行。

```powershell
.\scripts\kensington_play.ps1 -Package -Stage Kensington_v5 -FullWalk -Play
```

- 成品位于 `packages\Kensington_v5\Windows\Thames.exe`。单独分发 EXE 无法运行，需要整个 Windows 目录。
- 日志见 `logs\compile_ThamesEditor.log`、`logs\Kensington.log`、`logs\Package_Kensington_v5.log`。检查 `captures\WestEditor_*\engine.log` 和 `WestCooked_*` 中的十条 `THAMES_WEST`、三条 `THAMES_TUBE` 记录与 `finish.json`。查看 `WestSlideEditor_*` 和 `WestSlideCooked_*` 的 `body.csv`，通过顺序应为闸机、站台、奔跑、两次滑行采样、闸机。截图 931 和 932 分别检查站台滑姿和回到闸机后的站姿。长距离结果在 `analysis\WestPaths_*.csv`。若地图没有分区按钮，检查 `Content\KensingtonData\district.json` 及 `Content\Kensington\T_Chart.uasset` 是否都已完成打包。遇到资产缺失或无法站立时，交互模式退回金禧桥，测试模式判失败。
- `THAMES_TUBE` 的 0、1、2 阶段分别为闸机、站台、闸机。脚本要求每次落脚、出站方向迈步与互动提示通过，肯辛顿分块资源存在标记 `cells` 依次为 0、1、0。自动测试调用与 E 相同的 `Use()`，实际键盘、黑屏和淡入还需手动观察。测试时从两侧站台各按一次 E，长按确认不会自动折返。再到下层站台、街面和旁边商铺确认未出现地铁交互。
- 实机首测还应从河岸用鼠标打开肯辛顿页，来回切换第一、第三人称，检查校门字样、玻璃、夜间及站内照明、快速转身和跨块接缝。分别记录原版和新区的冷加载、首次传送、折返、帧时间和显存。离线检查无法给出这些结论。

## 接入原理和可复现检查

- `scripts/kensington_game.py` 使用 Blender 内置 NumPy。先核对碰撞包和该包记录的 blend 哈希，把米制东、北、高转换成 UE 厘米制北、东、高。TMS4 与原版 ForgeGeometry 共享顶点、法线和三套 UV 的读取逻辑。每块一份可见网格、一份隐藏的双面行人三角网格。20 个复用网格和 17 个独立透明网格按单元实例化。视觉网格关闭碰撞。五层额外几何只归属一次，按几何边界加载跨块墙体。仅采用已扣除地铁开挖和水面的 v1 基础地面。
- `ThamesForge` 将 779 个网格、六种材质和三张纹理保存在 `/Game/Kensington`。不调用 BakeMap，不改写 PlaneWalk、Survey 或原有材质。36 种贴图组合复用原场景的颜色、AO、粗糙度、切线法线和米制重复比例。玻璃和程序材质有简化。193 处区域灯按距离转成近景无阴影点光源，日夜强度分开。画面需要在 UE 调色。
- 城市地图与小地图都调用原版 `DrawLondon`。肯辛顿沿用 `scripts/green/highstreet.py` 的 OpenStreetMap 离线配色，4096 × 4096 底图覆盖 3200 米见方，路名与图钉在运行时按缩放和空间避让显示。Google 地图只作为地点卡片的外部链接。九个新地点排在原有 64 个 ID 之后，共用 `MapKeys → GuideAction → FocusPlace` 与 `GoToLocation → Preload`。分区只决定图面、投影、附近列表及图钉范围。搜索、收藏与历史可跨区选择。
- `district.json` v2 的 4 条地面和 5 条站内路线加载后追加到内存中的导览列表，使用原版就近路线、步行和导览逻辑。现有路线编号与磁盘上的 Survey 保持不变。Windows 的 `THWestQA` 先检查从河岸搜索 IC、保存及重新打开，再交替通过图钉和列表选点，确认选择时人物未移动，点击「前往」才开始加载。
- 地铁的交互范围见 `ThamesTube.h`。南肯锚点为 `District West` 路线终点，威斯敏斯特使用 `scripts/film_arcade.py` 的售票厅原点。两处沿用地图的 `Preload`，重置前后预取位置。黑屏期间禁止第二次操作。World Partition 按新的角色位置流送原版区域，南肯按独立分块加载和释放。地铁等待超时或落脚失败时回到金禧桥，自动测试则报错退出。
- `ThamesKensington.cpp` 在原游戏中按距离请求资源，离开后释放组件和加载句柄。310 米内进入队列，390 米外释放，传送需等 115 米内的块就绪。按包围盒计算，本版九个传送点各需要 7–9 块。运行时复用 AThamesBindings、原角色的 Visibility 射线与胶囊扫掠。没有向原 World Partition 写入新 Actor。资源响应和碰撞在同一游戏世界里处理，释放句柄后实际显存回收取决于引擎。
- Mac 重新生成时从本分支仓库根目录执行以下命令，其中 `BLENDER`、`STUDY` 和 `PEDESTRIAN` 分别指向 Blender 5.2.1、制图分支 `build/kensington/bayswater/SouthKen.blend` 和性能分支 `reports/Kensington-pedestrian-v1.zip`。制图目录中还需保留与行人碰撞包哈希匹配的 370 个 SK_*.json 矢量分块。使用空的输出目录。新压缩包如因 ZIP 时间戳等改变，需要先复核内容，再更新安装脚本中的预期摘要。

```sh
"$BLENDER" --background --factory-startup --disable-autoexec "$STUDY" --python-exit-code 1 --python scripts/kensington_game.py -- "$PEDESTRIAN" build/kensington
"$BLENDER" --background --factory-startup --disable-autoexec --python-exit-code 1 --python scripts/check_kensington_game.py -- build/kensington
python3 -m unittest discover -s scripts -p 'test_*.py'
mkdir -p reports
(cd build && zip -1qr ../reports/Kensington-Forge-v3.zip kensington)
```

当前 Forge ZIP 的 SHA-256 为 `482c78343ca28ef5e5c8b94f358bd0a472b8991f7b9162c7684c2a75bd225e93`。Mac 回读 795,456 个碰撞三角形，9 个落点及 4 条地面、5 条站内路线双向共 64,108 步通过。整合版另沿 South Kensington 浅层岛台出口方向检查 10 米直线，往返 200 步，合计 64,308 步通过。验证使用 Blender BVH 的地面探测、净空、侧向射线和一组半径 15 厘米的球近似身体。它不能替代 UE Chaos 连续扫掠。Mac 的 68 项自动化检查通过。

地图采用 © OpenStreetMap contributors，ODbL 1.0，经 Geofabrik。© Environment Agency copyright and/or database right 2022. Contains public sector information licensed under the Open Government Licence v3.0. OSTN15 derived from work by Ordnance Survey. 表面纹理源自 Poly Haven，CC0。项目原有署名见 [Mist_Credits.txt](Mist_Credits.txt)。地标外观含艺术推断，站内为步行模拟。

## v5 的修正和验证边界

- 原版 PlaneWalk 的 Horizon 和 Base 常驻。原场景包在肯辛顿附近引用 M_Horizon、M_Solid、M_Fabric 和 M_Tide。原版水面约为 +1.22 米，南肯浅层站台约为 −0.21 米，两者高差约 1.43 米。旧远景关闭碰撞，角色仍能穿过画面里的墙。只测脚下碰撞会漏报。
- 进入新区时切换重叠背景组件的材质，在 370 个分块覆盖范围内按相机水平距离裁掉 240 米以内的旧背景。离开后恢复原材质。Clang 测试执行同一份遮罩判定，覆盖分块中心、站内不同高度、边界及河岸。370 个 Foot 文件与 Forge v2 逐字节一致。站内五条路径及入口沿线在 0.82 和 1.46 米高度做 8,814 次可见网格射线检查，命中 0 次。此项只包含新区 View 网格，不含原版背景、独立实例和 UE 材质。
- 音乐厅按 OSM w372860405 和 [Historic England 登记](https://historicengland.org.uk/listing/the-list/list-entry/1217742) 重做红砖椭圆主体、方窗和拱窗、门廊、装饰带与穹顶。立面比例和装饰仍为近似。Imperial 延用地图分支的校园网格。
- [Exhibition Road 的共享街面](https://www.publicspace.org/works/-/project/g069-exhibition-road) 采用连续菱形铺装，修正不同道路分类带来的视觉跳变，未重划道路碰撞边缘。Thurloe Place 的标记过街点按斑马线近似，Cromwell Road 的四段信号过街处采用白色点线。截图中的空地按路口与方向推测为[自然历史博物馆东入口](https://www.nhm.ac.uk/visit/getting-here.html)附近，只在绿地加了低矮植物，未复原整个花园。
- streets.bin 含 1,717 条步行环线、8,019 个行人位置和 3 条车行环线、27 辆车。运行时按距离选择实例。数据检查覆盖点间距、闭环、速度及四处地标周围 50 米内的人车线路。车辆沿预定环线行驶，遇玩家时同环线暂缓。仍需实测避让、穿插及帧时间。
- 平地起滑速度为当前速度的 1.26 倍，默认步行与奔跑起滑分别约 0.42 和 0.86 秒。Clang 以 24、30、60 和 144 FPS 驱动 FSlide，步行 1.62 米/秒起滑约 0.77 米，奔跑 4.38 米/秒起滑约 4.28 米。

### 下次 UE 验收

编辑器及 Development 版的往返测试还要看到 THAMES_WEST_BACKDROP 的 walls 和 water 均大于 0，THAMES_WEST_LIFE 的车辆和行人计数匹配。计数只确认材质与数据接入。用[场景检查脚本](../scripts/kensington_visual.cues)另拍 941–952 帧，检查站口、楼梯、两层站台、校园、音乐厅、过街标记、花园及街上人车。回河岸还要复查水面与远景恢复。

```powershell
$Cues = Join-Path $PWD 'scripts\kensington_visual.cues'
.\scripts\trial.ps1 -EditorGame -Run WestVisualV5 -Width 1920 -Height 1080 -ParamsUE @('-THFirst','-THWarm=3','-THLimit=60',"-THRehearse=$Cues")
```

## v4 历史 Windows 验证范围

UE 5.8.4 使用 PlaneWalk 1.0 的两个原始场景包及 Forge v2 数据。生成了 777 个网格、2 个材质、3 张纹理，另将分区索引放入 `Content/KensingtonData`。下列测试使用 DX12、1920 × 1080、DLSS Quality、关闭帧生成，离屏无声运行。

- 编辑器 `-game` 下，`-THWestQA` 通过 10 个地图落点和 3 个地铁状态检查。威斯敏斯特闸机、南肯岛台、返回闸机依次检查落脚、迈步、互动和新区资源驻留状态。
- 编辑器 `kensington_slide.cues` 通过全部 6 个动作检查。角色在站台奔跑后滑行，眼高从 168.2 厘米降至 100.2 厘米。滑行中乘车返回闸机，速度归零，眼高恢复，滑铲结束。
- Win64 Shipping 构建完成，Cook 处理 16,316 个资源包。UFS 清单包含 782 个肯辛顿资产和 `KensingtonData/district.json`。此版本只核对了打包清单和文件，尚未启动独立版验证。

自动化结果不覆盖所有街巷及坡道，分块释放检查也不代表 GPU 已回收显存。脚步声、实际手感、整条路线的帧时间和显存峰值需另测。
