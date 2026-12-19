#include "ota_version.h"
#include "app_ota.h"
#include <stdio.h>

int main(int argc, char const *argv[])
{
    // 1. 打印当前版本号
    ota_version_printVersion();

    // 2. 检查并更新
    int ret = ota_version_checkUpdate();
    if (ret < 0)
    {
        printf("OTA检查失败\n");
        return -1;
    }
    if (ret == 0)
    {
        printf("当前已是最新版本，无需更新\n");
    }
    else
    {
        printf("OTA更新成功，固件已保存到 %s\n", OTA_LOCAL_FILE_PATH);
    }

    // 3. 每日检查示例（24小时内重复调用会跳过）
    // ota_version_checkDailyUpdate();

    return 0;
}
