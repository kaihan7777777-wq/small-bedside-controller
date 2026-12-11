# small-bedside-controller

ESP32-C6-DevKitC-1-N8 床头控制器固件，使用 ESP-IDF v6.1（工具显示 6.1.0）。入口为 [main/main.c](main/main.c)。控制器通过 USB Serial/JTAG 接收以 CR 或 LF 结束的 `ON`、`OFF` 命令，按 FIFO 执行动作。共阳 RGB 的绿色接 GPIO20，低电平点亮。当前舵机按压、保持和回中已实现软件计时，驱动 PWM 待接入。[样机接线图](docs/current_hardware_wiring.svg)

## 在另一台电脑恢复

1. 安装 ESP-IDF v6.1 及 ESP32-C6 工具链，打开本机对应版本的 ESP-IDF 终端，先运行 `idf.py --version` 核对版本。在 VS Code 中，使用 ESP-IDF 扩展选择本机的 IDF 安装和串口。
2. 首次使用时，在本机工作目录克隆固件仓库。已有检出的电脑在工程根目录运行 `git status --short --branch`，保存自己的未提交修改后，运行 `git switch main` 和 `git pull --ff-only origin main`。需要复现某次学习记录时，拉取后运行 `git switch --detach <学习记录中的跨机恢复提交号>`。返回日常开发用 `git switch main`。

   ```sh
   git clone https://github.com/kaihan7777777-wq/small-bedside-controller.git
   cd small-bedside-controller
   ```

3. 在工程根目录运行以下命令。[sdkconfig.defaults](sdkconfig.defaults) 为首次配置指定 `esp32c6`。ESP-IDF 会生成本机的 `sdkconfig`、`build/` 及供编辑器使用的编译数据库。串口由本机分配，例如 Windows 的 `COM5` 或 Linux 的 `/dev/ttyACM0`。

   ```sh
   idf.py build
   idf.py -p <本机串口> flash monitor
   ```

## 上板复核

以 USB Serial/JTAG 接入 ESP32-C6，查看上电预置 `ON` 的回执。做 HEX 回归时，用 `Ctrl+]` 退出 IDF Monitor，再用串口助手打开同一端口。待动作结束后，选择 HEX 发送，一次发送以下 11 个字节（已含换行）。

```text
4F 46 46 0A 4F 4E 0A 4F 46 46 0A
```

12 月 11 日实测中，三条命令在同一轮处理，两条入队、最后一条回 `QUEUE_FULL OFF`。随后依次收到 `START 1 → DONE 1 → START 0 → DONE 0`，运行时绿灯闪烁，结束后熄灭。如果主机或驱动将发送拆成多轮，以实际 `QUEUED` 回执核对启动和完成顺序。`1` 表示 OFF，`0` 表示 ON。
