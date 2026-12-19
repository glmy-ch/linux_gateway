# linux_gateway

嵌入式 Linux 网关练手项目（纯 C，Linux 用户态）：把 Modbus 传感器数据经 MQTT 上报，并支持 OTA 固件升级与守护进程拉起。

## 目录结构

| 路径 | 说明 |
|---|---|
| `mian.c` | 程序入口：按参数分发 `app / daemon / ota / update / version` |
| `APP/` | 业务层：Modbus 采集、MQTT 上报/订阅、线程池与消息缓冲、设备管理 |
| `daemon/` | 守护进程：主进程 + 子进程监控与重启 |
| `ota/` | OTA：版本检查、每日更新检查、HTTP 下载与校验 |
| `fork/` | fork 练习示例 |
| `test/` | 各模块测试程序 |
| `thirdparty/` | 第三方 cJSON 与日志模块 |
| `toolchain/` | ARM 交叉编译工具链（体积约 880 MB，未纳入版本管理） |
| `Makefile` | 各模块与整体测试的构建目标 |

## 模块功能

- **Modbus 采集**：`app_modbus.c` 读取串口 Modbus 设备（默认 `/dev/ttyS1`），经缓冲区转为 JSON。
- **MQTT 通信**：`app_mqtt.c` 连接 MQTT Broker，订阅 `pull` 主题、向 `push` 主题发布数据，并支持接收回调。
- **任务与缓冲**：`app_pthread.c` 线程池、`app_message.c` 消息队列、`app_buff.c` 数据缓冲。
- **OTA 升级**：`app_ota.c` 通过 HTTP 拉取 `fileinfo.json` 与固件；`ota_version.c` 负责版本比对与定时检查。
- **守护进程**：`daemon_runner.c` 启动子进程并监控，异常退出后拉起。

## 构建与运行

运行环境：Linux（本地开发环境为 Ubuntu），需安装依赖：

```bash
sudo apt install gcc make libmodbus-dev libcurl4-openssl-dev libssl-dev
# Paho MQTT C（libpaho-mqtt3c）
```

构建并运行测试目标（Makefile 目标在运行结束后会删除生成的可执行文件）：

```bash
make app_mqtt_test        # MQTT 收发测试
make app_device_test      # Modbus + MQTT 设备模块测试
make ota_http_test        # OTA HTTP 下载测试
make ota_version_test     # OTA 版本/更新测试
make gateway_test         # 整体编译并检查版本
```

## 配置项

| 配置 | 位置 | 默认值 |
|---|---|---|
| Modbus 串口设备 | `APP/app_runner.h` `DEVICE_FILE` | `/dev/ttyS1` |
| MQTT Broker 地址 | `APP/app_mqtt.h` `ADDRESS` | `tcp://192.168.8.1:1883` |
| MQTT 主题 | `APP/app_mqtt.h` `TOPIC_PULL` / `TOPIC_PUSH` | `pull` / `push` |
| OTA 版本信息地址 | `ota/app_ota.h` `OTA_URL_FILEINFO` | `http://192.168.186.1:8000/fileinfo.json` |
| OTA 固件下载地址 | `ota/app_ota.h` `OTA_URL_DOWNLOAD` | `http://192.168.186.1:8000/download/gateway` |

## 注意事项

- 入口文件在原工程中命名为 `mian.c`，保留原样以免破坏引用。
- 仓库未包含 `toolchain/`，如需交叉编译请自行准备 `arm-linux-gnueabihf` 工具链（本地版本为 GCC 12.3.1）。
