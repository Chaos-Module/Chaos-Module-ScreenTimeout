# Chaos-Module-ScreenTimeout

独立Apache-2.0原生Cube模块，ID `screen_timeout`，对应旧功能 `CH-DISPLAY-002`。
通过公开Chaos SDK读取配置中的熄屏毫秒数，再按旧版规则整除1000显示秒数。
不读取临时常亮会话合成后的有效时间；业务不含固件地址、系统私有结构或LVGL实现。

## 本次范围与设计

Figma「自动熄屏秒数」44:892 / 内容44:899：

- 固定页头及返回按钮，标题中心向右14px，时钟保持居中。
- 当前值：InfoCard，(6,92)，324×112，32px标题、28px灰色数值。
- 修改秒数：ActionCard，(6,216)，324×106，两卡间距12px，圆角36。
- 用户确认自定义仅占位，因此沿用设计文字“修改秒数”，无事件、弹窗、跳转或设置写入。
- 没有预设档位、键盘、周期轮询、配置写入或注入恢复。本轮不宣称旧版编辑与持久化已迁移。

页面全部通过宿主row/configure_page调用Chaos-UI-Components。组件库补充通用标题偏移，
页面只声明内容、布局与生命周期。每次进入读取当前配置，读取失败显示“不可用”。
激活、渲染、无效事件和停用均不会修改系统设置或磁盘文件。

## 构建与验证

在Core中执行 `python3 build.py --all --approve-cube all`，随两目标安装器内置，默认启用。
入口为主页“工具 → 更多 → 自动熄屏秒数”。两目标分别编译和校验，不复用跨固件机器码。
独立模块测试使用对应版本的SDK头文件：

```sh
clang -Wall -Wextra -Werror -I /path/to/Chaos-Core/sdk/include src/main.c tests/module.c -o /tmp/screen-timeout-test
/tmp/screen-timeout-test
```

宿主可选表需56字节（52偏移为get_screen_timeout_ms），可选UI布局表需52字节。
旧表不越界访问；不具备读取能力时显示不可用。详细ABI和原始AP探针在Core文档与测试中。
本轮主机、静态产物、ARM模型分别验证；物理熄屏时序和真机触控待验收。

本仓库当前仅在本地创建，通过Git Submodule纳入Core。远端尚未发布，正式分发前需配置可获取远端。


2026-12-11：通过公共数字输入会话接入纯数字九宫格。确认才应用，返回取消，空值、
超范围和溢出输入保留原设置。键盘模块自身增加“数字测试”；业务页面与按键均由共享组件绘制。
