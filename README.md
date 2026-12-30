# 雾岸伦敦 · London in the Mist

**City 104　城市生活**　·　Windows x64　·　单人探索　·　简体中文

从金禧步行桥走下河岸，沿滑铁卢桥方向看看亮灯的橱窗。人行道上有人等车，店里有人挑货。想认出对岸的建筑，拿出手机对准它，翻一翻现实中的照片。天色暗下来，可以骑车过桥，或者搭一班地铁回去。

**[下载 Windows 试玩版](https://github.com/hyh-1107/London-in-the-Mist/releases)**　·　[按键与安装](docs/City104/Guide.txt)　·　[文件校验](docs/City104/SHA256SUMS-city104.txt)　·　[更新说明](docs/City104/README.md)

## 下载后怎么打开

1. 在发行页找到 **City 104**，下载 `London-in-the-Mist-City104-Win64.zip.001` 到 `.005` 五个分卷。共 **9.00 GB**。GitHub 自动附加的 Source code 只含源文件。
2. 把五卷放在同一文件夹，保留原名。用 [7-Zip](https://www.7-zip.org/) 打开 `.001`，一次解压到可写目录。游戏本体解压约 **11.51 GB**，建议下载前预留 24 GB。
3. 双击最外层的 **雾岸伦敦.exe**。第一次启动会在游戏旁创建独立的 `Player` 文件夹。更新时请解压到新目录，保留自己原来的存档。

收到好友发来的完整 `.zip` 可以直接解压。需要用 Windows 自带工具时，先用[合并脚本](scripts/Join-City104.ps1)把五卷合成一个 ZIP。合并期间需额外 9.00 GB 空间。无需安装虚幻编辑器。

## 这一版可以做什么

| 玩法 | 入门 |
| --- | --- |
| 城区漫游 | 用 **M** 找路，**E** 进店或互动，**V** 切换人称。**Esc** 里可以更改天气与画质。 |
| 选择角色 | 在八种造型中挑一个，再调脸型。第一人称向下能看到身体，骑车时能看到车把和脚踏动作。 |
| 骑行与飞行 | **B** 在室外上下自行车，**Q / E** 换挡，**Shift** 加速。用 **Tab** 切换骑行或飞行镜头，**F** 起飞或下落。 |
| 随身手机 | **O** 打开，**7** 识景，识别成功后用 **Enter** 看实景、**I** 看出处。相机支持定时和多焦段，手机里也有三个小游戏。 |

本作是独立制作的伦敦城市漫游游戏。建筑、街道和天气包含艺术还原，请勿用于现实导航。快速转身或跨区时可能短暂掉帧，个别角色衣物在近距离仍有穿插。

## 源码与历史版本

当前主分支包含 [City 104 的 UE 5.8 C++ 源码](Thames/Source)、[配置](Thames/Config)与[分享版启动器](distribution/City104/Launch104.cpp)。新地图的编辑器资源、原始素材、引擎和第三方插件不随本次源码提交提供。仓库原有的建模与生成脚本保留供查阅，详见[构建范围](docs/City104/README.md#工程范围)。

要打开旧版可编辑地图，请使用配套的 [1.0 源码](https://github.com/hyh-1107/London-in-the-Mist/tree/v1.0.0)、[1.0 地图和 Blender 资源](https://github.com/hyh-1107/London-in-the-Mist/releases/tag/v1.0.0)与[旧版构建指南](https://github.com/hyh-1107/London-in-the-Mist/blob/v1.0.0/docs/BUILD.md)。旧地图与 City 104 的新代码需要不同的资源集。

## English

**City 104** is a single-player London exploration game for Windows x64 with a Simplified Chinese interface. Download all five numbered parts from [Releases](https://github.com/hyh-1107/London-in-the-Mist/releases). Open `.zip.001` in 7-Zip, extract the entire folder and launch **雾岸伦敦.exe**. A single full ZIP shared by a friend can be extracted directly. Saves live in the new `Player` folder beside the launcher. The current source snapshot omits editable city content and proprietary plugins.

---

© OpenStreetMap contributors · [ODbL](https://www.openstreetmap.org/copyright). Contains public sector information licensed under the [Open Government Licence v3.0](https://www.nationalarchives.gov.uk/doc/open-government-licence/version/3/). See [credits](docs/City104/Credits.txt) for people, data, sound and technology. Individual photograph credits are included in the game. Publication does not grant a general licence to the project or change the terms of third-party materials.
