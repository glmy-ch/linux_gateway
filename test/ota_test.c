#include "app_ota.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char const *argv[])
{
    char *json = ota_http_getJson(OTA_URL_FILEINFO);
    if (json == NULL)
    {
        printf("获取json失败\n");
        return -1;
    }
    printf("json=%s\n", json);
    // ota_http_getJson 返回的缓冲区由调用方负责释放
    free(json);

    int result = ota_http_download(OTA_URL_DOWNLOAD, OTA_LOCAL_FILE_PATH);
    if (result == 0)
    {
        printf("download success\n");
    }
    else
    {
        printf("download fail\n");
    }
    
    return 0;
}
