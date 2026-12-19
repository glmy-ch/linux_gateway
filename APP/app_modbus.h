#ifndef APP_MODBUS_H
#define APP_MODBUS_H

#include <stdint.h>

/**
 * 串口参数（可用 -D 在编译时覆盖，例如 -DAPP_MODBUS_BAUD=115200）
 */
#ifndef APP_MODBUS_BAUD
#define APP_MODBUS_BAUD       9600
#endif

#ifndef APP_MODBUS_PARITY
#define APP_MODBUS_PARITY     'N'   /* 'N' 无校验，'E' 偶校验，'O' 奇校验 */
#endif

#ifndef APP_MODBUS_DATA_BIT
#define APP_MODBUS_DATA_BIT   8
#endif

#ifndef APP_MODBUS_STOP_BIT
#define APP_MODBUS_STOP_BIT   1
#endif

#ifndef APP_MODBUS_TIMEOUT_MS
#define APP_MODBUS_TIMEOUT_MS 1000  /* 响应超时，单位毫秒 */
#endif

#ifndef APP_MODBUS_DEBUG
#define APP_MODBUS_DEBUG      0     /* 1 开启libmodbus调试输出 */
#endif

/**
 * @brief 初始化modbus模块（RTU串口），内部完成创建上下文并建立连接
 *
 * @param device_path 串口设备路径，如 "/dev/ttyUSB0"
 * @return int 0 成功，-1 失败
 */
int app_modbus_init(char *device_path);

// 写多个线圈
int app_modbus_writeCoil(int slave_id, int addr, int reg_count, uint8_t *data);

// 读多个线圈
int app_modbus_readCoil(int slave_id, int addr, int reg_count, uint8_t *data);

// 写多个保持寄存器
int app_modbus_writeHoldReg(int slave_id, int addr, int reg_count, uint16_t *data);

// 读多个输入寄存器
int app_modbus_readInputReg(int slave_id, int addr, int reg_count, uint16_t *data);

// 释放modbus模块
void app_modbus_free(void);

#endif /* APP_MODBUS_H */
