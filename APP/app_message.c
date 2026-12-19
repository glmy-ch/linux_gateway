#include "app_message.h"
#include <string.h>
char * app_message_bytesTojson(uint8_t *datas,int data_len)
{
    // 数据帧格式： 01————00 00 61 45——00 01
    // 至少需要：1字节ID + 4字节角度 + 1字节状态
    if (datas == NULL || data_len < 7)
    {
        log_error("数据帧长度不足：%d", data_len);
        return NULL;
    }
    // 1. 获取ID
    uint8_t device_id = datas[0];
    // 2. 获取状态
    char * motor_status = (datas[6] == 0)? "off" : "on" ;
    // 获取角度
    float cur_angle = 0.0;
    memcpy(&cur_angle,datas+1,4);
    char cur_angle_str[16];
    snprintf(cur_angle_str,sizeof(cur_angle_str),"%8.1f",cur_angle);

    // 4. 拼接json
    cJSON * root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root,"device_id",device_id);
    cJSON_AddStringToObject(root,"motor_status",motor_status);
    cJSON_AddStringToObject(root,"cur_angle",cur_angle_str);
    char * json = cJSON_Print(root);
    cJSON_Delete(root);
    // 返回cJSON_Print分配出来的字符串，调用方负责free
    return json;
}
int app_message_jsonToBytes(char *json,uint8_t *bytes_buf,int buf_len)
{
    // 帧格式：1字节device_id + 4字节target_angle + 4字节max_speed = 9字节
    if (json == NULL || bytes_buf == NULL || buf_len < 9)
    {
        log_error("参数非法：bytes_buf=%p, buf_len=%d", bytes_buf, buf_len);
        return -1;
    }
    // 1. 解析cJSON
    cJSON * root = cJSON_Parse(json);
    if (root == NULL)
    {
        log_error("JSON解析失败：%s", json);
        return -1;
    }
    // 2. 获取各个字段
    cJSON *item_device_id = cJSON_GetObjectItem(root,"device_id");
    cJSON *item_target_angle = cJSON_GetObjectItem(root,"target_angle");
    cJSON *item_max_speed = cJSON_GetObjectItem(root,"max_speed");
    if (item_device_id == NULL || item_target_angle == NULL || item_max_speed == NULL)
    {
        log_error("JSON缺少字段：device_id/target_angle/max_speed");
        cJSON_Delete(root);
        return -1;
    }
    uint8_t device_id = (uint8_t)item_device_id->valueint;
    float target_angle = (float)item_target_angle->valuedouble;
    float max_speed = (float)item_max_speed->valuedouble;

    // 3. 按帧格式写入字节数组
    bytes_buf[0] = device_id;
    memcpy(bytes_buf+1,&target_angle,4);
    memcpy(bytes_buf+5,&max_speed,4);

    cJSON_Delete(root);
    // 返回数据帧长度
    return 9;
}
