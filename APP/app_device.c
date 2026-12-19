#include "app_device.h"
#include "stdint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static Buffer *up_buffer =  NULL;
static Buffer *down_buffer = NULL;
static int device_ids[MAX_DEV_NUM];
static int device_num = 0;
static pthread_t red_thread;
static int thread_started = 0;
// 初始化设备
int app_device_init(char *dev_path){
    // 1.初始化mqtt
    app_mqtt_init();
    // 2.初始化线程池
    app_pool_init(POOL_SIZE);
    // 3.初始化缓冲区
    up_buffer = app_buffer_init(BUFFER_SIZE);
    down_buffer = app_buffer_init(BUFFER_SIZE);
    // 4.初始化modbus
    app_modbus_init(dev_path);
    return 0 ;
}
static void add_device_id(int device_id){
    // 1. 判断设备ID是否存在
    for (int i = 0; i < device_num; i++)
    {
        if (device_ids[i] == device_id)
        {
            return;
        }
    }
    // 如果ID不存在，则添加到列表中
    if(device_num < MAX_DEV_NUM)
    {
        device_ids[device_num++] = device_id;
        device_num++;
    }

    // 答应当前ID列表
    printf("当前设备列表：");
    for (int i = 0; i < device_num; i++)
    {
        printf("%d ", device_ids[i]);
    }
    printf("\n");
}
// 下行 线程池处理函数
static int write_task_func(void *arg)
{
    // 1.从下行缓存区读取字节数组
    uint8_t data_buf[128];
    int len = app_buffer_read(down_buffer,(char *)data_buf,sizeof(data_buf));
    if (len < 2)
    {
        log_error("从下行缓冲区读取数据失败：%d", len);
        return -1;
    }
    // 2.处理数据
    int device_id = data_buf[0]; // 获取设备ID
    int reg_count = (len - 1) / 2; // 去掉设备ID后，每2个字节对应1个寄存器
    uint16_t reg_data[reg_count]; // 将数据转换成寄存器数据
    memcpy(reg_data,data_buf+1,reg_count * 2);
    // 3.写入modbus保持寄存器
    app_modbus_writeHoldReg(device_id, 1, reg_count, reg_data);
    // 4.将设备id添加到设备列表中
    add_device_id(device_id);
    return 0;
}   

static int recive_msg_callback(char *json)
{
    // 1.把接收的JSON数据转换成字节数组
    uint8_t data[1024];
    int len = app_message_jsonToBytes(json, data, sizeof(data));
    if (len <= 0)
    {
        log_error("JSON转字节数组失败");
        return -1;
    }
    // 2.把字节数组写入下行缓冲区
    if (app_buffer_write(down_buffer, (char *)data, len) < 0)
    {
        log_error("写入下行缓冲区失败");
        return -1;
    }
    // 3.把后续流程（从缓冲区读取数据并写给串口的这个逻辑，分装成一个task任务，交给任务管理器）
    app_pool_registerTask(write_task_func,NULL);

    return 0;
}
// 从modbus中读取数据然后将数据转换成JSON格式，然后发送给MQTT的服务器
static int send_task_func(void *arg)
{
    // 1.从缓冲区的读取数据
    uint8_t data_buf[128];
    int len = app_buffer_read(up_buffer,(char *)data_buf,sizeof(data_buf));
    if (len < 7)
    {
        log_error("从上行缓冲区读取数据失败：%d", len);
        return -1;
    }
    // 2.把数据转换成JSON
    char *json = app_message_bytesTojson(data_buf,len);
    if (json == NULL)
    {
        log_error("字节数组转JSON失败");
        return -1;
    }
    // 3.发送消息给MQTT的服务器
    app_mqtt_send(json);
    free(json);
    return 0;
}
// 从modbus读取数据
static int read_from_modbus(int device_id)
{
    // 1. 读取输入寄存器（成功返回读取个数，失败返回负数）
    uint16_t reg_data[3];
    int result = app_modbus_readInputReg(device_id,1,3,reg_data);
    if (result < 0)
    {
        printf("读取输入寄存器失败\n");
        return -1;
    }
    // 2. 转换成字节数组
    uint8_t bytes_message[7];
    bytes_message[0] = device_id;
    memcpy(bytes_message+1,reg_data,3*2);
    // 写入上行缓冲区
    if (app_buffer_write(up_buffer,(char *)bytes_message,7) < 0)
    {
        printf("写入上行缓冲区失败\n");
        return -1;
    }

    // 注册一个上传mqtt的任务 给线程池的任务管理器
    app_pool_registerTask(send_task_func,NULL);
    return 0;
}
    // 1. 读取保持寄存器
// 上行的读取数据的线程函数
static void *read_device_func(void *arg)
{
    while (1)
    {   // 循环读取个个设备的数据
        for (int i = 0 ; i < device_num ; i++)
        {
            int device_id = device_ids[i];
            read_from_modbus(device_id);
            sleep(1);
        }
        sleep(1);
    }
    return NULL;
}
// 启动设备
int app_device_start(void)
{
    // 1. 给mqtt注册一个接收消息的回调函数
    app_mqtt_registerRecvCallback(recive_msg_callback);
    // 2.上行 创建一个分线程 不断的获取下游设备的数据
    pthread_create(&red_thread, NULL, read_device_func, NULL);
    thread_started = 1;
    return 0;
}

// 销毁设备
void app_device_destroy(void)
{
    // 1. 结束上行读取线程
    if (thread_started)
    {
        pthread_cancel(red_thread);
        pthread_join(red_thread, NULL);
        thread_started = 0;
    }
    // 2. 关闭mqtt
    app_mqtt_close();
    // 3. 释放缓冲区
    if (up_buffer != NULL)
    {
        app_buffer_free(up_buffer);
        up_buffer = NULL;
    }
    if (down_buffer != NULL)
    {
        app_buffer_free(down_buffer);
        down_buffer = NULL;
    }
    // 4. 关闭modbus
    app_modbus_free();
    // 5. 关闭线程池
    app_pool_close();
    device_num = 0;
}
