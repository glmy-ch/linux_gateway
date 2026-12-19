#include "app_buff.h"
#include "log.h"
#include <stdlib.h>
#include <string.h>
/**
 * 创建一个小缓冲区
 */
static SubBuffer * sub_buff_create(int size)
{
   // 给小缓冲区分配大小
   SubBuffer *sub_buff = (SubBuffer *)malloc(sizeof(SubBuffer));
   if (sub_buff == NULL)
   {
      return NULL;
   }
   // 给小缓冲区的数据指针分配大小
   sub_buff->ptr = (unsigned char *)malloc(size);
   // 设置小缓冲区的总大小和数据长度
   sub_buff->total_size = size;
   sub_buff->len = 0;
   return sub_buff;
}

/**
 * @brief 初始化缓冲区
 * @param total_size 缓冲区总大小
 * @return 返回缓冲区指针
 */
Buffer *app_buffer_init(int total_size)
{
    // 1.分配内存给大缓存区
    Buffer *buffer = (Buffer *)malloc(sizeof(Buffer));
    // 2.创建2个小缓冲区
    buffer->sub_buffers[0] = sub_buff_create(total_size );
    buffer->sub_buffers[1] = sub_buff_create(total_size );
    // 3.初始化读写引用
    buffer->read_index = 0;
    buffer->write_index = 1;

    // 4.初始化读写锁
    pthread_mutex_init(&buffer->read_lock, NULL);
    pthread_mutex_init(&buffer->write_lock, NULL);

    return buffer;
}

/**
 * @breif 释放缓冲区
 * @param buffer 缓冲区指针
 */
void app_buffer_free(Buffer *buffer)
{
    free(buffer->sub_buffers[0]->ptr);
    free(buffer->sub_buffers[1]->ptr);
    free(buffer->sub_buffers[0]);
    free(buffer->sub_buffers[1]);
    free(buffer);
}

/**
 * @brief 向缓冲区写入数据
 * @param buffer 缓冲区指针
 * @param data 要写入的数据
 * @param data_len 数据长度
 * @return 0：成功，-1：失败
 */
int app_buffer_write(Buffer *buffer, char *data, int data_len)
{
    if (buffer == NULL || data == NULL)
    {
        log_error("参数非法：buffer=%p, data=%p", buffer, data);
        return -1;
    }
    // 长度字节只有1个字节，单条数据不能超过255字节
    if (data_len <= 0 || data_len > 255)
    {
        log_error("单条数据长度非法：%d", data_len);
        return -1;
    }
    // 写入时还需要额外1个字节存放长度
    if( data_len + 1 > buffer->sub_buffers[0]->total_size)
    {
        log_error("要写入的数据长度超过缓冲区总大小");
        return -1;  
    }
    // 给读写锁加锁
    pthread_mutex_lock(&buffer->write_lock);
    
    SubBuffer *write_buff = buffer->sub_buffers[buffer->write_index];
    // 判断小缓冲区剩余空间是否足够（1个长度字节 + 数据）
    if (write_buff->len + data_len + 1 > write_buff->total_size)
    {
        log_error("缓冲区的剩余空间不足：%d",write_buff->total_size - write_buff->len);
        pthread_mutex_unlock(&buffer->write_lock);
        return -1;
    }
    // 拷贝数据到小缓冲区：先写1个长度字节，再写数据
    write_buff->ptr[write_buff->len] = (unsigned char)data_len;
    memcpy(write_buff->ptr + write_buff->len + 1, data, data_len);
    write_buff->len += data_len + 1;
    // 解锁
    pthread_mutex_unlock(&buffer->write_lock);
    return 0;
}

static void swap_sub_buffers(Buffer *buffer)
{
    log_debug("交换缓冲区");
    // 1. 交换的过程已经没有可读的了，但是可写，对写进行加密
    pthread_mutex_lock(&buffer->write_lock);
    // 2. 交换缓冲区
    buffer->read_index = (buffer->read_index + 1) % 2;
    buffer->write_index = (buffer->write_index + 1) % 2;
    // 3. 解锁
    pthread_mutex_unlock(&buffer->write_lock);
}

/**
 * @breif 从缓冲区读取数据
 * @param buffer 缓冲区指针
 * @param data_buf 存储读取数据的容器
 * @param buf_len 容器的大小
 * @return 读取的数据长度
 */
int app_buffer_read(Buffer *buffer, char *data_buf, int buf_len)
{
    if (buffer == NULL || data_buf == NULL || buf_len <= 0)
    {
        log_error("参数非法：buffer=%p, data_buf=%p, buf_len=%d", buffer, data_buf, buf_len);
        return -1;
    }
    // 判断读的空间是否已经读完
    if (buffer->sub_buffers[buffer->read_index]->len == 0)
    {
        log_error("要读的空间已经读完");
        // 交换缓冲区
        swap_sub_buffers(buffer);
    }
    // 判断交换过后的缓冲区是否还有数据
    if (buffer->sub_buffers[buffer->read_index]->len == 0)
    {
        log_error("要读的空间已经读完");
        return -1;
    }
    // 给读写锁加锁
    pthread_mutex_lock(&buffer->read_lock);
    int data_len = buffer->sub_buffers[buffer->read_index]->ptr[0];
    SubBuffer *read_buffer =  buffer->sub_buffers[buffer->read_index];
    // 校验记录长度是否合法（长度字节 + 数据 不能超过已用空间）
    if (data_len + 1 > read_buffer->len)
    {
        log_error("缓冲区记录长度非法：data_len=%d, len=%d", data_len, read_buffer->len);
        pthread_mutex_unlock(&buffer->read_lock);
        return -1;
    }
    // 判断调用方提供的容器是否足够大
    if (data_len > buf_len)
    {
        log_error("读取容器太小：需要%d，实际%d", data_len, buf_len);
        pthread_mutex_unlock(&buffer->read_lock);
        return -1;
    }
    // 每次读取都是从0开始取数据， 下表为0表示数据的长度，后面是数据
    memcpy(data_buf,read_buffer->ptr+1,read_buffer->ptr[0] );
    // 读走后，把后续的数据拿到前面
    memmove(read_buffer->ptr, read_buffer->ptr + data_len + 1, read_buffer->len - data_len - 1);
    read_buffer->len -= data_len + 1;
    // 给读锁解锁
    pthread_mutex_unlock(&buffer->read_lock);
    // 判断读取后的读缓冲区是否为空
    if(read_buffer->len == 0)
    {
        // 为空将数据交换
        swap_sub_buffers(buffer);
    }
    // 返回本次读取的数据长度
    return data_len;
}