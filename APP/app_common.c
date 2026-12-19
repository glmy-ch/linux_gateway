#include "app_common.h"
#include <stdlib.h>
#include <sys/time.h>

long app_common_getCurrentTime(void)
{
    struct timeval tv;
    // 获取当前时间
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}