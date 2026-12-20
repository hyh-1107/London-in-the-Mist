# 1080p 步行性能测试

按 [BUILD.md](BUILD.md) 安装完整场景、插件并编译 ThamesEditor。下面的 PowerShell 命令从仓库根目录执行。脚本沿用 settings.ps1 将临时目录、Zen 和本地 DDC 放在工程所在盘。测试前退出其他 UE 实例，保持供电和画质一致。

## 发行版与优化版游戏内对照

在 RTX 4060 Laptop 8 GB、32 GB RAM 上交替运行发行版 1.0 和性能分支 `9990421` 的 Win64 Shipping 程序，每个区间各三对，共 31,263 个有效步行帧。下表按轮取中位数，最慢帧取三轮最大值，慢帧数跨三轮相加。显存为 DXGI 本地显存，内存为进程工作集，均按约 311 ms 的采样估算峰值。[逐轮记录](benchmarks/shipping-release.csv)中的 Release 为发行版，Latest 为优化版。

| 路段和程序 | FPS | P99 ms | 最慢 ms | 超过 33.33 / 50 / 100 ms | 显存峰值 MiB | 工作集峰值 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 路线 11，80 m，发行版 | 122.01 | 10.10 | 25.15 | 0 / 0 / 0 | 3736 | 2340 |
| 路线 11，80 m，优化版 | 129.90 | 9.59 | 36.78 | 1 / 0 / 0 | 3703 | 2289 |
| 路线 15，109 m 花园，发行版 | 44.20 | 34.90 | 43.11 | 209 / 0 / 0 | 3673 | 2076 |
| 路线 15，109 m 花园，优化版 | 57.98 | 21.98 | 29.78 | 0 / 0 / 0 | 3671 | 2027 |

花园帧率提高约 31%，平均 GPU 帧时间的中位数从 22.15 降至 16.78 ms。优化版仍有 4,900 / 6,321 帧超过 16.67 ms，不能保证稳定 60 FPS。路线 11 帧率提高约 6.5%，但最慢帧增加了 11.63 ms。两段工作集峰值比发行版低约 50 MiB，花园显存接近。下文[与旧性能分支的对照](#漫游植被和内存的配对结果)中约 485 MiB 的降幅只适用于该分支。该组出现过一次与 GC 区间重叠的 129.82 ms 长帧，应与短途固定位置的波动分别跟踪。

按[漫游复测步骤](#如何复测)使用 Route11 和 Garden15，分别运行两个程序。两组均为热缓存，离屏、无声音、显示 HUD、关闭帧生成，6 个逻辑处理器，进程 CPU 配额 25%。均请求 DX12、DLSS Quality，内部分辨率 1281 × 721，输出 1920 × 1080。旧程序缺少 DX12 和 DLSS 运行时标志。优化版读回两项均启用。两组均无动态限载、地面检测失败或贴图流送池超预算记录。离屏结果不能预测实际显示延迟或其他地图区域。

发行版来自原始分卷，程序 SHA-256 前缀为 `b6909925`。优化版为 `1dfb888a`，沿用性能分支 `36d7525` 的烘焙资源，增量编译主程序，通过独立配置目录应用[驱动管线库设置](#驱动管线库)，没有重新发布安装包。另用优化版补充 GC 分段计时前的 `58e5b9eb` 和发行版拍摄路线 11 的 [7 个相同机位](benchmarks/shipping-release-views.csv)。按表中前 8 列去掉表头生成机位文件，使用 `-THVantage=<机位文件> -THSettle=2`，未冻结动态物件。RGB 平均绝对差为 0.851 / 255，任一通道差异大于 32 / 255 的像素平均占 0.136%。未见大面积物件缺失，仍有植被和阴影差异，静帧无法排除移动时的跳变。

### 按位置复核路线 11

```powershell
python scripts/walk_frames.py --hitch-window captures/ShortA captures/TurnsA
```

旧程序另加 `--allow-unverified`。脚本同时提取从第一帧测量时间算起的 [21, 24) 秒和同一段 9 m 的局部峰值。空间窗口使用 UE 世界坐标，单位为 cm，X 在 [−16250, −15350) 内，Y 与 −32461 的距离小于 100。只接受一次连续向东经过该区间的记录。时间窗口的 `peak_` 和空间窗口的 `pass_` 分开统计，空值表示旧程序缺少计数器。

[18 轮窗口明细](benchmarks/shipping-hitch-window.csv)中的 12 次短途从 208 m 起步，两个窗口选中相同的帧，集中在第 22.308–22.620 秒。取第 22 和第 23 秒后的第一行对比，加载关卡数均增加 1，工作集增加 86.86–120.50 MiB。这些内存值是周期采样，不能视为单帧分配量。LatestShortB 在第 22.503 秒耗时 36.78 ms，渲染线程 26.61 ms，GPU 7.32 ms，游戏线程 1.60 ms。

另 6 次转向步行从 24 m 起步，空间窗口内最慢帧出现在第 83.647–83.973 秒，耗时 11.53–19.01 ms。全部 18 次在这段路内加载关卡数从 168 到 169，峰值时 `wp_busy=1`，其中具备 GC 计数的 10 次峰值均未记录回收。位置相近，停顿程度差异很大。下一步在这个坐标附近用 Unreal Insights 对齐异步包加载、渲染资源初始化和线程等待，另查 GC 长尾。目前无法从这些计数器确定是哪个任务在等待，也没有证据将长帧归因于 PSO。

## 路线 11 卡顿定位

### 编辑器的网格等待

对[六轮编辑器记录](benchmarks/hitch-editor.csv)按 `THAMES_START` 日志时刻对齐。首个测量区间的起点对应日志标记，因此本表比 `peak_at_s` 多计第一帧时长。检查第 21–24 秒最慢帧的起止区间，日志精度为毫秒，边界各放宽 1 ms。

- 六次最慢帧内都记录了同一组 14 个 `W_` 静态网格的等待。只读检查 Scene 包中的外部 Actor，14 个网格均能唯一对应到带有 Pedestrian 和 QueryOnly 标记的 Actor。包括 Walk、Fin_Commons、Fin_Squares 和 Sills。项目的 [ForgeMap.cpp](../Thames/Source/ThamesForge/ForgeMap.cpp) 对 Walk 启用查询碰撞、隐藏几何并关闭投影。
- 本机 UE 5.8.4 的 `StaticMeshCompiler.cpp` 在输出这条等待日志后调用 `FinishCompilation`。StagedA/B/C 从首条等待日志到最后一条进度日志分别跨 34、32、17 ms，落在 47.81、48.36、51.78 ms 的帧内。进度日志没有覆盖全部等待，不能作为独占耗时。
- 按 `WorldPartitionRuntimeSpatialHash.cpp` 和 `WorldPartitionRuntimeHash.cpp` 的规则生成名称，`PlaneWalk_Pedestrian_L0_X1_Y-3` 对应 `F10AEF7RLU11A99BQ6CM2I2BE`。Control1080、Index1080、LegacyA 均在最慢帧内对该关卡执行 `AddToWorld`。三次日志中组件更新耗时上界分别为 52.00、54.83、47.97 ms，可能包含网格等待，不能相加。StagedA 的 161.59 ms 全程最慢帧在第 6.86 秒，另行分析。

### Shipping 的预加载与激活

按 [ThamesWalker.cpp](../Thames/Source/Thames/ThamesWalker.cpp) 中的路径预测和场景包的 Survey.json 计算。假定平地匀速 3 m/s，前向距离为 44 × 0.9875 m，扣除约 3 / 2.44 m 的跟随滞后。Pedestrian 基础格边长 128 m，加载半径 181 m，非对齐网格的两格中心分别在 (128, −384) 和 (128, −256) m。两格都以 X = 64 m 为西边界。路线经过时，前向流送源接近两格共用的角。

| 起点 | 前向源预计触及两格 | 实测首次观察到流送繁忙 | 预计近端激活请求 | 实测关卡加入 |
| --- | --- | --- | --- | --- |
| 208 m，分段，31 轮 | 22.130 / 22.157 s | 22.134–22.237 s | 30.574 / 30.601 s | 已结束测量 |
| 24 m，分段，4 轮 | 83.463 / 83.490 s | 83.462–83.519 s | 91.907 / 91.934 s | 92.240–92.248 s |
| 208 m，旧策略，1 轮 | 21.947 / 21.973 s | 21.973 s | 同前向源 | 峰值附近有切换 |

[36 次 Shipping 步行](benchmarks/hitch-streaming.csv)来自不同诊断程序和配置，用来核对事件顺序。时间从第一条测量记录起算。脚本记录 X 在 [−160, −157) m 且距 Y = −324.61 m 不足 1 m 时 `wp_busy` 的上升沿。计数器约 115 ms 轮询一次，不能精确给出请求时刻。两个格子的预测触发相隔约 27 ms，实际调度可能合批。后续[分区实测](#shipping-两格预取实测)确认了第二格的包名和两格加载时序。

35 次分段运行中，33 次的 9 米区间峰值处于流送繁忙期，BufferedA 和 OldContentA 的区间峰值更晚。35 次峰值前后各 100 ms 都没有 GC 或关卡加入、移除完成事件。四次长路线在 83.921–83.973 s 出现局部峰值，随后 7–10 秒的观察窗内均只有一次加入记录，每次同时加入两个关卡，当帧 7.59–8.72 ms。短路线未覆盖该观察窗，相关字段留空。

**优先追踪前向加载期间的资源初始化和线程等待。** LatestShortB 的 36.78 ms 帧记录到渲染线程 26.61 ms、GPU 7.32 ms。GcA 的 42.45 ms 帧记录到渲染线程 31.73 ms、GPU 7.15 ms。也有渲染线程计时不高的长帧。UE 的静态网格在有渲染能力时可以在加载过程中初始化渲染资源，隐藏组件本身不能排除这部分开销。现有 Shipping 表没有实际包名和调用栈，无法把编辑器的网格编译等待直接套用到 Shipping，也不能认定是 PSO 或 GPU 绘制导致。下文隔离改变 Pedestrian 的预取范围，验证峰值是否随触发位置移动。

### 约 20 秒的 GC

[74 次带事件记录的步行](benchmarks/hitch-gc.csv)包含不同版本、路线和诊断开关。仅分析测量段，按每轮第一次观察到回收的帧开始编号。共 144 次回收，70 个相邻间隔为 19.9758–20.0447 秒，与 [DefaultEngine.ini](../Thames/Config/DefaultEngine.ini) 的 `gc.TimeBetweenPurgingPendingKillObjects=20` 及 UE 的 `PerformGarbageCollectionAndCleanupActors` 定时路径吻合。采样起点和引擎计时起点不同，第一轮不一定在步行第 20 秒。

中位回调区间为 3.59 ms。超过 10 ms 的四次均为测量段内首次回收，后续 70 次最长 8.00 ms。FinalShortC 第 2614 帧总计 129.82 ms，GC 前后回调区间 127.93 ms，游戏线程 128.67 ms。最近采样系统仍有约 15,981 MiB 可用内存，DXGI 本地使用 3,672 MiB、预算 7,188 MiB，未见同期显存超预算。该轮缺少 GC 分段和调度追踪，无法拆分回收、同步等待或线程被抢占的时间。跨配置统计不能用于推算发行版卡顿概率。下一次需从进程启动开始覆盖首次回收，保留并行 GC 和相同内存预算。

### 回收阶段与长帧

[11 轮的 26 次回收](benchmarks/shipping-gc-phases.csv)来自下节同一 Shipping 程序。测试参数 `-THCellEvents` 在计量器绑定后采集回调，覆盖步行前准备阶段、行走和延后清理。每次回调记录时间、占用的 UObject 数组槽数和异步加载标记，最多 2,048 条，结束时写入 gc.csv。用 `python3 scripts/gc_phases.py captures/BaseA captures/PaceA` 复核。时间以第一帧步行为零点。post 和 complete 分别关联到其后的首个采样帧。跨帧的完整周期不能当成一次卡顿。

- BaseA 第 2,512 帧为 84.82 ms，游戏线程 84.34 ms，GPU 6.94 ms。回收前回调到开始为 0.375 ms，开始到可达性分析结束为 82.386 ms，之后到 post 为 0.027 ms。延后执行的 BeginDestroy 回调区间为 0.851 ms。前一次回收在步行前已经完成。本轮从 pre 到 complete 跨越 97.092 ms。
- Prime 和六次直行短测都在第 14.25–14.38 秒开始步行段首次回收。进入时异步加载标记均为 0，回收前与完成时占用槽分别为 67,179 和 66,444。除了 BaseA，六次开始到可达性分析结束仅需 2.557–4.804 ms。槽数不能表示引用图复杂度或实际释放内存。该区间包含引擎前置工作、并行任务与等待，不能由回调推断纯计算量，也没有足够证据把旧版的 129.82 ms 归为同一原因。
- 开启调度后将步行距离改为 184 m。LongA 和 LongB 仍使用相同的 6 个逻辑处理器，进程配额分别为 25% 和 50%。两轮各有三次步行回收，开始至可达性结束分别用时 6.352 / 2.339 / 2.648 和 2.662 / 2.599 / 2.531 ms。P99 均为 9.56 ms，最慢 13.63 和 12.17 ms，没有超 50 ms 帧。各请求 12 个网格，全部释放。两次首轮回收完成时的对象数有差异，每档只有一轮，无法判断 CPU 配额的作用。

保留并行 GC、20 秒间隔和原有销毁预算。下一轮应同时记录游戏线程、工作线程和任务等待，并在无限额实战与限额组分别复现。优先查 start 到 reach 中的等待，再考虑改变回收策略。下文的增量可达性试验曾出现大量关卡状态回退。

### 步行预取的请求节奏与取消

**已在独立包的分段步行中启用。** [逐轮数据](benchmarks/shipping-walk-pacing.csv)使用同一 Win64 Shipping 程序 `dc3d58fe` 和 1.0 原始烘焙资源，在 RTX 4060 Laptop 8 GB、32 GB RAM 上离屏运行。输出 1920 × 1080，内部 1281 × 721，DX12，DLSS Quality，帧生成关闭，天气 3，无声，有 HUD。使用 6 个逻辑处理器、25% 进程 CPU 配额。路线 11 从 208 m 起步，3 m/s，预热 5 秒，步行 80 m。Prime 单独预热，正式顺序为 BaseA、PaceA、PaceB、BaseB、BaseC、PaceC，共 20,710 个测量帧。下表取三轮中位数，最后两列为进程采样峰值的中位数。

| 策略 | 15–21 秒峰值 ms | 21–24 秒峰值 ms | 两格加载跨度 ms | FPS | P99 ms | 显存 MiB | 工作集 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 关闭预取 | 9.47 | 12.60 | 223.34 | 129.50 | 9.44 | 3705 | 2279 |
| 按移动方向限流 | 10.53 | 10.17 | 21.72 | 129.56 | 9.35 | 3735 | 2290 |

三个主动组都提前请求 8 个网格并全部释放，最高同时持有 8 个，PhysicsSize 估算共 22.18 MiB。原卡点局部峰值下降约 19%，前段峰值增加 1.06 ms。第 22 至 23.5 秒的工作集增量从 117.79 降至 11.72 MiB，显存增量从 32 降至 0 MiB。两格的首个加载请求到最后加载完成的跨度含异步等待。内存开销出现得更早，未观察到稳定的全程内存或显存峰值收益。两组全程最慢分别为 84.82 和 13.15 ms，超 50/100 ms 分别为 1/0 和 0/0。84.82 ms 出现在第一笔预取之前的 GC 时段，不能算作预取消除的长帧。六轮地面和阻挡检查通过，贴图池未报告超预算。未做逐帧图像比较。

两次同条件折返分别追加 `-THBack=261.20` 和 `-THBack=258.83`。TurnA 在第 17.7335 秒掉头，当帧撤销第 7 个句柄。TurnB 在第 16.9486 秒掉头，当帧撤销第 4 个句柄。剩余候选均未提交，已完成的 6 个和 3 个句柄分别在 1.50 和 1.52 秒后全部释放，两轮最慢帧 11.95 和 11.68 ms。结果反映项目句柄生命周期，实际回收和底层 I/O 由 UE 决定。

[步行调度器](../Thames/Source/Thames/ThamesWalkPacing.cpp)只增加可放弃的异步网格请求，不改变 World Partition 的加载半径、碰撞、激活条件或可见性。完整烘焙场景的分段步行使用该调度器。Legacy、编辑器、Pilot、显式固定网格试验与额外流送源试验不参与。需要复现旧策略时给程序加 `-THNoWalkPacing`。

- [生成器](../scripts/walk_index.py)从 1.0 资产中选取三角形数至少 8,000 的基础 Walk 网格，按制作地块中心预测所属的 128 m Pedestrian 分区。索引含 112 个内容寻址的软路径，不包含网格数据。仅在请求时解析路径。实际分区归属和加载由 UE 决定。外部 Actor、网格、命名、地块原点或网格尺度变化时需要重新生成并核对索引。找不到的可选资源在该次玩家生命周期内停止重试。
- 玩家移动达到 0.8 m/s 时，将现有前向源沿实际移动方向再预测 6 秒，最大延伸 24 m。每 50 ms 重新选择尚未触及、预计将触及的最近分区。未发出的旧候选不会积压。纯视角旋转不视为掉头。
- 一次只保留一个未完成的主动请求。帧间隔低于 12 ms 时，两次提交至少间隔 240 ms。达到 12 或 16 ms 后分别延长至 360 或 550 ms。达到 24 ms 后至少暂停 200 ms。该限制只约束新增预取，无法强制拆分引擎内部已经开始的工作。
- 在途请求每帧检查。目标距离分区加载边缘超过 2 m 时，明显反向移动或距离退至 28 m 外会撤销本方句柄。近端让 World Partition 继续接管。一般方向变化或停步后保留最多约 1.5 秒。单次最长持有约 10 秒，释放后至少 2 秒才会重试。取消并不保证共享 I/O 立即停止。结束游戏、离开世界时释放剩余句柄。
- 最多保留 12 个句柄，资产的 PhysicsSize 估算之和不超过 28 MiB。它只作为预算的参考，不能保证总内存增量。可用内存低于 3 GiB、DXGI 本地显存超过预算的 85% 或贴图流送池超预算时放弃当前预取。内存状态沿用约 311 ms 一次的计量采样。
- 使用 `-CellEvents` 时额外记录 pacing.csv，最多 4,096 条，退出前写盘。分析器拒绝截断、重叠请求、超预算和状态不匹配的记录。总帧时间包含其他资源加载、GC 和调度等待。

按独立包步骤准备相同资源、配置目录和限载条件。复测对照只切换 `-NoWalkPacing`，两组均使用全新的 Run 名。可用以下命令核对索引和时序。

```sh
python3 scripts/walk_index.py packages/PlaneWalk-Scene-1.0.zip packages/PlaneWalk-Meshes-1.0.zip | diff - Thames/Source/Thames/ThamesWalkIndex.inl
python3 scripts/report_pacing.py captures/BaseA captures/PaceA
```

### Shipping 两格预取实测

**路线 11 约 22.5 秒处的局部峰值随 Pedestrian 加载提前。** [逐轮记录](benchmarks/shipping-walk-probe.csv)通过 UE 5.8 的 `OnLevelStreamingStateChanged` 确认了南格 X1 Y−3（`F10AEF7RLU11A99BQ6CM2I2BE`）和北格 X1 Y−2（`DN0YNYIB44XJE4C0SX41I6YMS`）。两格从 Loading 到 LoadedNotVisible 的时间包含等待，不代表磁盘耗时。Visible 表示关卡已经加入世界，不能据此推断画面是否完整。

保留所有原有流送源，仅给 Pedestrian 加一个低优先级、目标状态为 Loaded 的圆形预取范围。圆心沿玩家至前向源的方向延伸，前缘多出 8 m。宽圆半径 181 m，窄圆半径 16 m。两者均不主动提前激活碰撞。每组 3 次热运行，按表中逐轮数据取中位数，全程最慢列取三轮最大值。局部峰值取步行第 18–25 秒，相当于路线里程约 262–283 m，覆盖三组不同的触发位置。

| 策略 | 南 / 北加载起点 s | 重叠 ms | 局部峰值 ms | FPS | P99 ms | 全程最慢 ms | 显存 / 工作集峰值 MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 默认 Base | 22.450 / 22.450 | 132.42 | 11.98 | 129.44 | 9.40 | 13.67 | 3703 / 2310 |
| 宽圆 Wide | 19.785 / 19.785 | 115.04 | 20.70 | 129.39 | 9.37 | 22.17 | 3730 / 2307 |
| 窄圆 Narrow | 19.455 / 20.231 | 0 | 12.44 | 129.59 | 9.36 | 18.53 | 3705 / 2316 |

- 9 轮共 31,098 个测量帧，均无超过 33.33、50 或 100 ms 的帧。9 次局部峰值全部与目标格的加载区间相交，峰值帧均无 GC 完成记录。Wide1 当帧还有其他关卡加入。窄圆将两次加载错开 771.96–780.25 ms，但没有稳定降低局部峰值、显存或工作集。保留默认策略。
- Prime 是该程序首轮预热，未清空系统和驱动缓存，单列排除。第 22.506 秒出现 42.06 ms 帧，游戏、渲染、RHI 线程和 GPU 读数分别为 1.50、1.93、1.64、7.29 ms。这些计数可能跨帧，无法相加或解释全部耗时。Wide2 的 22.17 ms 帧读到渲染线程 18.91 ms。尚缺资源初始化和任务等待栈，不能归因于 PSO。
- 两次延长至 110 m 的验证中，LongBase 和 LongNarrow 的两格均在约 30.90 秒进入 Visible，当帧分别为 8.13 和 8.44 ms。LongBase 全程最慢帧为 13.44 ms，其中 GC 回调区间为 12.06 ms，与前述加载窗口分离。两次都通过地面检测，未逐帧比对图像。
- 按 14 条导览线正向匀速模拟，步长 25 ms。默认、窄圆、宽圆分别进入 241、244、251 次网格。窄圆提前接触 57 次，其中 1 次原有流送源在后续 5 秒内未触及。宽圆对应 185 次和 12 次。模拟含空格，忽略启停和动态转向，不能换算为内存或 I/O。

测试使用 RTX 4060 Laptop 8 GB、32 GB RAM 和 Win64 Shipping 探测程序 `8921a5a2`，沿用 1.0 发行版烘焙资源。固定 DX12、DLSS Quality、内部 1281 × 721、输出 1920 × 1080、无帧生成、离屏、无声、显示 HUD，天气 3，起点 208 m、速度 3 m/s、预热 5 秒、默认路长 80 m。进程限 6 个逻辑处理器和 25% CPU，未触发动态降额。显存和工作集为进程采样峰值，未包含退出后仍运行的 NVIDIA 更新子进程。独立配置读回驱动管线库关闭、UE 管线日志与保存开启、并行 GC 开启、增量可达性关闭。该组结果仅用于组内比较。

### 肯辛顿步行碰撞候选

[生成器](../scripts/kensington_collision.py)只读取制图分支的 Bayswater 导出，另建目录写出 JSON。游戏和制图分支都不读取这些文件。现有场景、碰撞、可见模型、烘焙资源和分区均保持原样。统计只含 370 块导出的 ground 和 buildings，不含后来单独制作的 Blender 模型、招牌、门廊等。导出清单 SHA-256 以 `9fa69ebd` 开头。[完整计数](benchmarks/kensington-collision.csv)按四边形计两个三角形。P95 和最大值包含地面。

| 试验 | 建筑顶点 | 建筑三角形 | 总三角形 | 每块 P95 | 最重块 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 源数据 | 484,342 | 200,420 | 639,688 | 2,940 | 8,364 |
| exact | 143,691 | 200,420 | 639,688 | 2,940 | 8,364 |
| street | 143,486 | 179,433 | 618,701 | 2,832 | 8,364 |
| street-relief | 126,773 | 144,591 | 583,859 | 2,615 | 3,416 |

- exact 只合并同一块内坐标完全相同的建筑顶点，减少 70.33%。保留原面顶点顺序和材质。索引拓扑发生变化，导入和 Chaos 烘焙也可能自行焊接，不能将源顶点减少量换算成内存收益。
- street 额外忽略高处普通水平屋顶。保护范围取本块及周围八块的最高地面再加 5 m。邻块缺失或被裁切时保留所有面。只处理朝上、三个角均严格高于保护范围的 roof 三角形。
- street-relief 也对地标测绘屋面应用高度和朝向规则。制图脚本的 relief 将测绘顶面标为 landmark，立墙标为 stone。若生成规则变化，须先复核分类。原最重块 SK_-28_-7 包含 6,820 个地标屋面三角形。仅裁普通屋顶对该块没有帮助，加入地标试验后该块降至 2,434，新的最重块为 SK_-27_-12。全区三角形数减少 8.73%，单块最大值下降 59.16%。
- 两个街面版本只适用于限制高度的步行查询。高处存在缺口，不能用于屋顶行走、飞行、远距离射线、全局相机碰撞等。地面 439,268 个三角形和所有立墙均保留。未增加封口面。三个版本分别运行两次，输出逐字节一致，写后回读核对地面及每个保留面的坐标、次序与材质，复核每个删除面的资格和来源。每份文件保留原始数据署名及来源摘要。

输入目录需有 manifest.json 和相应 SK 分块，输出目录必须尚不存在且在输入目录之外。每行命令输出一份 CSV 统计。以 collision-manifest.json 存在为生成完成标记，使用前比对源文件和候选文件哈希。地图更新后重新生成。

```sh
python3 scripts/kensington_collision.py "$BAYSWATER" --out tmp/k-exact
python3 scripts/kensington_collision.py "$BAYSWATER" --out tmp/k-street --street
python3 scripts/kensington_collision.py "$BAYSWATER" --out tmp/k-relief --street --relief
```

在独立关卡验证前保留 exact 作为参照。先测地标密集区、庭院、门洞、地块接缝和相邻高差的胶囊扫掠与地面射线，确认步行与相机使用的查询通道。再对照烘焙碰撞大小、分区驻留、构建物理状态耗时、工作集和帧时间。尚无该区的 UE 运行结果。

### 肯辛顿行人碰撞包 v1

**只供肯辛顿普通行人查询。** `reports/Kensington-pedestrian-v1.zip` 基于制图分支 `ec7bcdb` 的 Bayswater 导出、场景 `8b89c100` 和前一节的 street-relief。压缩包是独立的离线数据，未接入 UE 或提交到 Git。SHA-256 为 `63a45ceabc956ea7dc56c30dbe0f394225d77c2f815d20083ff25853a7dd38cd`。既有 PlaneWalk 地图和碰撞保持原样。制图时保留原视觉模型。新包的 370 个 tiles 分块应整体替代上一版肯辛顿候选，叠加旧地面会封住地铁站并恢复水面碰撞。

| 文件 | 数量 | 用途 |
| --- | ---: | --- |
| tiles/*.json | 370 块 | 保留 street-relief 建筑。对 SK_-29_-10 和 SK_-28_-10 用 excavation.json 替换地面，分别开挖 1,530.63 和 1,060.20 平方米。所有块剔除 water 面。 |
| layers/custom.json | 159 | 按 11 个 OSM ID 记录定制主体、门洞、拱廊、塔楼、纪念碑主体及雕塑。站房西墙按两个楼梯口断开。 |
| layers/station.json | 203 | 楼梯坡面、双静态扶梯、通道、闸机、站内座椅、上下层站台、轨道侧和切口边界。 |
| layers/landmarks.json | 188 | 博物馆台阶、拱门支柱、花池、地面石基和入口，Imperial 门廊、Sherfield 柱列与桥面、桥栏。 |
| layers/furniture.json | 3,035 | 2,395 个树干、356 张长椅、56 根灯柱或路桩、139 处店面、18 段栏杆、14 辆车、1 座电话亭及其他设施。 |
| layers/shore.json | 1,308 | 对 7,550 个水面三角形的边去重，保留外边界。桥下限高。 |

**坐标和流送。** manifest.json 含署名、原点、输入摘要、每个分块与各层的 SHA-256，以及 schema。源数据采用局部东、北、AOD 高程，单位为米。UE 的 XYZ 为北、东、高程各乘 100，交换轴后需反转三角形绕序。各层的 index 将地块映射到 shapes 的零起始下标。物体跨界时会被多个相邻地块引用，加载时对层名和下标去重，最后一个引用卸载时才释放。分块索引包含 16 cm 的边缘裕量。不可把每个基本体直接当作一个常驻 Actor。

- 2,241 个 box 使用底面中心、全尺寸、源坐标系绕 Z 轴逆时针弧度。2,526 个 cylinder 使用底面中心、半径与高度。作为阻挡体使用。
- 126 个 deck 是可行走四边形，按 012、023 拆面，不向下挤出。坡面替代楼梯踏步。需要保留既有地面与上下层的高程差。
- `paths.json` 保留四条地面路径和五条站内路径。博物馆只覆盖外侧到门前，未虚构室内通道。Science Museum 的古典柱身在制图模型中从 8.29 m 起，行人层只加入近地石基、门侧和门槛。静态扶梯不驱动玩家，轨道不可进入。门洞按行人可通行处理，未模拟开门逻辑。不得把本包用作屋顶、飞行或相机碰撞。

**离线复核。** [检查器](../scripts/check_kensington_pedestrian.py)重读压缩包，验证索引、每个输入分块、地面坐标和面序、建筑删面条件及岸线。按行人半径 15 cm、脚上方 30–178 cm 的保守柱体和 28.03 cm 迈步限制检查，采样间隔不大于 10 cm。35 条线双向共 79,808 个样点，未发现断面、超限台阶或阻挡。另有 29 个应被阻挡的探针通过。五条站内路线单程 4,194 点，最高地面偏差 8.04 mm。路线外的局部检查包含南北贯穿拱廊的三条平行线、五个闸机间隙、第二道扶梯、桥面、博物馆、Queen’s Tower 和 Imperial。保留 Science Museum 的外侧浅台阶后，这两个门槛处的最大相邻落脚差从 26.17 cm 降到 13.50 cm。全组最大值为 14.64 cm，出现在桥面外侧返程。详见[逐线检查结果](benchmarks/kensington-pedestrian.csv)。这些是离线近似检查。还需在独立关卡用实际角色、扫掠、接缝和分区卸载测试，并比较分层开关前后的物理状态创建、工作集与帧时间。

**重建。** 从仓库根目录运行。BAYSWATER 指向含 SouthKen.blend、分块和相关 JSON 的制图导出。输出文件必须是新名字。Blender 使用 5.2.1，Python 生成器只用标准库。已有上版压缩包时可直接使用其中的 street-relief 目录。若没有，可先运行上一节最后一条命令，将生成目录命名为 `street-relief` 并以此目录名打进 ZIP。ID、门洞、地标尺寸和部分站内几何与本次制图脚本布局绑定。模型改变后重新导出并对照源脚本审查，不要直接套用旧站房坐标。

```sh
mkdir -p tmp/pedestrian
/Applications/Blender.app/Contents/MacOS/Blender --background --factory-startup --disable-autoexec "$BAYSWATER/SouthKen.blend" -t 3 --python-exit-code 1 --python scripts/kensington_placements.py -- "$PWD/tmp/pedestrian/placements.json"
python3 scripts/kensington_pedestrian.py "$BAYSWATER" reports/Kensington-proxies.zip tmp/pedestrian/placements.json tmp/pedestrian/walk.zip
python3 scripts/check_kensington_pedestrian.py tmp/pedestrian/walk.zip --source "$BAYSWATER" --csv tmp/pedestrian/check.csv
python3 -m unittest discover -s scripts -p 'test_*.py'
```

### 单独追踪 14 个碰撞网格

**提前请求这 14 个网格，显著缩短了路线 11 两格的加载时间，同时把一部分帧时间和内存开销移到了前面。** 在 RTX 4060 Laptop 8 GB、32 GB RAM 上运行 Win64 Shipping 探测程序 `3b949a35`，使用 1.0 的烘焙资源。沿用上文分区试验的 1080p、DX12、DLSS Quality、无帧生成、离屏、无声、6 个逻辑处理器、25% CPU 配额和隔离配置。起点 208 m，速度 3 m/s，路线长度 80 m。没有替换碰撞几何或重新烘焙场景。

[11 轮原始统计](benchmarks/shipping-mesh-trace.csv)按执行顺序排列。Prime 为首次预热，WatchA 曾自动降额一次，用 WatchD 补跑。两者均保留记录，排除在下表外。每组 3 次热运行，共 31,089 个有效测量帧。早段为第 7.9–13.5 秒，原卡点为第 21–24 秒。全程最慢取三轮最大值，其余取各轮中位数。分区耗时从两格首次进入 Loading 到两格均进入 LoadedNotVisible，按四位小数的记录计算。工作集增量使用第 22 到 23.5 秒的采样。

| 组别 | 早段峰值 ms | 原卡点峰值 ms | 分区耗时 ms | 工作集增量 MiB | FPS | P99 ms | 全程最慢 ms | 显存 / 工作集峰值 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Watch 原样观察 | 9.73 | 13.67 | 214.2 | +113.81 | 129.63 | 9.47 | 17.04 | 3671 / 2320 |
| Burst 集中请求 | 12.25 | 10.02 | 6.1 | +0.32 | 129.63 | 9.39 | 13.62 | 3705 / 2265 |
| Paced 逐个请求 | 11.40 | 9.99 | 7.2 | +0.14 | 129.66 | 9.51 | 18.40 | 3703 / 2330 |

- 分区起点均在 22.4505–22.4564 秒。原样观察组的三次局部峰值均与分区加载相交，提前请求的六次均落在加载区间外。只取与加载相交的帧，峰值中位数分别为 13.67、7.84、8.76 ms。各轮原卡点峰值帧均无 GC 完成或关卡加入事件。11 轮中 14 个网格运行时读取的 LOD0 三角形和顶点数逐项匹配资产表。
- 原样观察的三轮峰值帧中，从上一帧 Tick 采样到帧末为 8.11–16.26 ms，同次标记从提交到渲染线程执行为 8.07–16.26 ms。WatchD 两个时间均约 16.26 ms，GPU 读数 7.35 ms。渲染队列等待值得进一步查，但标记无法分离资源上传、渲染同步、操作系统调度和驱动等待。未复现上轮预热组的 42.06 ms，不能据此解释全部长帧或认定为 PSO。
- [42 个单独请求](benchmarks/shipping-mesh-requests.csv)中，Walk_n005_p002 和 Walk_n004_p002 的完成观察耗时中位数最长，分别为 52.36 和 51.79 ms。请求期间仍在连续出帧，42 个区间内最慢帧为 11.46 ms。PacedC 全程最慢帧 18.40 ms 在第 0.48 秒，早于首次请求。九轮共 2 帧超过 16.67 ms，超过 33.33、50 和 100 ms 的均为 0 帧。各轮通过地面和阻挡检查，贴图池未记录超预算，没有逐帧比较画面。
- 原样观察的三轮在原卡点本地显存均增加 32 MiB。主动请求的六轮中有五轮在较早的区间就增加了 32–33 MiB。原卡点工作集增加量缩小，不能当成全程节省。全程 FPS 和 P99 接近，未证明稳定减少峰值内存。保留默认策略。下一步优先检查上述两块大网格的物理和渲染数据建立过程，再用带任务与渲染追踪的包区分帧末等待。若推广预取，还要验证急转、回头和取消时的驻留上限。

#### 资产与实验方法

[资产表](benchmarks/walk-meshes.csv)按六次编辑器等待集合，从 1.0 Meshes 包的 UE 注册表标签和 Scene 包的外部 Actor 引用生成。[ForgeGeometry.cpp](../Thames/Source/ThamesForge/ForgeGeometry.cpp) 为步行网格生成双面三角面碰撞，使用 `CTF_UseComplexAsSimple`。14 个资产均匹配独立的 Pedestrian 查询碰撞 Actor。源资产合计 425,891 个三角形、774,185 个顶点。按 UE 5.8 的 StaticMesh.cpp，PhysicsSize 来自 BodySetup 的 EstimatedTotal。14 个资产合计 23.61 MiB，最大的 7 个占 91.4%。全包 3,656 个 W_ 资产共 7,317,068 个三角形，PhysicsSize 之和为 406.69 MiB。实际驻留集随流送变化，不能把标签总和当成进程内存或节省量。

[探测代码](../Thames/Source/Thames/ThamesMeshProbe.h)只在批量测试显式传入 `-THMeshProbe` 时启用。三组都保留原有碰撞、激活和流送源。第 5、18、24.5 秒在游戏线程查找对象，最后一次读取 LOD0 几何计数。meshes.csv 的 present_mask 低三位按时间顺序记录可解析且已完成加载标记检查的对象。预期 Watch 为 4，主动请求组为 6。没有通过一致性检查的运行不能直接比较。

| 参数 | 第 8 秒起的行为 |
| --- | --- |
| Watch | 仅观察，分区正常触发 |
| Burst | 在同一帧分别提交全部异步请求 |
| Paced | 每次只提交一个，前一个请求完成且距上次提交至少 350 ms 后再提交 |

主动请求保留到测试结束。完成时间为游戏线程第一次观察到句柄完成的时刻，精度受帧率影响。手动中止或离开关卡时释放句柄，未完成请求可取消。实验没有后台直接访问 UObject 的回调。渲染命令只共享单次时间戳，测试不强制同步渲染线程。样本上限为 16,384 条，记录在测量结束后写入磁盘。没有改变日常游玩时的缓存或常驻对象。

#### 帧时间的读法

每帧在角色 Tick 末尾采样。markers.csv 将相邻 Tick 之间的区间分成三段，基于本机 UE 5.8.4 LaunchEngineLoop.cpp 中的 OnEndFrame 和 OnBeginFrame。三段含线程等待、调度以及探测本身的开销。

- `tail_ms` 从上一次采样到上一帧 OnEndFrame。
- `between_ms` 从上一帧 OnEndFrame 到本帧 OnBeginFrame。
- `head_ms` 从本帧 OnBeginFrame 到当前采样，包括引擎时间步更新和部分游戏逻辑。
- `rt_lag_ms` 为上一采样点提交的标记等待渲染线程执行的时间，`rt_interval_ms` 为相邻标记在渲染线程上的执行时间差。它们可以和以上三段重叠。标记不等待 GPU 或定位具体的资源初始化函数。

工作集、本地显存和提交量在 7 到 13.5 秒、22 到 23.5 秒、7 到 23.5 秒取差值。每个端点取到达该时刻的第一条记录，内存采样约每 311 ms 刷新。跨区间还存在其他资源加载、回收和分配器保留，差值不能视为单个对象的内存。

#### 复核与重跑

在仓库根目录按下面的命令只读检查源资产，输出应与资产表一致。读取器只接受 1.0 所用的静态网格 ASCII 标签布局。

```sh
python3 scripts/walk_assets.py packages/PlaneWalk-Meshes-1.0.zip packages/PlaneWalk-Scene-1.0.zip
python3 -m unittest discover -s scripts -p 'test_*.py'
```

先编译含探测代码的 Windows 程序，按独立包步骤准备 Stage 和专用配置目录。下面的 `$Stage` 和 `$UserDir` 需要指向已准备好的暂存包名与隔离目录。每次使用新 Run 名。脚本在运行前根据资产表写入 walk-meshes.txt，不能同时启用 WalkProbe 或 LegacyStreaming。复核时保留同一目录的 launch.json、finish.json、frames.csv、cells.csv、meshes.csv 和 markers.csv，usage.json 可选。

```powershell
.\scripts\bench1080.ps1 -Stage $Stage -UserDir $UserDir -Walk Route11 -MeshProbe Watch -Run WatchA
.\scripts\bench1080.ps1 -Stage $Stage -UserDir $UserDir -Walk Route11 -MeshProbe Burst -Run BurstA
.\scripts\bench1080.ps1 -Stage $Stage -UserDir $UserDir -Walk Route11 -MeshProbe Paced -Run PacedA
python scripts/mesh_trace.py captures/WatchA captures/BurstA captures/PacedA
python scripts/mesh_trace.py --per-mesh captures/PacedA
```

### 增量可达性试验

[单轮 Increment1 与三轮 Base](benchmarks/shipping-gc-probe.csv)使用同一 Shipping 程序和原有流送源。仅在隔离配置中把 `gc.AllowIncrementalReachability` 从 0 改为 1，时间预算设置为 0.002 秒。回收间隔保持 20 秒。以下时间从计量器启动计算，包含测量前的等待和预热。

- Base 在 6.80–7.33 秒进入测量，每轮记录 976–979 次关卡状态变化，均无 LoadedNotVisible 回到 Loading 的记录。Increment1 在 24.98 秒才进入测量。步行段 3,385 帧全部记录到流送繁忙，51.64 秒内没有观察到配对的 GC 完成回调。Walker 等待 19 秒后允许继续，走完路线与流送完成是两个独立条件。
- Increment1 共计 104,252 次状态变化。记录上限为 16,384 行，末行在第 18.898 秒，另有 87,868 次未保留。已记录的 7,809 次回退集中在 Urban 的 (−1,−1)、(−2,−1)、(−1,0) 和 Pedestrian 的 (−1,−1)，与前述两格不同。这是状态切换次数，无法据此计算实际读盘次数。
- 仅一次异常样本，排除在加载时序和 GC 耗时比较之外。未确定 GC 是否持续处于挂起状态。暂不启用该选项。后续应记录 GC 开始、挂起与完成，以及这些关卡重新请求的原因。

### 复测分区事件

按下文的独立包复测步骤传入相同的 `-Stage` 和隔离的 `-UserDir`。默认组在 `bench1080.ps1` 加 `-CellEvents`，另两组分别加 `-WalkProbe 16`、`-WalkProbe 181`，自动开启事件记录。使用全新 Run 名。长路线将 UE 参数 `-THMetres=80` 替换为 `-THMetres=110`。测试结束才写入 cells.csv。回放分析需要同一目录中的 launch.json、finish.json、frames.csv、cells.csv，usage.json 可选。时间比较拒绝有丢失或重复加载的记录，`--gc-check` 单独统计已保留的事件。

```sh
python3 scripts/probe_walk.py captures/Base1 captures/Wide1 captures/Narrow1
python3 scripts/probe_walk.py --gc-check captures/Base1 captures/Base2 captures/Increment1 captures/Base3
python3 scripts/model_walk_probe.py packages/PlaneWalk-Scene-1.0.zip --step-ms 25
```

### 复核方法

在保留原始记录的机器上运行。不同日志组分别读取。后两项可按对应 CSV 的 run 列选取全部目录。脚本只读检查场景包，无需解压或启动 UE。

```sh
python3 scripts/hitch_diagnosis.py editor captures/Control1080 captures/Index1080 captures/LegacyA captures/StagedA captures/StagedB captures/StagedC --scene packages/PlaneWalk-Scene-1.0.zip
python3 scripts/hitch_diagnosis.py streaming captures/LatestShortB captures/FinalTurnsA
python3 scripts/hitch_diagnosis.py gc captures/FinalShortC captures/AcrossA
python3 -m unittest discover -s scripts -p 'test_*.py'
```

## 首次准备

```powershell
$env:LONDON_UE_ENGINE = '<健康工作盘上的 UE_5.8 安装目录>\Engine'
.\scripts\prime_registry.ps1
```

在新机器、重装资源包或文件索引失效后执行一次。脚本用无界面的完整编辑器打开空场景，检查 PlaneWalk 并让编辑器退出时写索引。查看 logs/prime_registry.log 和 Thames/Intermediate/CachedAssetRegistry。UE 5.8.4 在本机用 Python commandlet 只写了目录缓存，直接运行编辑器 -game 也未生成完整文件索引。应以**下一次启动**的 NumCachedFiles 和 NumUncachedFiles 判断实际命中。建索引时间单独记，不计入后续启动。索引、派生数据、驱动管线库各自独立，预建索引不能消除首次着色器编译。

## 对照实验

```powershell
.\scripts\bench1080.ps1 -Run First
.\scripts\bench1080.ps1 -Run WarmA
.\scripts\bench1080.ps1 -Run OldA -LegacyStreaming
.\scripts\bench1080.ps1 -Run WarmB
python scripts/bench1080.py captures/First captures/WarmA captures/OldA captures/WarmB
python scripts/test_bench1080.py
```

每次使用新名称。用 Python 3.11 或更新版本汇总。运行时固定 DX12 离屏、无声音、HUD 开启、画质 0、天气 3、DLSS Quality、关闭帧生成。输出为 1920 × 1080，本机内部渲染为 1281 × 721。路线 11 从 208 米处开始，预热 5 秒，以 300 cm/s 步行 80 米。脚本检查实际输出、画质、DLSS、路线、地面和采样完整性。仅 phase=1 参与统计，FPS 按总帧数除以总时长，P99 用最近秩法，gt50 和 gt100 按严格大于计数。显存和工作集约每 311 ms 采样。launch_to_ready_s 从脚本启动到 THAMES_READY，meter_to_ready_s 从游戏内计时器启动算起。二者起点不同。

- -LegacyStreaming 仅关闭步行时的分区分段激活与前瞻距离调整，其余代码和缓存不变。-BufferedClips 让编辑器改用原有的整文件读入路径。
- 独立包用 scripts/package.ps1 指定 -MapName PlaneWalk -Config Development 和新 -Stage 名称，随后将相同的 -Stage 交给 bench1080.ps1。单独记录首轮和复跑，不与编辑器结果合并。
- 跟踪引擎日志的 Creating Pipeline Library 和 Serializing Pipeline Library。读回库只说明存在可用缓存，无法证明所有 PSO 都命中。独立包另查 ShaderPipelineCache 保存、下次打开及运行时编译日志。不要复制其他显卡的驱动缓存。
- 追踪尖峰可用 trial.ps1 的 -FullTrace 和相同参数另跑，查看 Unreal Insights 中游戏线程、文件 I/O、分区激活、GC 和 PSO 时间线。带追踪的结果不混入基准。

## 这次修改

原工程已使用 World Partition。相机附近保留完整激活，步行时先激活前瞻距离的 40% 处，更远和身后只请求 Loaded。速度控制平滑的前瞻距离，传送时重置。摄影、飞行和乘坐保留原方式。人物、交通模型优先处理进入显示距离的组，再按距离预取，每帧最多发 12 个请求。预取只占前 4 个名额，已有 12 个未完成请求时暂停预取。队列不跨帧持有对象，过期和退出时取消句柄。尚未加入逐物体遮挡预测或生成新的 HLOD。

线程池只读取和解析 Lights.json，在主线程取得结果后创建对象。静态灯具候选按 64 米移动余量筛选，保留移动灯、特殊远景灯和原有精确判定。编辑器对松散的 Circulation.bin 尝试只读映射，关闭时先释放视图再释放文件，失败或打包时走普通读取。小地图不再触发完整图集的图库读取，首次打开完整地图仍需加载。

## 编辑器实测记录

RTX 4060 Laptop 8 GB、32 GB RAM、UE 5.8.4。原版为 c8775dd。下表启动耗时从本地时间日志头到 UTC 的 THAMES_READY，换算 UTC+8，精度约 1 秒。前五轮直接调用 UE，最后一轮使用脚本，另带 NoVSync 和英语等选项。

| 顺序及条件 | 约就绪秒数 | FPS | P99 ms | 最长 ms | 超过 100 ms | 峰值显存 / 工作集 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 原版 | 121 | 99.4 | 22.60 | 364.98 | 2 | 3870 / 7263 |
| 原版，仅目录缓存 | 109 | 101.2 | 19.51 | 114.77 | 1 | 3901 / 7170 |
| 新版，首建管线库 | 63 | 92.3 | 43.22 | 161.59 | 2 | 3836 / 6869 |
| 新版，热缓存 B | 28 | 102.9 | 12.23 | 48.36 | 0 | 3932 / 7542 |
| 新版，热缓存切回旧分区 | 27 | 102.3 | 12.29 | 97.47 | 0 | 3900 / 7497 |
| 新版，热缓存 C | 30 | 102.9 | 12.31 | 51.78 | 0 | 3836 / 6919 |

索引命中从 0/36040 到 36040/36040，热运行读回 5026 KiB 管线库。步行约 22.5 秒处是可重复的长帧位置。三轮新策略在 21–24 秒窗口的峰值为 48–52 ms，旧策略为 97–115 ms。峰值内存没有稳定下降。首建管线库一轮有明显回退，需继续追踪。缓存和代码同时改变，无法据此单独归因启动差异。六轮无地面缺失、受阻或纹理流送预算超额，不能推断其余路线或长时间游玩也没有问题。

## 路线 11 长帧复核

在保留原始采集的机器上运行 `python3 scripts/bench1080.py captures/{Control1080,Index1080,LegacyA,StagedA,StagedB,StagedC}`（zsh）。检查 D3D12 初始化日志。输出 windows 按首个 phase=1 样本归零，first10 为 [0,10)，after10 从 10 秒起，s21_24 为 [21,24)，最后一项和 after10 重叠。legacy_flag 只表示提供了开关，原版没有该开关。

| 编辑器轮次 | 前 10 秒 P99 ms | 此后 P99 ms | 21–24 秒峰值帧号 | 时刻 s | 相机 X / Y cm | 峰值 ms |
|---|---:|---:|---:|---:|---:|---:|
| Control1080 | 19.30 | 23.04 | 4036 | 22.935 | -15749 / -32460 | 100.69 |
| Index1080 | 23.15 | 19.33 | 3885 | 22.635 | -15767 / -32460 | 114.77 |
| LegacyA | 11.78 | 12.39 | 3183 | 22.437 | -15826 / -32461 | 97.47 |
| StagedA | 74.31 | 23.23 | 3910 | 22.844 | -15716 / -32460 | 47.81 |
| StagedB | 12.67 | 12.14 | 3221 | 22.558 | -15790 / -32461 | 48.36 |
| StagedC | 12.36 | 12.31 | 3264 | 22.576 | -15784 / -32461 | 51.78 |

StagedA 前 10 秒占 121/145 个超 20 ms 帧和全部 18 个超 50 ms 帧。第 2329 帧（6.860 秒）间隔 161.59 ms，下一行 gt_ms 为 162.08。B/C 在 21–24 秒峰值下一行分别只有 6.01/6.63 ms，LegacyA 为 51.50 ms。Meter 在角色 Tick 取相邻采样间隔，同时读取引擎线程计数，二者未严格同步。wp_busy 步行时按约 115 ms 轮询，cells/visible 约 311 ms 更新。不能据此确定阻塞点。按 THAMES_START 至 THAMES_COMPLETE 统计，A/B/C 各有 96 条 Waiting on static mesh，条数没有体现等待时长。没有 PSO 编译耗时证据。

先确认健康盘能容纳引擎、插件、项目、DDC、Zen、临时文件和输出，并核对所有写入路径。重编后单独执行 `.\scripts\bench1080.ps1 -Run TraceWalk -FullTrace`，旧策略另取新名称加 -LegacyStreaming，独立包另加 -Stage。确认生成 Thames.utrace。traced 表示请求了追踪，排除这些轮次后再对比性能。按本轮 CSV 帧号找 Thames hitch 书签（超 20 ms 区间终点），向前检查文件读取、GC、分区激活、管线创建和线程等待，核对 Thames_CheckStreaming、Thames_MemoryAndLevels、Thames_RegisterGroup 的实际耗时。另用同一路段画面检查建筑、人物和灯光缺失，地面检查无法覆盖这些问题。

## 独立 Development 包对照

2026-12-19，源码 e403b82，UE 5.8.4，Windows，RTX 4060 Laptop 8 GB，32 GB RAM。临时副本使用 PlaneWalk 1.0、工程插件、独立 DDC 和 Zen。编译时传入 -NoUBA -NoUBALocal。初次两核 Cook 在距离场构建阶段手动结束，保留本次构建数据，补入同一机器已有的缺失缓存文件（LegacyDIST、LegacyCARD 和 Content）。以 -CoreLimit=8 重跑并按系统负载约束进程，完成 15,534 个包，BuildCookRun 成功，归档 4,232,386,536 字节。构建缓存和运行时管线缓存分开管理。

按本文固定的路线 11 配置运行独立 Thames.exe。逐帧核对输出 1920×1080、内部 1281×721，DX12、DLSS Quality、无帧生成。就绪时间使用 launch.json 至 THAMES_READY。步行时目标 CPU 亲和性为 6 个逻辑处理器（掩码 0x555）。首轮启动过程中触发限载，后续从启动即约束，首轮启动耗时与后续轮次存在此差别。游戏、操作系统和驱动缓存没有统一清空。首轮代表新包第一次启动，未获得彻底冷机数据。

| Dev11 后缀 | 条件 | 就绪 s | FPS | P99 ms | 最长 ms | >50 / >100 ms | 显存 / 工作集峰值 MiB | 21–24 s 峰值 ms |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| first | 新包首次 | 17.01 | 91.0 | 22.42 | 90.83 | 2 / 0 | 3732 / 2973 | 25.57 |
| warm | 热缓存 | 9.87 | 102.3 | 11.84 | 14.55 | 0 / 0 | 3780 / 2882 | 14.55 |
| legacy | 热缓存旧分区开关 | 9.66 | 102.0 | 12.01 | 14.75 | 0 / 0 | 3774 / 2901 | 13.59 |
| repeat | 热缓存复测 | 9.44 | 101.8 | 11.94 | 14.18 | 0 / 0 | 3778 / 2908 | 13.06 |
| noUE | 仅保留 D3D 库 | 9.24 | 101.8 | 11.93 | 13.36 | 0 / 0 | 3773 / 2870 | 13.25 |
| noD3D | 仅保留 UE 用户缓存 | 9.50 | 101.1 | 12.11 | 15.41 | 0 / 0 | 3741 / 2862 | 14.31 |
| neither | 两个文件均移开 | 9.62 | 101.7 | 11.94 | 13.41 | 0 / 0 | 3773 / 2887 | 12.94 |
| restored | 两个文件均还原 | 9.63 | 101.7 | 11.87 | 13.66 | 0 / 0 | 3776 / 2893 | 13.66 |

在已热机器上，额外四轮各从同一份临时包 Saved 文件备份选择性恢复 D3DDriverByteCodeBlob*.ushaderprecache 与 Thames_PCD3D_SM6.upipelinecache。各条件单次，系统与显卡驱动全局缓存未动。日志证实 noD3D、neither 重新创建管线库，noD3D、restored 打开 120 条 UE 用户记录。移开这两个文件不足以复现首轮差异。首轮就绪前有至少 250 次 PSO 创建卡顿记录，步行第 1.806、1.985 秒的两次超 50 ms 帧没有同步的 PSO 耗时证据。下一步优先在新环境跟踪启动至行走前 3 秒，区分 PSO、I/O 和线程等待。一次 Legacy 对照不足以判断分段激活在独立包的净收益。

八轮均正常退出，无地面缺失、受阻、采样到的纹理预算超额或步行期静态网格等待日志。独立截图通过 THVantage 按 StagedB 的 0、5.5、6.86、21.9、22.55、23.2、26 秒相机位置和朝向，90° 视场，停稳后抽查。七张未见明显缺地面、缺整片建筑或默认材质。无法据此排除运动中的瞬时缺失。

复算时使用 `python3 scripts/bench1080.py captures/Dev11{first,warm,legacy,repeat,noUE,noD3D,neither,restored}`（zsh）。runtime 与 configuration 分开读取，编辑器也可标为 Development。pre_ready_pso_hitches_min 是就绪前累计日志的最大值，缺记录返回 null。user_pso_entries 仅统计用户缓存打开日志，new_library 标记是否见到新建日志，walk_mesh_wait_logs 是测量段等待日志条数。原始采集、日志及汇总在本地 captures/ 和 reports/，不随 Git 分发。

## 灯光缓存对照

上轮独立包从 `THAMES_PREMISES` 到第一次 `THAMES_GLAZING` 间隔 474–917 ms。这段还包括人行道、钟楼和橱窗资源等工作，不能直接用作灯光耗时。现在 Cook 将灯具分类、变换和橱窗面板写入带版本、源文件 CRC 和载荷 CRC 的缓存。游戏仍读取源文件验证有效性。后台任务只持有值数据，提前退出时不会访问已销毁的场景对象。移动挂点、渲染目标与运行时灯光仍在游戏线程处理。

按 [BUILD.md](BUILD.md) 重新编译编辑器，在同一个 Development 包中运行下面的实验。保留系统和驱动缓存。第一轮单列，之后按 JSON、缓存、缓存、JSON、JSON、缓存顺序运行三对，再补缓存、JSON 一对。每轮退出后至少间隔 10 秒。用新的 Stage 和 Run 名称避免覆盖已有记录。

```powershell
.\scripts\package.ps1 -Stage Dev11 -MapName PlaneWalk -Config Development -Cores 6 -Jobs 2
$names = 'First','JsonA','BinA','BinB','JsonB','JsonC','BinC','BinD','JsonD'
foreach ($name in $names) {
    .\scripts\bench1080.ps1 -Stage Dev11 -Run "Lights$name" -JsonLights:($name -like 'Json*')
    if ($LASTEXITCODE) { throw "Failed Lights$name" }
    Start-Sleep -Seconds 10
}
$dirs = $names | ForEach-Object { "captures/Lights$_" }
python scripts/bench1080.py $dirs
```

`-JsonLights` 传入 `-THJsonLights`。两组都用新的后台加载代码，区别是是否强制从 JSON 构建灯具描述。核对就绪前的 `THAMES_LIGHT_LOAD`，默认组应为 `source=binary`，强制组应为 `source=json`。自动回退不能算作缓存命中。`light_worker_ms` 是后台任务内部的墙钟时间，`light_wait_ms` 是游戏线程取结果时的等待，二者可能重叠，不能相加。

### 同包实测结果

UE 5.8.4 Win64 Development，RTX 4060 Laptop 8 GB、32 GB 内存。沿用上方 1080p 离屏路线 11 参数，游戏可用 6 个逻辑线程，遇高负载时下调。独立包首轮新建了管线库，保留了机器已有的全局缓存。A、B、C 三对后另跑了两组定点截图，再补 D 对。

| 运行顺序 | 后台 ms | 游戏线程等待 ms | 启动至就绪 s | 游戏内就绪 s | P99 ms | 最长 ms | 21–24 s 峰值 ms | 峰值显存 / 工作集 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 首轮缓存 | 159.3 | <0.01 | 11.64 | 1.87 | 11.61 | 14.71 | 13.14 | 3773 / 2876 |
| JSON A | 713.2 | 626.6 | 9.35 | 2.31 | 11.64 | 14.79 | 13.09 | 3773 / 2842 |
| 缓存 A | 299.3 | 213.4 | 8.41 | 1.85 | 13.30 | 17.71 | 15.36 | 3839 / 2855 |
| 缓存 B | 131.1 | 64.5 | 8.33 | 1.63 | 11.41 | 12.56 | 11.95 | 3709 / 2876 |
| JSON B | 875.3 | 808.6 | 9.00 | 2.39 | 11.53 | 13.26 | 13.26 | 3741 / 2932 |
| JSON C | 757.9 | 692.8 | 8.95 | 2.23 | 11.53 | 12.87 | 12.87 | 3773 / 2879 |
| 缓存 C | 68.3 | <0.01 | 8.05 | 1.53 | 11.49 | 14.87 | 12.84 | 3709 / 2883 |
| 缓存 D | 24.6 | <0.01 | 8.36 | 1.49 | 11.32 | 14.53 | 14.53 | 3709 / 2919 |
| JSON D | 613.7 | 550.3 | 9.14 | 2.28 | 11.46 | 14.11 | 13.58 | 3714 / 2894 |

四对热运行的后台耗时中位数从 735.5 ms 降至 99.7 ms，游戏线程等待从 659.7 ms 降至 32.2 ms。启动至就绪的组内中位数从 9.07 s 降到约 8.35 s，配对分别节省 0.94、0.67、0.90、0.78 s。启动总时间包含其他工作，不能把全部差值归给灯光。缓存 A 在步行约 8 秒时短时降至 2 个逻辑线程，就绪时仍为 6 个。保留这一轮并补测了未触发限载的 D 对。热运行 P99 中位数为 JSON 11.53 ms、缓存 11.45 ms，样本不足以判断步行流畅度有改善。

九轮共 25,179 个测量帧，每轮超过 50 / 100 ms 均为 0 / 0。地面检查、路线、帧生成关闭、内部 1281 × 721 和输出 1920 × 1080 均通过，未采到纹理预算超额。显存与工作集只覆盖步行采样，无法据此推断启动峰值。首轮没有复现之前的早段长帧，本实验无法确认全冷启动耗时或 PSO 的因果关系。

缓存增加 7,334,936 字节未压缩数据，保留 10,436,374 字节的源 JSON。Cook 验证了编解码往返。独立读取缓存并对照原始场景包，38,194 个灯具的变换、分类、光源参数和轨道以及 5,486 个橱窗面板均一致。另有 9 个游戏运行时钟楼灯，九轮均报告 38,203 盏灯和相同的两次候选数 453、467。在上轮七个机位分别停稳 2 秒后对照截图，各对 RGB 通道平均绝对差为 0.19–0.91（满量程 255）。未见明显缺失，未覆盖其他天气或运动时的瞬时变化。

另在独立的编辑器工程副本中执行了四次 `-game` 短跑。移走缓存、翻转偏移 4 的源 CRC 字节、翻转偏移 42 的载荷字节时均使用 JSON，后两种记录了无效缓存警告。恢复原文件后命中二进制缓存。四次均正常退出且数量相符，不计入独立包结果。

### 下一步测量

四次缓存热运行，启动至进入 PlaneWalk 的 LoadMap（`launch_to_loadmap_s`）中位数为 4.71 s。其中从创建 D3D12 RHI 的日志到 Game Engine Initialized（`rhi_to_engine_s`）为 3.88 s。LoadMap 本身（`map_s`）为 1.79 s，完成后至就绪（`after_loadmap_s`）为 1.69 s。各区间分别取中位数，前两个区间嵌套。下一轮从进程启动开始录制 Insights，分开检查驱动、插件初始化、磁盘读取和线程等待。现有 `-FullTrace` 在角色启动后才开启，覆盖不了这段时间。日志间隔只用于选择跟踪区间。

本地结果可用 `python3 scripts/bench1080.py captures/Lights{First,JsonA,BinA,BinB,JsonB,JsonC,BinC,BinD,JsonD}`（zsh）复算。汇总在 `reports/Lights-1080p.csv` 和 `reports/Lights-1080p.jsonl`，定点机位和截图对比在 `reports/Lights-cameras.csv` 和 `reports/Lights-views.csv`，采集和构建日志的校验清单在 `reports/Lights-sha256.json`。这些本机文件不随 Git 分发。

## Shipping 启动器对照

使用 [v1.0.0](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0) 原始 Win64 两卷和 `36d7525` 的 Win64 Shipping 构建。两卷和合并文件均按 [BUILD.md](BUILD.md) 与仓库校验值验证。从同一磁盘分别启动根目录 `雾岸伦敦.exe` 和 `Thames.exe`，工作目录为各自的游戏根目录，均不传参数。计时起点在调用启动器前，未包括资源管理器处理鼠标双击的时间。

同一 Windows 11 桌面、RTX 4060 Laptop、32 GB 内存，程序可用全部 24 个逻辑线程。两个独立测试配置都设为 1920 × 1080、无边框、步行画质、DLSS Quality、关帧生成，保留音频、欢迎界面和小地图。核对了保存配置、实际窗口尺寸和 Shipping 进程。画质选项以配置为准，未在 Shipping 内部采样 GPU 计数器。全局系统和驱动缓存保留。原版测试配置此前因试调捕获工具启动过两次，优化版首轮为 10.61 秒，二者均不用于计算配对收益。另用出厂配置试启原版时切入独占全屏，未能连续采集画面。这里没有全冷数据。

使用 Windows Graphics Capture 仅读取本轮启动的前台游戏窗口。按本地单调时钟记录窗口可见、首个有内容的加载画面、首页第一项出现和确认后首个街景。将画面等比采样到宽 420 像素，在 `DrawWelcome` 的第一项金色按钮内部检查颜色。连续三帧确认后发送 Enter，以首帧为首页时刻。进入后发送短按 W，并复核加载页、菜单和漫游截图。首页前相邻采样间隔为 67–83 ms。此方法不能给出精确的首个可操作帧或全部纹理就绪时刻。

| 三对热运行的中位数 | 原版 1.0 | 性能分支 36d7525 |
| --- | ---: | ---: |
| 启动至游戏窗口 | 5.27 s | 5.31 s |
| 启动至加载画面 | 7.60 s | 7.85 s |
| 启动至首页 | 9.85 s | 9.52 s |
| 加载画面至首页 | 2.23 s | 1.66 s |
| Enter 至漫游街景 | 0.20 s | 0.20 s |

[逐轮记录](benchmarks/shipping-startup.csv)按实际顺序排列，`unpaired` 为配对前的独立记录。配对 7、8、9 交替先后顺序，首页分别提前 0.62、0.58、0.19 秒。各行独立取中位数。首页之前的大部分等待发生在第一张加载画面显示前，本次未证实这段提速。下一步对比引擎初始化、地图加载、角色首帧与界面资源读取。此处的可见首页与离屏路线 11 的 THAMES_READY 计时终点不同。

## Shipping 漫游与长帧

在 RTX 4060 Laptop 8 GB、32 GB RAM 上，用同一磁盘的两个 Win64 Shipping 包对比发行版 1.0 与性能分支 `36d7525`。游戏在 6 个逻辑处理器上运行，测试进程 CPU 配额 25%，保留系统和驱动缓存。以下均为离屏无声音、HUD 开启，按前文参数请求 DX12、1920 × 1080、DLSS Quality、关闭帧生成、画质 0、天气 3，预热 5 秒。离屏计时不含显示器呈现延迟。批处理不会像交互模式一样预载小地图。

[原始包与逐项诊断汇总](benchmarks/shipping-walk-baseline.csv)中 `request-only` 表示两个早期程序没有直接记录 DX12 和 DLSS 开关。已核对命令、1281 × 721 内部分辨率、1920 × 1080 输出和逐帧画质参数。后续 `runtime` 还要求实际 D3D12 接口和 DLSS 插件启用。每行是一次完整步行，工作集和 DXGI 本地显存约每 311 ms 采样一次，可能漏过短时峰值。

| 程序和路线 | FPS | P99 ms | 最慢 ms | 显存峰值 MiB | 工作集峰值 MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| 发行版 1.0，路线 11，80 m | 122.32 | 10.20 | 13.03 | 3767 | 2375 |
| 分支 36d7525，路线 11，80 m，A | 122.94 | 10.38 | 15.02 | 3703 | 2710 |
| 分支 36d7525，路线 11，80 m，B | 122.00 | 10.05 | 29.99 | 3768 | 2716 |
| 发行版 1.0，路线 11，354 m 转向 | 125.96 | 11.79 | 19.01 | 3869 | 2316 |
| 分支 36d7525，路线 11，354 m 转向 | 125.47 | 11.79 | 30.23 | 3808 | 2637 |

这五轮均无超过 50 ms 的帧。平均 FPS 和 P99 接近，分支工作集峰值偏高约 320–341 MiB。两个包的配置和烘焙内容也有差别，不能把差值归给某一项改动。

### 如何复测

在健康工作盘上准备好 Win64 Shipping 包。以下示例的 `Ship` 对应 `packages\Ship\Windows`，同一程序重复使用同一份测试配置，换程序时换一个目录。使用不同的采集名保存每一轮。

```powershell
$profileDir = Join-Path (Get-Location) 'tmp\ProfileQA_Walk'
.\scripts\bench1080.ps1 -Stage Ship -Run ShortA -Walk Route11 -UserDir $profileDir
.\scripts\bench1080.ps1 -Stage Ship -Run TurnsA -Walk Turns11 -UserDir $profileDir
.\scripts\bench1080.ps1 -Stage Ship -Run GardenA -Walk Garden15 -UserDir $profileDir
python scripts/walk_frames.py captures/ShortA captures/TurnsA captures/GardenA
python scripts/test_walk_frames.py
```

`Route11` 是固定的 208–288 m 区间。`Turns11` 从 24 m 走 354 m，每 9 秒转向。`Garden15` 从 270 m 走 109 m。这三组都以 300 cm/s 步行。脚本拒绝失败、缺地面、受阻、丢帧、分辨率不符和运行时配置不符的采集。旧程序显式加 `--allow-unverified` 才接受缺少整组新字段的记录。保留原有 `bench1080.py` 的引擎日志和就绪检查。这里仅比较 phase 1，P99 和 P99.9 取最近秩，16.67 和 33.33 ms 慢帧计数的精确阈值为 1000/60 和 1000/30 ms。

### 诊断记录

在同一份 `36d7525` 烘焙内容上增量编译 Shipping 主程序。仅在写逐帧文件时订阅当前世界关卡加入和移除完成事件，以及进程的 GC 前后回调。`levels_added`、`levels_removed`、`gc_count` 和 `gc_ms` 是相邻采样间的完成次数与 GC 回调区间总时长。异步加载和渲染工作可以跨帧，计数为零也可能有流送活动。

- 路线 11 的 InstrumentA 在步行约 13.79 s 记录到一次 3.32 ms 的 GC。在 22.49–22.66 s 出现 12–13 ms 帧，流送忙，但这些帧未记录到关卡切换完成或 GC。InstrumentLegacy 的最慢帧在约 22.33 s，耗时 21.19 ms，其前后有移除和加入。两轮不足以证明流送策略的净收益或确定 PSO 原因。
- 路线 15 从 1 m 开始、450 cm/s、每 13 秒转向的延长测试中，两版都在约 382.4 m 停止，地面检查各失败 34 次，已剔除。另从 352 m 以 300 cm/s 复现，首次失败点 382.514 m，向下射线命中 `Fin_Arbour_Walk_p002_p000_0`。实际高度 539.956 cm，路线 511.800 cm，相差 28.156 cm，超过 28.05 cm 限制，头顶探测无阻挡。未改碰撞和路线。
- Garden15 两轮正常场景为 44.77 和 44.24 FPS，P99 为 34.38 和 34.31 ms。临时隐藏植被为 64.80 FPS，关闭全部阴影为 61.58 FPS，关闭局部灯光和人车分别为 44.37 和 44.62 FPS。各开关只做单项诊断，开销有重叠，不能相加。关闭全部阴影使用临时诊断程序把 `r.ShadowQuality` 设为 0。正式程序不包含这个测试开关。

## 动画采样内存

`Circulation.bin` 仍为场景包原始 TCL2 格式。独立包验证头部、片段长度、偏移和总长度后，经 UFS 按轨读取。每条轨迹分别保存位移、四元数和缩放。常量只存一份，重复曲线先用 CRC 找候选，再比较长度和全部字节才共享。索引和临时数组在读取结束时释放，曲线随场景关闭释放。磁盘格式、动画时钟、插值和回放路径未变。编辑器对松散文件仍优先只读映射。

```powershell
.\scripts\bench1080.ps1 -Stage Ship -Run Verify -VerifyClips -UserDir $profileDir
.\scripts\bench1080.ps1 -Stage Ship -Run Compact -UserDir $profileDir
.\scripts\bench1080.ps1 -Stage Ship -Run Buffered -BufferedClips -UserDir $profileDir
python scripts/walk_frames.py captures/Verify captures/Compact captures/Buffered
```

`-VerifyClips` 强制使用紧凑布局，在释放每条源轨迹前，按游戏取样路径逐个核对全部 10 个浮点数的原始字节，核验轮单列。`-BufferedClips` 使用旧布局。两个开关互斥。PlaneWalk 的 Shipping 诊断程序在花园测试中核对了 841 条轨迹的全部 2,823,743 个样本。原始文件为 112,966,548 字节，紧凑曲线与索引数组的分配量为 70,849,064 字节，从 107.73 降到 67.57 MiB。两者都不含共同的轨迹元数据、加载临时空间和分配器外部开销。进程工作集还包含引擎、资源缓存和驱动分配，单次实测波动可以大于这 40.17 MiB。

## 漫游植被和内存的配对结果

这组对比以性能分支 `36d7525` 为基线，采用同一份 PlaneWalk Shipping 烘焙资源、两个独立配置目录，交替替换测试副本中的 Shipping 主程序。候选程序没有重新烘焙地图、贴图或材质。用独立目录的 `Engine.ini` 覆盖旧包内的驱动缓存开关，并从程序中读回开关值。后续从仓库打包时，`DefaultEngine.ini` 直接包含这一改动。运行环境、画质和测量规则见上面的 Shipping 漫游章节。没有清空系统或显卡驱动全局缓存。

[逐轮记录](benchmarks/shipping-gameplay.csv)含程序 SHA-256、测量帧数、分位数、峰值位置、计数器、进程工作集、提交量和 DXGI 显存。Base 为原有分支，Final 为候选。每条路线每版各三轮。每列取三轮中位数，最慢一列取三轮中的最坏值，慢帧次数跨三轮相加。各行总帧数不同。两组的正式运行均未触发动态限载。

| 区间与程序 | FPS | P99 ms | 最慢 ms | 超过 33.33 / 50 / 100 ms | 显存峰值 MiB | 工作集峰值 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 路线 11，80 m，Base | 121.32 | 10.16 | 41.71 | 1 / 0 / 0 | 3768 | 2716 |
| 路线 11，80 m，Final | 129.71 | 9.34 | 129.82 | 1 / 1 / 1 | 3708 | 2231 |
| 路线 15，109 m，Base | 44.21 | 34.57 | 40.85 | 205 / 0 / 0 | 3736 | 2411 |
| 路线 15，109 m，Final | 57.81 | 22.08 | 32.50 | 0 / 0 / 0 | 3641 | 1997 |

花园平均 FPS 提高约 31%，P99 降低约 36%。在候选程序内单独使用 `-THLegacyVegetation` 恢复原植被距离和投影设置，得到 44.14 FPS、P99 34.67 ms。路线 11 短途的平均 FPS 和 P99 也改善了，但最坏情况变差。FinalShortC 在步行约 15.02 s 出现 129.82 ms 长帧，游戏线程 128.67 ms，GC 回调区间 127.93 ms，GPU 6.79 ms。GC 区间包含等待，尚未分解这次异常。FinalShortA/B 最慢分别为 20.27 和 29.66 ms，发生在 22.5 s 附近，GC 计数为零，渲染线程计时升高。这里不能断言周期性长帧已经消失。

另测两轮 354 m 转向，分别为 136.79、137.21 FPS，P99 为 9.69、9.67 ms。共 32,334 帧，最慢 14.60 ms。原分支此前一轮为 125.47 FPS、P99 11.79 ms、最慢 30.23 ms。转向测试与前表的交替短途分开统计。

### 距离、画面和显存

- 只在漫游画质调整。树木仍保留远景几何和投影，原风动范围超过 56 m 的树木改为 56 m。Detail 层里使用 M_Leaf 且至多混用 M_Solid 的实例组，草坪 Blades 和 Meadow 的最远绘制距离为 35 m，其余为 52 m，风动分别到 15 和 20 m。保留原有更短的绘制距离和未设上限的组。虚拟阴影贴图的风动额外层数从 3 改为 2。摄影模式恢复原组件值。只保存组件弱引用，每个新载入区域在现有场景轮询中应用，切画质时立即重查。
- `bench1080.ps1 -LegacyVegetation` 可以在同一程序内做植被对照。全程保留灯光和人车。临时将 Nanite 流送池从 448 减至 256 MiB 时，花园的内部几何质量系数均值从 0.843 降至 0.311。保留了 448 MiB。额外开启 Nanite 阴影异步光栅化与 HZB 异步计算也未得到稳定收益。
- [12 个机位的 RGB 对照](benchmarks/shipping-views.csv)使用路线 15 的位置、相同天气、78° 视角、`-THStill` 和 2 秒停稳。SceneRefB 是未改距离的重复拍摄。SceneMix 和 SceneMild 是两组试验参数，FinalScene 对应上表候选。按机位平均，任一颜色通道差异超过 32/255 的像素，重复拍摄为 0.045%，候选为 0.295%。远处细小植物和树影有差异，静帧不能排除移动时的细节跳变。
- 天气预览纹理只在首次打开设置时上传。24 MiB 原图已经在内存中，首次打开不需重新读盘。UE 5.8 的 CreateTransient 带初始数据时会立即上传，现改为先填充 CPU 侧 mip 并设置采样参数，避免重复上传。验证轮漫游的 sky_texture 为 0，设置截图为 1。内置 THPanelQA 通过了画质切换、天气、拍照、地图等操作。首次打开后纹理保留。前表显存为整组改动的合计，无法把全部差值归给预览图。

### 驱动管线库

[同一诊断程序的开关对照](benchmarks/shipping-driver-cache.csv)在路线 11 保留 UE 预缓存、用户 PSO 记录和保存，只切换额外的 D3D12 驱动管线库。三轮开启、四轮关闭的工作集峰值中位数分别为 2659、2279 MiB，提交量峰值为 6376、6027 MiB，平均 FPS 为 122.08、121.61，P99 为 10.09、10.18 ms。单轮最慢帧的中位数分别为 13.64 和 23.04 ms。在 354 m 转向中，开启和关闭的最慢帧分别为 28.58 和 19.50 ms。关闭驱动管线库可降低这台机器的内存占用，未证实能减少卡顿。PsoOff 两轮只关闭 UE 记录和保存，工作集仍在 2664–2683 MiB。

对旧烘焙内容复测时，可在测试用 `-UserDir` 下的 `Saved/Config/Windows/Engine.ini` 中设置 `[SystemSettings]` 下的 `D3D12.PSO.DriverOptimizedDiskCache=0` 或 `1`，分别使用独立目录。检查 `finish.json` 的 `driver_cache`、`pso_log`、`pso_save`。这里仅覆盖热机，并未测定重装、全冷驱动缓存或其他显卡的首次开销。

### GC 与往返检查

主对照使用 SHA-256 前缀 `58e5b9eb` 的程序。随后只在 ThamesMeter.cpp 和 ThamesTest.cpp 补充了 GC 观测，重编为 `1dfb888a`，未改动植被、动画、纹理或缓存策略。后续采集在 `frames.csv` 追加 `gc_pre_ms`、`gc_reach_ms`、`gc_post_ms`。三个区间由 PreGarbageCollect、GarbageCollectStarted、PostReachabilityAnalysis、PostGarbageCollect 四个回调分隔。可达性分析区间包含前置清理和线程等待。数值记录在回收完成后的采样行，不能视为独占 CPU 时间，也不能把后测的占比套到前面 129.82 ms 的长帧上。

```powershell
.\scripts\bench1080.ps1 -Stage Ship -Run AcrossA -Walk Across15 -UserDir $profileDir
python scripts/walk_frames.py captures/AcrossA
python scripts/walk_frames.py --gc-events captures/AcrossA
```

路线 15 从 1 m 出发，以 450 cm/s 行走，超过 377 m 后折返，每 13 秒转向，全程 740 m，避开已知高度不匹配点。脚本确认有去程和返程，单独统计这条压力路线。首轮用原先的 6 个逻辑处理器与 25% 进程配额，平均 105.85 FPS、P99 20.87 ms、最慢 32.86 ms。17,407 帧中无超过 50 ms 的帧。第一次 GC 区间 30.55 ms，其中从回收开始到可达性分析结束为 28.73 ms，后续七次总区间分别为 4.90、3.84、3.47、2.84、3.86、3.16、8.00 ms。

[往返和短路线逐轮结果](benchmarks/shipping-gc-walks.csv)及 [26 次 GC 明细](benchmarks/shipping-gc.csv)分开保存。`--gc-events` 每行对应一个发生回收的采样区间，`time` 从第一条测量记录起算，`count` 表示完成次数，`complete` 表示分段之和是否与总时长吻合。明细的 `cap` 以万分之一计，逐轮表的 `cap_pct` 以百分比计。测试进程的配额从 25% 放宽到 50% 时，仍使用同样 6 个逻辑处理器。配额是上限。对照只控制测试进程配额，没有改变整机供电或系统设置。

| 740 m 往返，每项一轮 | FPS | P99 ms | 最慢 ms | 超过 33.33 / 50 / 100 ms | 显存峰值 MiB | 工作集峰值 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 36d7525，50% | 99.66 | 27.86 | 43.22 | 47 / 0 / 0 | 3868 | 2514 |
| 9990421，50% | 105.87 | 20.77 | 31.97 | 0 / 0 / 0 | 3803 | 2211 |
| 9990421，25% | 105.85 | 20.87 | 32.86 | 0 / 0 / 0 | 3777 | 2082 |

使用 25% 配额，短路线 GcA/B/C 的 GC 回调区间为 3.82–5.12 ms。只在独立测试配置中将 `gc.AllowParallelGC` 设为 0，SerialA/B 为 8.48 和 8.44 ms。放宽到 50% 后，QuotaA/B 的并行结果为 3.23 和 3.02 ms，QuotaSerialA/B 为 7.96 和 8.85 ms。QuotaC 触发了一次动态限载，保留原记录，单独排除。正式程序保留并行 GC。两轮往返均记录到约 20 s 一次的回收。首轮最大的 GC 区间为 30.55 ms，第二轮为 6.77 ms，样本不足以证明配额导致偶发长帧。

QuotaA/B 都在步行约 22.52 s 出现本轮最慢帧，分别为 32.11 和 36.68 ms。渲染线程计时分别为 22.81 和 26.27 ms，GPU 约 7.3 ms，当帧没有 GC。部分采集的下一次内存采样还显示已加载关卡数上升，已显示关卡数未变。仍需用 Unreal Insights 将异步加载、渲染资源初始化和线程等待对齐后才能定位具体任务。
