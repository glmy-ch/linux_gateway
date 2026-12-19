#include "stdio.h"
#include "unistd.h"
#include <sys/types.h>

int main()
{
    printf("父进程在执行\n");
    pid_t pid = fork();
    if (pid == 0)
    {
        printf("父进程:%d在执行\n",getpid());
    }
    else if (pid > 0)
    {
        printf("子进程:%d在执行\n",getpid());
    }
    else
    {
        printf("创建进程失败\n");
        return 1;
    }
    return 0;
}