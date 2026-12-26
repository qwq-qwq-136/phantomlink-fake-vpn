# 幻连 VPN（演示版）· PhantomLink Fake VPN

> ## ⚠️⚠️⚠️ 严正声明 · READ THIS FIRST ⚠️⚠️⚠️
>
> **这是一个模拟程序。这不是一个 VPN。**
>
> 本仓库及其发布的可执行文件是一个**纯界面假程序**。它：
>
> - **不会连接任何服务器**——源码中没有任何 socket、WinHTTP、WinINet 或网络相关调用；
> - **不提供任何代理、隧道、加密通信或流量转发能力**；
> - **不能访问任何被限制的网站，不具备任何科学上网功能**；
> - 界面上显示的节点名称、国家地区、延迟、抖动、丢包、虚拟 IP、上下行速率、累计流量、在线时长、握手日志，**全部由本地随机数生成器与计时器凭空编造**，与实际网络状况**没有任何关系**；
> - 所谓"隧道已建立""加密协商成功"只是界面文字变化，**你的真实网络状态不会因此改变分毫**。
>
> **本项目仅用于 Win32 / GDI+ 界面编程练习与娱乐。** 阅读到这里，即视为你已明确知悉上述事实。
>
> **严禁**将本程序用于以下用途，由此产生的一切后果由使用者自行承担，本项目作者概不负责：
>
> 1. 冒充真实 VPN、伪装成具备网络穿透或加密能力的安全工具；
> 2. 欺骗、误导他人使其相信已经获得隐私保护或已"翻墙"成功；
> 3. 用于任何诈骗、售卖、引流、伪造截图取证等违法或侵权场景；
> 4. 规避所在机构、企业或地区的网络管理规定，或为违法行为提供虚假的"已加密"证据。
>
> 请勿移除程序内的"演示版 · 无任何真实网络功能"标识后重新分发。
> 若你需要真实的隐私保护或网络访问能力，请使用正规、合法、可审计的商用 VPN 服务。

---

一个**纯界面演示**的假 VPN 客户端：单文件、无安装包、**不含任何网络代码**。
所有节点、延迟、IP、速率、流量、日志都由本地随机数和计时器编造，只为还原一个"看起来很专业"的 VPN 界面。

> ⚠️ 本项目是界面编程练习 / 娱乐彩蛋，**不是**科学上网工具，不具备任何代理、隧道、加密通信能力。
> 请勿用于伪装成真实 VPN 从事误导或违法用途。

**下载体验版**：[Releases](https://github.com/qwq-qwq-136/phantomlink-fake-vpn/releases) → `PhantomLink-v1.0-win-x64.exe`（单文件、免安装，64 位 Windows 10 / 11）。
未签名 exe 首次运行会被 SmartScreen 提示"未知发布者"，属正常现象；可自行编译源码验证。

A Win32 + GDI+ self-drawn fake VPN client. **Zero network code.** Every number you see is fabricated locally.

**This is a simulation, not a VPN.** It cannot proxy, tunnel, encrypt, or bypass anything. Do not present it as a real VPN or use it to mislead anyone about their actual network or privacy status. See the notice above (Chinese) for the full disclaimer.

## 技术特点

- **单文件 C++**：`fake_vpn.cpp` 一个源文件（约 1400 行）画完整个程序
- **纯 Win32 + GDI+**：无框架、无控件、无 Qt / WinUI / .NET 依赖
- **全窗口自绘**：`WS_POPUP` 无边框窗口，所有按钮 / 滑块 / 标签页靠命中测试驱动
- **静态链接**（`/MT`）：编译出的 exe 拷给别人直接双击就能跑，不用装运行库
- **多尺寸图标原生绘制**：`makeicon.ps1` 逐尺寸绘制 logo 并组装 `.ico`，不从大图缩放

## 界面功能

| 标签页 | 内容 |
| --- | --- |
| 主页 | 连接球动画、实时速率曲线、延迟/抖动/丢包、快捷操作 |
| 节点 | 12 个虚构节点列表、负载条、滚轮滚动、随机推荐 |
| 协议 | 6 种协议、端口（支持键盘直接输入）、MTU 滑块、DNS 策略、混淆方式 |
| 设置 | 10 个功能开关、8 套预设主题、自定义配色（取色器实时推导整套颜色） |
| 日志 | 滚动日志、复制、上下翻页 |

其它细节：无边框窗口自绘标题栏与最小化/关闭、单实例互斥（重复启动只唤起已有窗口）、
端口框可直接键盘输入（回车确认 / Esc 取消 / 点框外自动确认）。

## 彩蛋

- **重新协商**：约 40% 概率握手到一半失败，界面变红提示 **「模拟节点已跑路」**，
  日志记一句"运维提着服务器连夜离场，只留你在原地转圈"。
- **轮换节点**：约 25% 概率跳出地球，随机落到 **月球 / 火星 / 水星 / 金星 / 地球回环 / 木星 / 土星 / 天王星 / 海王星**，
  延迟按真实光行时量级显示（自动换算成 分钟 / 小时），并附赠对应吐槽。
- **未连接守卫**：没连上时点"重新分配虚拟 IP"会被拒绝并提示先连接，按钮同时置灰。

## 构建

需要 **Visual Studio 2019/2022**（含 C++ 桌面开发工作负载）与 Windows SDK。

在「Developer Command Prompt for VS」中，于仓库根目录执行：

```bat
build.bat
```

产物为 `build\PhantomLink.exe`。若在普通命令行下运行，脚本会尝试用 `vswhere` 自动定位 VC 环境。

重新生成应用图标（可选，需要 PowerShell）：

```powershell
powershell -ExecutionPolicy Bypass -File makeicon.ps1
```

命令行等价于：

```
rc /fo build\app.res app.rc
cl /EHsc /O2 /MT /utf-8 /std:c++14 /W3 /Fe:build\PhantomLink.exe fake_vpn.cpp build\app.res ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib comdlg32.lib
```

## 文件说明

| 文件 | 作用 |
| --- | --- |
| `fake_vpn.cpp` | 全部源码（窗口、绘制、交互、彩蛋） |
| `app.rc` / `phantom.ico` | 应用图标资源 |
| `makeicon.ps1` / `makeicon_lib.ps1` | 逐尺寸绘制 logo 并组装多帧 `.ico` |
| `build.bat` | 一键构建脚本 |

## 隐私与安全

- 不发起任何网络请求，不读写注册表启动项，不写任何配置文件
- 仅使用 `user32 / gdi32 / gdiplus / shell32 / comdlg32`，剪贴板只在用户主动点击"复制"时使用
- 程序内多处印有"演示版 · 无任何真实网络功能"提示

## License

MIT

授权仅涵盖本仓库中的源代码与资源文件本身。**MIT 授权不构成任何暗示**：本程序不是 VPN、不具备网络能力，也不得被用于上文严正声明中列明的任何误导或违法用途。使用者需自行对使用行为负责。
