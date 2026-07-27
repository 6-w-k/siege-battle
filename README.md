# Siege Battle

程序设计基础课程设计：《围城大作战》。

这是从旧版作业迭代目录中整理出的最新版可运行代码。仓库当前只保留一个完整单文件实现：`main.cpp`。

## 游戏玩法

- 玩家 A（红色）：方向键控制移动。
- 玩家 B（蓝色）：`W`、`A`、`S`、`D` 控制移动。
- 离开自己的领地会自动绘制路径，回到自己的领地后完成圈地。
- 撞墙、撞障碍物、撞自己的路径或撞到对方路径都会失败。
- 绿色奖励方块提供短时间加速，黄色奖励方块会把当前路径实体化为领地。
- 游戏时间为 3 分钟，时间结束后按双方领地分数判定胜负，分数相同则平局。
- 游戏结束后按 `R` 重新开始，按 `Esc` 退出。

## 运行环境

项目使用 C/C++ 和 EasyX 图形库，建议在 Windows 下运行。

1. 安装 Visual Studio（勾选“使用 C++ 的桌面开发”）。
2. 安装 EasyX，并确保 `graphics.h` 和 `graphics.lib` 能被 Visual Studio 找到。
3. 新建一个空的 C++ 控制台项目，添加 `main.cpp`，然后生成并运行。

也可以在 Visual Studio Developer PowerShell 中尝试命令行编译：

```powershell
cl /EHsc /utf-8 main.cpp /link graphics.lib
```

如果提示找不到 `graphics.h` 或 `graphics.lib`，需要先检查 EasyX 是否安装成功，或在项目属性里配置包含目录和库目录。

## 仓库结构

```text
.
├── main.cpp
├── README.md
├── LICENSE
└── .gitignore
```
