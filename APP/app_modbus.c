#include "app_modbus.h"
#include "log.h"
#include <errno.h>
#include <modbus.h>
#include <stddef.h>

/* 从站地址合法范围 */
#define APP_MODBUS_SLAVE_MIN  0
#define APP_MODBUS_SLAVE_MAX  247

/* modbus全局上下文 */
static modbus_t *g_ctx = NULL;

/**
 * @brief 校验参数并切换从站地址
 *
 * @return int 0 成功，-1 失败
 */
static int app_modbus_check(int slave_id, int addr, int reg_count, const void *data, int max_count)
{
    if (g_ctx == NULL)
    {
        log_error("modbus未初始化，请先调用 app_modbus_init");
        return -1;
    }
    if (data == NULL)
    {
        log_error("参数非法：数据缓冲区为空");
        return -1;
    }
    if (slave_id < APP_MODBUS_SLAVE_MIN || slave_id > APP_MODBUS_SLAVE_MAX)
    {
        log_error("参数非法：从站地址%d超出范围（0~247）", slave_id);
        return -1;
    }
    if (addr < 0 || reg_count <= 0 || reg_count > max_count)
    {
        log_error("参数非法：addr=%d, reg_count=%d（允许1~%d）", addr, reg_count, max_count);
        return -1;
    }
    if (modbus_set_slave(g_ctx, slave_id) < 0)
    {
        log_error("设置从站地址%d失败：%s", slave_id, modbus_strerror(errno));
        return -1;
    }
    return 0;
}

/**
 * @brief 通信失败统一处理
 */
static int app_modbus_fail(const char *op, int slave_id, int addr, int reg_count)
{
    log_error("%s失败：从站=%d, addr=%d, count=%d, %s", op, slave_id, addr, reg_count,
              modbus_strerror(errno));
    return -1;
}

int app_modbus_init(char *device_path)
{
    if (device_path == NULL)
    {
        log_error("初始化失败：设备路径为空");
        return -1;
    }
    if (g_ctx != NULL)
    {
        log_debug("modbus已经初始化，无需重复初始化");
        return 0;
    }

    g_ctx = modbus_new_rtu(device_path, APP_MODBUS_BAUD, APP_MODBUS_PARITY, APP_MODBUS_DATA_BIT,
                           APP_MODBUS_STOP_BIT);
    if (g_ctx == NULL)
    {
        log_error("创建modbus上下文失败：%s", modbus_strerror(errno));
        return -1;
    }

    modbus_set_debug(g_ctx, APP_MODBUS_DEBUG);
    modbus_set_response_timeout(g_ctx, APP_MODBUS_TIMEOUT_MS / 1000,
                                (APP_MODBUS_TIMEOUT_MS % 1000) * 1000);

    if (modbus_connect(g_ctx) < 0)
    {
        log_error("打开串口%s失败：%s", device_path, modbus_strerror(errno));
        modbus_free(g_ctx);
        g_ctx = NULL;
        return -1;
    }

    log_debug("modbus初始化成功：%s, %d, %c%d%d", device_path, APP_MODBUS_BAUD, APP_MODBUS_PARITY,
              APP_MODBUS_DATA_BIT, APP_MODBUS_STOP_BIT);
    return 0;
}

int app_modbus_writeCoil(int slave_id, int addr, int reg_count, uint8_t *data)
{
    if (app_modbus_check(slave_id, addr, reg_count, data, MODBUS_MAX_WRITE_BITS) < 0)
    {
        return -1;
    }

    int ret = modbus_write_bits(g_ctx, addr, reg_count, data);
    if (ret < 0)
    {
        return app_modbus_fail("写多个线圈", slave_id, addr, reg_count);
    }
    return ret;
}

int app_modbus_readCoil(int slave_id, int addr, int reg_count, uint8_t *data)
{
    if (app_modbus_check(slave_id, addr, reg_count, data, MODBUS_MAX_READ_BITS) < 0)
    {
        return -1;
    }

    int ret = modbus_read_bits(g_ctx, addr, reg_count, data);
    if (ret < 0)
    {
        return app_modbus_fail("读多个线圈", slave_id, addr, reg_count);
    }
    return ret;
}

int app_modbus_writeHoldReg(int slave_id, int addr, int reg_count, uint16_t *data)
{
    if (app_modbus_check(slave_id, addr, reg_count, data, MODBUS_MAX_WRITE_REGISTERS) < 0)
    {
        return -1;
    }

    int ret = modbus_write_registers(g_ctx, addr, reg_count, data);
    if (ret < 0)
    {
        return app_modbus_fail("写多个保持寄存器", slave_id, addr, reg_count);
    }
    return ret;
}

int app_modbus_readInputReg(int slave_id, int addr, int reg_count, uint16_t *data)
{
    if (app_modbus_check(slave_id, addr, reg_count, data, MODBUS_MAX_READ_REGISTERS) < 0)
    {
        return -1;
    }

    int ret = modbus_read_input_registers(g_ctx, addr, reg_count, data);
    if (ret < 0)
    {
        return app_modbus_fail("读多个输入寄存器", slave_id, addr, reg_count);
    }
    return ret;
}

void app_modbus_free(void)
{
    if (g_ctx == NULL)
    {
        return;
    }

    modbus_close(g_ctx);
    modbus_free(g_ctx);
    g_ctx = NULL;
    log_debug("modbus模块已释放");
}
