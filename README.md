# XrayProtector

BDS + LeviLamina 原生 C++ 矿透保护模组。玩家挖到受保护矿石时，把附近同类矿石挪到别的承载方块上，原位置回填石头；玩家自己放置的方块有台账，不会被误判。

## 构建

```bash
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

产物在 `bin/x64/release/`：`XrayProtector/XrayProtector.dll` + `manifest.json`。

## 配置

`mods/XrayProtector/config.json`，首次启动自动生成：

| 字段 | 说明 |
|---|---|
| `enabled` | 总开关 |
| `radius` | 扫描半径，1..8 |
| `maxShift` | 单次最多挪几块，0..8 |
| `watched` | 受保护的矿石类型 |
| `fillers` | 允许落点的承载方块类型 |

## 命令

- `/xray status`：查看开关、半径、上限、保护矿石数
- `/xray reload`：重载配置

## 许可

MIT
