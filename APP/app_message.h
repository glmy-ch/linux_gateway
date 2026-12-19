#ifndef APP_MESSAGE_H
#define APP_MESSAGE_H
#include <stdint.h>
#include <cJSON.h>
#include <log.h>
/**
 * @brief 包装要发送的数据为cJSON格式
 * 
 * @param datas 要发送的数据
 * @param data_len 要发送的数据长度
 * @return cJSON* 包装后的数据
 */
char * app_message_bytesTojson(uint8_t *datas,int data_len);
/**
 * @brief 解析发来的json数据
 * 
 * @param json_str 发来的json数据
 * @return int 解析后的数据长度
 */
int app_message_jsonToBytes(char *json,uint8_t *bytes_buf,int buf_len);

#endif /* APP_MESSAGE_H */