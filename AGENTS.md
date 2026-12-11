# Chaos-Module-ScreenTimeout

继承 Core AGENTS.md 的 Apache-2.0、精确目标、独立业务仓、ABI及小粒度提交要求。
采用原生CBA1 C Cube包，源码src/main.c，不创建空Rust crate。
所有控件必须经公开Cube SDK使用Chaos-UI-Components；禁止固件地址和私有LVGL。
按Figma44:892展示当前值和修改秒数。用户明确自定义仅占位，不绑定操作，不读写配置或更改系统值。
新宿主能力检查size后再用。先提交子仓库，再更新Core gitlink；真机与主机验证分开记录。

2026-12-11用户新授权：自定义/修改秒数通过公共纯数字键盘输入并应用，替代此前占位要求。业务只通过SDK读取结果和调用系统设置，全部UI继续使用共享组件。
