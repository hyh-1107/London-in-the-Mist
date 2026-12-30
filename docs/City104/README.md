# City 104 · 城市生活

从南岸进入桥北街区，走过临河商铺，再从地铁站回到河边。本次整合了橙区、角色、城市活动、骑行和手机，所有玩法都在同一个 Windows 版本里。

## 更新内容

- **步行和交通**。人的活动、鸟群和道路交通按玩家所在位置分区启用，近处保留自行车与行人、车辆和路边设施的接触。部分店铺和公共设施有对应的日常动作。
- **角色与视角**。开局可选八种预设并调整脸部。步行、跑步和骑车有第一人称身体表现，跑步时减小手臂遮挡。
- **骑行**。可自由骑行或参加十条路线的比赛。换挡、转向、台阶、路口避让和专用视角都有独立处理。
- **识景和相机**。手机提供 92 处实景照片与来源。识别结果取决于站位和朝向。打开相机后可以切焦段、开网格、定时和回看照片。

## 安装与验收

需要 64 位 Windows 10 或 11、支持 DirectX 12 的显卡及配套驱动。DLSS 与帧生成取决于硬件。若启动时缺少 Microsoft Visual C++ 运行库，可使用包内的 `Support\VC_redist.x64.exe`。

五个编号分卷放同一目录，用 7-Zip 直接解压第一卷即可。也可以在仓库根目录用 PowerShell 合并。下面的示例假定分卷在下载文件夹中。

```powershell
.\scripts\Join-City104.ps1 -Directory "$HOME\Downloads"
```

脚本逐卷检查 SHA-256，再校验完整 ZIP，保留已有文件。若只有完整 ZIP，直接用 Windows 解压。查看[校验清单](SHA256SUMS-city104.txt)和[操作指南](Guide.txt)。

| 项目 | 记录 |
| --- | --- |
| 完整 ZIP | 9,000,512,605 字节 |
| 解压 | 81 个文件，11,510,584,555 字节 |
| 游戏目录 | 先启动最外层的 `雾岸伦敦.exe`，保持 `Game`、`Credits`、`Support` 的结构 |
| 玩家档案 | 第一次启动时在同级创建 `Player`。退出游戏后再备份，不随分享包分发 |
| 本机验证 | 五卷合并后完整解压，逐文件核对。在带中文和空格的路径从启动器进入选角和街区，切换视角并返回 |

开发机的十条赛事记录覆盖 229 道计时门。不同机器可能出现不同表现。高速骑行、转身和跨区仍可能引发短时帧率波动。首次加载可能需要等待。所有地点仅供游戏探索。

## 工程范围

主分支在早期可编辑版本的基础上同步以下内容。

- `Thames/Thames.uproject`、`Thames/Source`、`Thames/Config`、Windows 图标与目标文件。使用 Unreal Engine 5.8。运行时模块为 `Runway` 和 `Thames`，编辑器导入模块为 `ThamesForge`。
- 地图入口为 `/Game/Thames/Maps/Borough103GMilesVegaGreenQuays`。需匹配的地图、外部 Actor、角色、材质、城市资源、Atlas100 数据和 DLSS / Streamline 插件。运行版中的烹饪资源用于游玩。仅克隆仓库无法在编辑器里打开这张地图。
- `distribution/City104/Launch104.cpp` 是独立的 Windows 入口，调用游戏自带的 Unreal 启动程序，指定独立存档目录。使用安装了 Windows SDK 的 Visual Studio 2022 x64 Native Tools 命令提示符，在仓库根执行 `distribution\City104\BuildLauncher.cmd`，得到 `build\Launcher104\Launch104.exe`。放进分享目录时使用名称 `雾岸伦敦.exe`。
- 旧的资产制作脚本和说明与 [v1.0.0](https://github.com/hyh-1107/London-in-the-Mist/tree/v1.0.0) 一起使用。City 104 不包含本机工具链、未公开的工程资源、测试截图、个人存档或日志。

引擎、运行库、字体、地理数据和照片各有许可条款。见[署名](Credits.txt)及发行包内的 `Credits` 和 `Game/Thames/Content/Atlas100/Photographs104.html`。
