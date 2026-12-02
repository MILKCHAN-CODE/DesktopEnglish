# 🖥️ DesktopWord — 桌面单词

一个常驻 Windows 桌面的英语单词记忆工具，基于艾宾浩斯遗忘曲线科学复习。

<p align="center">
  <i>单词浮在桌面上，每次看桌面都能顺便背一个。</i>
</p>

## ✨ 功能

- **桌面常驻** — 单词浮在桌面右侧，位于所有窗口下方，不影响工作
- **可拖动** — 按住单词区域拖到任意位置，松手后记住，下次启动还在原处
- **多列显示** — 1~4 列，先排满一列再排右边一列；列数在设置里改
- **多词同时显示** — 1~20 个单词可自由配置；音标和释义过长会自动换行
- **分词库** — 考研、英语四级、英语六级三份词库分开，托盘菜单切换；各自的学习进度互不影响
- **定时刷新** — 可配置刷新间隔（默认 30 秒）
- **艾宾浩斯记忆法** — 1/2/4/7/15/30 天间隔科学复习
- **双击标记熟悉** — 双击已掌握的单词，永不再出现
- **悬停放大** — 鼠标悬停单词自动放大；可配置悬停时暂停计时
- **右键菜单** — 右键单词快速标记熟悉
- **词库管理** — 查看/筛选/标记词库中所有单词
- **自定义背景** — 支持透明背景或自定义图片 (PNG/JPG/BMP/GIF)
- **系统托盘** — 最小化到托盘，不占任务栏空间
- **导入词库** — 支持导入自定义 TXT 词库
- **学习进度持久化** — 退出后重启，熟悉的单词不再出现，学习进度继续
- **暗黑模式** — 跟随 Windows 系统主题自动切换

## 📸 截图

![桌面单词显示](screenshots/desktop.png)
![词库管理](screenshots/wordbank.png)
![设置](screenshots/settings.png)

## 🔧 构建

### 环境要求

- [w64devkit](https://github.com/skeeto/w64devkit)（推荐）或 MinGW-w64
- GNU Make
- Windows 10/11

MinGW.org 自带的命令是 `mingw32-make`，没有名为 `make` 的程序。w64devkit 里可以直接用 `make`。

### 编译

```bash
git clone https://github.com/MrPannnnnn/DesktopWord.git
cd DesktopWord
mingw32-make
```

编译产物：`DesktopWord.exe`。词库文本必须和 exe 放在同一目录，程序不附带额外 DLL。

### 运行

双击 `DesktopWord.exe`，或在桌面建一个指向它的快捷方式。工作目录无关紧要，词库按 exe 所在目录查找。

程序启动后会在右下角系统托盘显示图标。右击托盘图标打开菜单。默认打开考研词库。

## 📖 使用说明

| 操作 | 方式 |
|------|------|
| 拖动位置 | 按住单词区域拖动，松手即保存 |
| 标记熟悉 | 双击桌面上的单词，或右键 → 标记为熟悉 |
| 切换词库 | 右击托盘图标 → 切换词库 → 考研 / 英语四级 / 英语六级 |
| 打开设置 | 右击托盘图标 → 设置 |
| 列数、字号、每次词数 | 设置里的「显示列数」「每次单词数」「大字/小字字号」 |
| 导入词库 | 右击托盘图标 → 导入词库（追加进当前词库） |
| 词库管理 | 右击托盘图标 → 词库管理 |
| 查看统计 | 右击托盘图标 → 学习统计 |
| 显示/隐藏 | 左击托盘图标切换 |
| 退出程序 | 右击托盘图标 → 退出 |

## 📂 文件结构

```
DesktopWord/
├── main.c              # WinMain, 窗口过程, 事件处理
├── main.h              # 全局类型、常量、声明
├── word_store.c        # 词库加载、进度持久化
├── scheduler.c         # 艾宾浩斯调度算法
├── render.c            # GDI 文字渲染（ClearType + 阴影）
├── desktop_embed.c     # 桌面嵌入、窗口定位
├── tray.c              # 系统托盘
├── settings.c          # 设置对话框
├── word_bank.c         # 词库管理对话框
├── darkmode.c/h        # 暗黑模式支持
├── helpers.c           # 日期计算、路径工具
├── bg_image.cpp        # GDI+ 图片加载（C++，extern "C"）
├── resources.rc        # 嵌入 manifest（视觉样式）
├── DesktopWord.exe.manifest
├── kaoyan.txt          # 考研词汇（已去掉中考级别的简单词）
├── cet4.txt            # 大学英语四级
├── cet6.txt            # 大学英语六级（含与四级重合的词）
├── words.txt           # 早期示例词库，程序不再默认加载
├── Makefile
└── README.md
```

### 运行时生成的文件

每个词库各有一份进度，互不覆盖。

| 文件 | 说明 |
|------|------|
| `progress_kaoyan.dat` / `progress_cet4.dat` / `progress_cet6.dat` | 该词库的艾宾浩斯复习数据 |
| `familiar_kaoyan.dat` / `familiar_cet4.dat` / `familiar_cet6.dat` | 该词库里标记为熟悉的单词（UTF-8） |
| `%LOCALAPPDATA%\DesktopWord\settings.ini` | 刷新间隔、列数、字号、当前词库、窗口位置 |

## 📝 词库格式

当前使用的是 `kaoyan.txt`、`cet4.txt`、`cet6.txt`。每行一个单词：

```
单词|音标|释义
abandon|əˈbændən|v.放弃;抛弃
```

- 以 `#` 开头的行为注释
- 考研词库依据公开词典的考研标注，并去掉了中考级别的简单词
- 四级、六级按各自大纲收录，两份大纲本身有重合
- 导入功能把相同格式的外部词库追加进**当前正在使用**的那一份，重复单词不会再次导入
- 单个词库最多 10000 条

## 🛠️ 技术栈

- **语言**：C（Win32 API）+ 少量 C++（GDI+ 桥接）
- **图形**：GDI+ + UpdateLayeredWindow（每像素 alpha 透明）
- **编码**：全部 W 后缀 API，UTF-8/UTF-16 手动转换
- **构建**：GCC（MinGW / MinGW-w64）+ GNU Make
- **依赖**：仅系统 DLL（gdi32, gdiplus, comctl32, uxtheme, dwmapi）

## 📄 许可

MIT License
