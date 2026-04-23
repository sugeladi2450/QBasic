# MiniBasic (GuiBasic)

一个基于 Qt Widgets 和 C++11 实现的 MiniBasic 图形解释器。项目支持在窗口界面中按行录入 BASIC 风格程序、从文本文件加载代码、执行程序，并实时展示运行结果、语句结构和表达式语法树。

这个项目很适合作为编译原理、程序设计方法或解释器课程作业的可视化演示版本：不仅能运行程序，还能看到每条语句的执行次数、变量使用情况，以及 `IF` 分支的真假统计。

## 功能特性

- 基于行号管理程序，自动按行号顺序执行。
- 支持在命令输入框中逐行录入代码。
- 支持从文本文件加载 MiniBasic 程序。
- 支持运行、清空、退出等交互命令。
- 支持整数表达式求值、括号、单目负号和幂运算。
- 支持显示语句树和表达式语法树。
- 支持统计语句执行次数、变量使用次数、`IF` 真/假分支命中次数。
- 内置常见运行时错误提示，例如未定义变量、除零、无效跳转和疑似死循环。

## 支持的语句

当前解释器支持以下 MiniBasic 语句：

- `REM`
- `LET`
- `PRINT`
- `INPUT`
- `GOTO`
- `IF ... THEN`
- `END`

支持的立即命令：

- `RUN`
- `CLEAR`
- `LOAD`
- `HELP`
- `QUIT`

说明：

- 行号范围限制为 `1` 到 `1000000`。
- 如果在命令输入框中只输入一个已有行号，该行会被删除。

## 表达式与语法规则

### 标识符

- 变量名必须以字母开头。
- 后续字符只能是字母或数字。
- 变量名不能与关键字重名，例如 `LET`、`PRINT`、`IF`、`GOTO` 等。

### 表达式

当前支持整数表达式，支持的运算符如下：

- `+`
- `-`
- `*`
- `/`
- `**`
- `(`
- `)`

优先级从高到低大致如下：

1. 括号
2. 幂运算 `**`，右结合
3. 乘除 `* /`
4. 加减 `+ -`

此外还支持单目负号，例如：

```basic
10 LET A = -5
20 LET B = 2 ** 3
30 LET C = (A + B) * 2
```

### 条件判断

`IF` 语句支持以下比较运算符：

- `=`
- `>`
- `<`

示例：

```basic
10 IF A > 10 THEN 100
```

## 图形界面说明

界面主要由以下几个区域组成：

- `代码区`：显示当前已经录入或加载的程序代码。
- `运行结果区`：显示 `PRINT` 输出以及运行时错误信息。
- `语句与语法树区`：显示每条语句的结构、执行统计和表达式树。
- `命令输入窗口`：用于直接输入行号程序或立即命令。
- `LOAD / RUN / CLEAR` 按钮：分别用于加载文件、执行程序和清空当前程序。

## 使用方式

### 方式一：在界面中逐行输入

在底部命令输入框中输入类似下面的内容：

```basic
10 INPUT n1
20 INPUT n2
30 LET total = n1 + n2
40 PRINT total
50 END
```

程序录入完成后，可以：

- 输入 `RUN` 执行程序
- 输入 `CLEAR` 清空程序
- 输入 `QUIT` 退出程序
- 输入 `HELP` 查看简单命令提示

### 方式二：加载文本文件

点击 `LOAD` 按钮，选择一个文本文件。文件格式要求为：

- 每一行以行号开头
- 行号后跟一条 MiniBasic 语句

仓库中提供了一个简单样例 [`example.txt`](./example.txt)：

```basic
10 REM Program to add two numbers
20 INPUT n1
30 INPUT n2
40 LET total = n1 + n2
50 PRINT total
60 END
```

加载后点击 `RUN` 即可执行。

## 构建与运行

### 环境要求

- Qt 5 或 Qt 6
- Qt Widgets 模块
- 支持 C++11 的编译器
- `qmake`

项目使用的是 Qt 的 `.pro` 工程文件，入口文件为 [`MiniBasic.pro`](./MiniBasic.pro)。

### 方式一：使用 Qt Creator

1. 用 Qt Creator 打开 [`MiniBasic.pro`](./MiniBasic.pro)。
2. 选择合适的 Kit，例如 MinGW 或 MSVC。
3. 点击构建并运行。

### 方式二：命令行构建

在项目根目录执行：

```powershell
qmake MiniBasic.pro
mingw32-make
```

如果你使用的是 MSVC 工具链，可将 `mingw32-make` 替换为 `nmake`；在 Linux/macOS 上通常可使用 `make`。

## 示例程序

下面是一个带条件跳转的示例：

```basic
10 REM Fibonacci
20 LET max = 100
30 LET n1 = 0
40 LET n2 = 1
50 IF n1 > max THEN 110
60 PRINT n1
70 LET n3 = n1 + n2
80 LET n1 = n2
90 LET n2 = n3
100 GOTO 50
110 END
```

这个程序可以用来观察：

- `PRINT` 的输出结果
- `IF` 语句真分支和假分支的命中次数
- `LET` 语句执行次数
- 变量在表达式中的使用次数

## 运行时错误与保护机制

当前版本对以下情况提供了报错或保护：

- 使用了未定义变量
- 出现除零
- `GOTO` 或 `IF THEN` 跳转到不存在的行号
- 程序执行步数超过 `1000000`，会被判定为疑似无限循环并终止
- 语法不合法时会弹出错误提示

## 项目结构

- [`main.cpp`](./main.cpp)：Qt 应用入口。
- [`mainwindow.h`](./mainwindow.h)：解释器核心数据结构声明，包括表达式、语句、上下文和主窗口类。
- [`mainwindow.cpp`](./mainwindow.cpp)：语法分析、表达式求值、语句执行、GUI 交互逻辑。
- [`mainwindow.ui`](./mainwindow.ui)：Qt Designer 设计的界面布局文件。
- [`m.txt`](./m.txt)：简单示例程序。
- [`y86-testcases`](./y86-testcases)：附带的若干文本样例文件。
