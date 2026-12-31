# 雾岸伦敦 · London in the Mist

**City 105　街灯与光影**　·　Windows x64　·　单人探索　·　简体中文

[下载 City 105](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/city-105)　·　[按键与操作](docs/City105/Guide.txt)　·　[更新记录](docs/City105/README.md)　·　[校验文件](docs/City105/SHA256SUMS-city105.txt)

从西敏寺出发，迎着清晨的薄雾向河边走。等车流停下，穿过路口，在桥上回头看看议会大厦。把天气切到蓝调时刻或夜雨，沿岸的街灯会一盏盏亮起。喜欢骑行的话，按 **B** 上车，按 **N** 选条路线，和其他车手一起出发。

## 下载安装

1. 在上方发行页的 **Assets** 下载以 `London-in-the-Mist-City105-Win64.7z` 开头的 **.001 至 .004 全部四卷**，共 7.43 GB。将它们保存在同一个文件夹，保留原名。GitHub 自动附带的 Source code 只提供源文件。
2. 用 [7-Zip](https://www.7-zip.org/) 打开 **.001**，一次解压至可写目录。完整解压约 10.62 GB。若好友直接发来一个完整的 `.7z`，只需解压该文件。需要核对和合并分卷时可选用[合并脚本](scripts/Join-City105.ps1)。
3. 启动最外层的 **雾岸伦敦.exe**。首次运行会在同级创建 `Player` 文件夹。请在新文件夹中安装更新，保留自己的旧存档。

需要 Windows 10 或 11 x64、支持 DirectX 12 的显卡和相应的驱动。建议预留 23 GB 下载和解压。若先用脚本合并，需额外 7.43 GB。遇到缺少 VC 运行库的提示可运行 `Support\VC_redist.x64.exe`。

## 进入伦敦

| 想做的事 | 操作 |
| --- | --- |
| 看沿街风景 | **WASD** 移动，**Shift** 奔跑。按住前进可转头看两旁，重新按方向键或按住右键沿视线走。**V** 切换人称。 |
| 规划路线 | **M** 打开城市地图，**E** 互动或进店，地铁内 **Tab** 看线路。 |
| 选择角色 | 开场从八种造型中选择，再调脸型。第一人称低头能看见自己的身体和骑车的动作。 |
| 骑车或飞行 | **B** 上下车，**Q / E** 换挡，**Shift** 加速，**Tab** 更换跟随镜头。**F** 起飞或下落。 |
| 参加比赛 | **N** 选赛道，赛时 **N** 暂停，**Esc** 退赛。赛道清空普通道路交通，退出后恢复。 |
| 手机拍照 | **O** 打开手机，**7** 识景，识别后 **Enter** 查看实景、**I** 看来源。相机有定时和多焦段。 |
| 调整画面和声音 | **Esc → 环境与设置**。在「画质」切换四档预设或逐项调节，在「声音与操作」单独调骑行音量。 |

本作是独立制作的伦敦城市漫游游戏，地理与交通经过游戏化处理，不能用于现实导航。首次加载、快速转向和跨区时可能有短时帧率波动，部分衣物近看仍可能穿插。详见[版本说明与署名](docs/City105/README.md)。

## 工程与历史版本

本次同步了 [UE 5.8 源码](Thames/Source)、[配置](Thames/Config)和[分享版启动器](distribution/City105/Launch105.cpp)。编辑器地图资源、外部 Actor、建模原件和第三方插件需要单独准备。下载运行版即可直接游玩。参见[工程范围](docs/City105/README.md#工程范围)。

[City 104 发行页](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/city-104)　·　[早期可编辑版源码](https://github.com/hyh-1107/London-in-the-Mist/tree/v1.0.0)　·　[对应地图和 Blender 资源](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0)　·　[旧版构建指南](https://github.com/hyh-1107/London-in-the-Mist/blob/v1.0.0/docs/BUILD.md)

## English

City 105 is a single-player London exploration game for Windows x64 with a Simplified Chinese UI. Download all four volumes from the [release page](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/city-105), open `.7z.001` with 7-Zip and extract the entire folder. Run **雾岸伦敦.exe** next to the Game folder. Progress is stored in the local Player folder. The source snapshot requires additional editor assets and plugins.
