#include "sys/types.h"
#include "unistd.h"
#include "stdio.h"
#include <sys/wait.h>

int main(void)
{
    pid_t pid = fork();
    if(pid == 0)
    {
        printf("这是子进程\n");
        // 1.需要执行的文件 2. 参数 3. 环境变量
        // 在 fork 目录下执行 make -f Makefile other，可执行文件生成在 fork/other
        char *argv[] = {"/home/liqipeng/桌面/linux_gateway/fork/other",NULL};
        char *encp[] = {NULL};
        // 跳转到02_other程序
        int result =execve(argv[0],argv,encp);
        if(result == -1)
        {
            printf("跳转失败\n");
        }

    }
    else if(pid > 0 )
    {
        printf("这是父进程\n");
        // 等待子进程执行完毕
        wait(NULL);
    }
    return 0;
}