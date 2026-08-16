/**
 * @file    drv_i2c.c
 * @brief   I2C 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 使用 Nordic nRF5 SDK HAL API（nrf_twi.h）实现：
 * - nRF52xx 使用 TWI（Two Wire Interface）
 * - 实例数量：nRF52810=1, nRF52832=2, nRF52840=2
 * - 本驱动使用阻塞轮询模式，不使用中断
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_twi.h"

#include "zc_i2c_api.h"
#include <string.h>

#ifdef BSP_USING_I2C

/*======================== 私有常量 ================================*/

/** @brief TWI 实例数量 */
#if defined(NRF52840_XXAA)
#define I2C_INST_MAX  2
#elif defined(NRF52832_XXAA)
#define I2C_INST_MAX  2
#elif defined(NRF52810_XXAA)
#define I2C_INST_MAX  1
#else
#define I2C_INST_MAX  2
#endif

/*======================== 私有变量 ================================*/

/** @brief TWI 外设基址映射（索引 0=TWI0）*/
static NRF_TWI_Type * const s_inst_map[] = {
    NRF_TWI0,
#if I2C_INST_MAX >= 2
    NRF_TWI1,
#endif
};

/** @brief 记录各 TWI 实例是否已初始化 */
static uint8_t s_initialized[I2C_INST_MAX] = { 0 };

/*======================== 私有函数 ================================*/

/**
 * @brief   等待指定事件发生
 *
 * @param   p_twi      TWI 外设指针
 * @param   event      要等待的事件
 * @param   timeout_ms 超时时间（毫秒）
 * @return  0=事件发生，-1=超时
 */
static int twi_wait_event_static(NRF_TWI_Type *p_twi,
                                  nrf_twi_event_t event,
                                  uint32_t timeout_ms)
{
    uint32_t elapsed = 0;

    while (!nrf_twi_event_check(p_twi, event)) {
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        elapsed++;
        if (elapsed >= timeout_ms) {
            return -1;
        }
    }
    return 0;
}

/**
 * @brief   清除 TWI 所有事件
 *
 * @param   p_twi   TWI 外设指针
 */
static void twi_clear_events_static(NRF_TWI_Type *p_twi)
{
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_STOPPED);
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_RXDREADY);
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_TXDSENT);
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_ERROR);
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_BB);
    nrf_twi_event_clear(p_twi, NRF_TWI_EVENT_SUSPENDED);
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 I2C 外设（Master 模式）
 *
 * @param   cfg   I2C 配置（id 从 1 开始，speed 指定标准/快速模式）
 * @return  0=成功，-1=失败
 */
int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > I2C_INST_MAX)) {
        return -1;
    }

    uint8_t idx = cfg->id - 1;
    NRF_TWI_Type *p_twi = s_inst_map[idx];

    /* 设置频率 */
    switch (cfg->speed) {
    case ZC_I2C_SPEED_STANDARD:
        nrf_twi_frequency_set(p_twi, NRF_TWI_FREQ_100K);
        break;
    case ZC_I2C_SPEED_FAST:
        nrf_twi_frequency_set(p_twi, NRF_TWI_FREQ_400K);
        break;
    case ZC_I2C_SPEED_FAST_PLUS:
        /* nRF52 TWI 最大支持 400K，FAST_PLUS 映射为 400K */
        nrf_twi_frequency_set(p_twi, NRF_TWI_FREQ_400K);
        break;
    default:
        nrf_twi_frequency_set(p_twi, NRF_TWI_FREQ_100K);
        break;
    }

    /* 使能 TWI */
    nrf_twi_enable(p_twi);

    s_initialized[idx] = 1;
    return 0;
}

/**
 * @brief   反初始化 I2C 外设
 *
 * @param   id   I2C 实例编号
 * @return  0=成功，-1=失败
 */
int zc_i2c_deinit(uint8_t id)
{
    if ((id < 1) || (id > I2C_INST_MAX)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_TWI_Type *p_twi = s_inst_map[idx];

    nrf_twi_disable(p_twi);
    s_initialized[idx] = 0;
    return 0;
}

/**
 * @brief   向从设备写寄存器
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        数据缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_TWI_Type *p_twi = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 构建发送缓冲区：reg_addr + data */
    uint8_t tx_buf[256];
    uint16_t tx_len = 1 + len;

    if (tx_len > sizeof(tx_buf)) {
        return -1;
    }

    tx_buf[0] = reg_addr;
    if (data != NULL && len > 0) {
        memcpy(&tx_buf[1], data, len);
    }

    /* 清除事件 */
    twi_clear_events_static(p_twi);

    /* 设置 TX 缓冲区并启动发送 */
    nrf_twi_tx_buffer_set(p_twi, tx_buf, tx_len);

    /* 设置从设备地址并启动 */
    nrf_twi_address_set(p_twi, dev_addr);
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STARTTX);

    /* 等待发送完成 */
    if (twi_wait_event_static(p_twi, NRF_TWI_EVENT_TXDSENT, timeout_ms) != 0) {
        nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);
        return -1;
    }

    /* 停止 */
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);

    /* 等待 STOPPED 事件 */
    if (twi_wait_event_static(p_twi, NRF_TWI_EVENT_STOPPED, timeout_ms) != 0) {
        return -1;
    }

    return 0;
}

/**
 * @brief   从从设备读寄存器
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        接收缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_TWI_Type *p_twi = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 阶段1：发送寄存器地址 */
    twi_clear_events_static(p_twi);

    nrf_twi_tx_buffer_set(p_twi, &reg_addr, 1);
    nrf_twi_address_set(p_twi, dev_addr);
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STARTTX);

    if (twi_wait_event_static(p_twi, NRF_TWI_EVENT_TXDSENT, timeout_ms) != 0) {
        nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);
        return -1;
    }

    /* 阶段2：接收数据 */
    twi_clear_events_static(p_twi);

    nrf_twi_rx_buffer_set(p_twi, data, len);
    nrf_twi_address_set(p_twi, dev_addr);
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STARTRX);

    if (twi_wait_event_static(p_twi, NRF_TWI_EVENT_RXDREADY, timeout_ms) != 0) {
        nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);
        return -1;
    }

    /* 停止 */
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);

    if (twi_wait_event_static(p_twi, NRF_TWI_EVENT_STOPPED, timeout_ms) != 0) {
        return -1;
    }

    return 0;
}

/**
 * @brief   I2C 总线探测 — 检测指定地址是否有设备响应
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=设备存在，-1=设备不存在或总线错误
 */
int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_TWI_Type *p_twi = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 清除事件 */
    twi_clear_events_static(p_twi);

    /* 发送一个空 TX 来探测设备 */
    uint8_t dummy = 0;
    nrf_twi_tx_buffer_set(p_twi, &dummy, 0);
    nrf_twi_address_set(p_twi, dev_addr);
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STARTTX);

    /* 等待 TXDSENT 或 ERROR */
    uint32_t elapsed = 0;
    while (!nrf_twi_event_check(p_twi, NRF_TWI_EVENT_TXDSENT) &&
           !nrf_twi_event_check(p_twi, NRF_TWI_EVENT_ERROR)) {
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        elapsed++;
        if (elapsed >= timeout_ms) {
            nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);
            return -1;
        }
    }

    /* 停止 */
    nrf_twi_task_trigger(p_twi, NRF_TWI_TASK_STOP);

    if (nrf_twi_event_check(p_twi, NRF_TWI_EVENT_ERROR)) {
        return -1;
    }

    return 0;
}

#endif /* BSP_USING_I2C */
