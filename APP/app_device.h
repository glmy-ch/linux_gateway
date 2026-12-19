#ifndef APP_DEVICE_H
#define APP_DEVICE_H
#include "app_buff.h"
#include "app_modbus.h"
#include "app_mqtt.h"
#include "app_pthread.h"
#include "app_common.h"
#include "app_message.h"

#define MAX_DEV_NUM 100
#define POOL_SIZE 5
#define BUFFER_SIZE 1024
// 初始化设备
int app_device_init(char *dev_path);

// 启动设备
int app_device_start(void);

// 销毁设备
void app_device_destroy(void);

#endif 