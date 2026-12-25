# XrayProtector

BDS + LeviLamina 原生 C++ 矿透保护模组。玩家挖到受保护矿石时，把附近同类矿石挪到别的石头里，原位置回填石头；玩家自己放的方块有台账，不会被误判。

## 装

1. 服务端先装好 LeviLamina 26.60.x（BDS 1.26.60）
2. 解压 `XrayProtector-server-windows-x64.zip`，把 `XrayProtector/` 整个放进 `mods/`
3. 起服。第一次会在 `mods/XrayProtector/config.json` 写一份默认配置

```
mods/
└── XrayProtector/
    ├── XrayProtector.dll
    ├── manifest.json
    └── config.json      ← 第一次启动才有
```

日志里能看到 `XrayProtector 已启用` 和一行配置快照。

## 它怎么应对透视

透视靠的是客户端按区块读方块，挖到矿后马上看到还有哪里也藏着矿。这边的做法不是拦包，而是让「这块矿」下面没有第二块能顺着挖的线索：

1. 玩家挖掉一块受保护矿石（`watched` 里的类型）
2. 以这块矿为中心，扫 `radius` 范围内的方块
3. 找同类矿藏：类型和刚挖掉的一样、也在 `watched` 里
4. 找落点：`fillers` 里的石头/深板岩。优先挑六面里至少五面非空气的——埋在实心层里的石头，挪过去不会露出洞
5. 最多挪 `maxShift` 块，把落点改成矿，落点原来的方块拿来回填原格子（`fakeFill` 打开时）

于是挖掉一块，旁边还露头的同类矿会消失、变成石头；挖穿之后看到的还是普通石头。玩家自己放的方块会记进台账，挖到台账里记的位置直接跳过，不会被挪，也不会被当矿处理。

## 配置

`mods/XrayProtector/config.json`，改完 `/xray reload`。

| 键 | 默认 | 说明 |
| --- | --- | --- |
| `enabled` | `true` | 总开关 |
| `radius` | `4` | 扫描半径，钳到 1..8。半径 4 是 9×9×9 共 728 格 |
| `maxShift` | `2` | 单次最多挪几块，钳到 0..8。写 0 等于关掉搬运 |
| `fakeFill` | `false` | 关着只挪走矿，原格子留空；打开用落点同款方块回填 |
| `watched` | 钻石/绿宝石/金矿（含深板岩版）、远古残骸 | 受保护的矿石类型，条目必须带命名空间 |
| `fillers` | `minecraft:stone`、`minecraft:deepslate` | 允许当落点的承载方块 |

`watched` 和 `fillers` 写空会回退内置清单；缺命名空间的条目被忽略并在日志里提示。

## 命令

权限 `GameDirectors`，OP 和控制台能用。

| 命令 | 干什么 |
| --- | --- |
| `/xray status` | 开关、半径、单次上限、保护了几种矿石 |
| `/xray reload` | 重读 config.json |

## 已知的毛病

- **只认破坏方块那一下**。爆炸、命令清的方块不走这条路
- **只有同类矿会被挪**。挖钻石不挪金矿，各管各的
- **落点要够「实」**。周围全是洞或水，就找不到可藏的地方，这次不挪
- **自放方块台账在内存里**，最多记 8192 个位置，超了整表清空；重启也不保留，重启后玩家自己放的矿再被挖会被当成自然矿
- **不检测透视本身**。没有封禁、没有提示，只是把矿石挪走

## 自己编

要 Windows、xmake、clang-cl：

```
xmake f -y -p windows -a x64 -m release --toolchain=clang-cl
xmake -y
```

产物在 `bin/`，modpacker 打成 `XrayProtector/` 目录。

core 层不依赖 LeviLamina：

```
g++ -std=c++20 -Wall -Wextra -I src tests/core_tests.cpp src/core/*.cpp -o t && ./t
```

14 个断言，覆盖配置钳制、方块筛选、落点挑选和立方范围判断。

## 许可

MIT