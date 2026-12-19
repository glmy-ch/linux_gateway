#include "app_device.h"
#include <unistd.h>
int main (int arc, char const *argv[])
{
    // 串口路径：优先取命令行参数，默认 /dev/pts/3（socat 虚拟串口对中未被模拟器占用的一端）
    char *dev_path = (arc > 1) ? (char *)argv[1] : "/dev/pts/3";
    app_device_init(dev_path);
    app_device_start();
    while (1)
    {
        sleep(1);
    }
    return 0;
}