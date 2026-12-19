#include "app_ota.h"
#include "log.h"
#include <curl/curl.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/**
 * 接收响应数据的缓冲区上下文
 */
typedef struct
{
    char *buf;   // 数据缓冲区
    size_t size; // 缓冲区总大小
    size_t len;  // 已写入的数据长度
} ota_http_buf_t;

/**
 *   @brief  curl回调函数，按累计偏移写入数据并做边界检查
 *   @param  ptr    本次收到的数据
 *   @param  size   每个数据块的大小
 *   @param  nmemb  数据块个数
 *   @param  userp  自定义数据容器（ota_http_buf_t *）
 *   @return 实际处理的数据长度，返回0表示出错，curl会中止传输
 */
static size_t write_callback(void *ptr, size_t size, size_t nmemb, void *userp)
{
    ota_http_buf_t *ctx = (ota_http_buf_t *)userp;
    size_t data_len = size * nmemb;

    if (ctx == NULL || ctx->buf == NULL)
    {
        log_error("回调参数为空");
        return 0;
    }
    // 需要预留1个字节存放结束符
    if (ctx->len + data_len + 1 > ctx->size)
    {
        log_error("响应数据超出缓冲区大小：%zu", ctx->size);
        return 0;
    }
    memcpy(ctx->buf + ctx->len, ptr, data_len);
    ctx->len += data_len;
    ctx->buf[ctx->len] = '\0';
    return data_len;
}

/**
 * 访问url，获取json数据
 * 1. 初始化curl
 * 2. 设置url
 * 3. 设置获取响应数据的回调函数
 * 4. 设置回调函数接收数据的参数
 * 5. 执行http请求
 * 6. 释放curl资源
 * 7. 返回json数据（调用方负责free）
 */
char *ota_http_getJson(char *url)
{
    if (url == NULL)
    {
        log_error("url为空");
        return NULL;
    }

    // 初始化CURL
    CURL *curl = curl_easy_init();
    if (curl == NULL)
    {
        log_error("curl初始化失败");
        return NULL;
    }

    // 分配接收响应数据的缓冲区
    char *json = (char *)malloc(OTA_JSON_BUF_SIZE);
    if (json == NULL)
    {
        log_error("分配缓冲区失败");
        curl_easy_cleanup(curl);
        return NULL;
    }
    json[0] = '\0';

    ota_http_buf_t ctx = {
        .buf = json,
        .size = OTA_JSON_BUF_SIZE,
        .len = 0
    };

    // 设置URL
    curl_easy_setopt(curl, CURLOPT_URL, url);
    // 设置回调函数
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    // 指定要传递给回调函数的参数
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&ctx);

    // 执行请求
    CURLcode res = curl_easy_perform(curl);

    // 清理CURL
    curl_easy_cleanup(curl);

    if (res != CURLE_OK)
    {
        log_error("请求出错: %s", curl_easy_strerror(res));
        free(json);
        return NULL;
    }

    // 返回响应体
    return json;
}

/**
 * 访问url, 下载文件到指定位置
 * 1. 初始化curl
 * 2. 设置url
 * 3. 设置获取文件数据的回调函数  fwrite
 * 4. 设置回调函数接收文件数据的参数  FILE指针  =》文件数据会自动保存到对应的文件中
 * 5. 执行curl
 * 6. 释放资源
 * 7. 返回0
 */
int ota_http_download(char *url, char *file_path)
{
    if (url == NULL || file_path == NULL)
    {
        log_error("参数非法：url=%p, file_path=%p", url, file_path);
        return -1;
    }

    // 1. 初始化一个curl
    CURL *curl = curl_easy_init();
    if (curl == NULL)
    {
        log_error("curl初始化失败");
        return -1;
    }

    // 2. 打开要保存的文件
    FILE *file = fopen(file_path, "wb");
    if (file == NULL)
    {
        log_error("打开文件%s失败: %s", file_path, strerror(errno));
        curl_easy_cleanup(curl);
        return -1;
    }

    // 3. 给curl设置参数：url、接收数据的回调函数、接收数据的容器
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, fwrite);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, file);

    // 4. 执行curl
    CURLcode res = curl_easy_perform(curl);

    // 5. 释放资源
    curl_easy_cleanup(curl);
    fclose(file); // 重要

    if (res != CURLE_OK)
    {
        log_error("下载失败: %s", curl_easy_strerror(res));
        return -1;
    }

    // 6. 返回结果
    return 0;
}
