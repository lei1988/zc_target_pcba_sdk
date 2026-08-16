/**
 * @file    drv_uart.c
 * @brief   UART 外设驱动（GD32F4xx）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_uart_api.h 接口。
 * GD32F4xx 支持 USART0, USART1, USART2, UART3, UART4, USART5, UART6, UART7 共 8 个实例。
 */

#include "gd32f4xx.h"
#include "zc_uart_api.h"
#include <string.h>

#ifdef BSP_USING_UART

/*======================== 私有常量 ================================*/

/** @brief USART/UART 实例数量：GD32F4xx 支持 8 个串口实例 */
#define UART_INST_MAX  8

/*======================== 私有变量 ================================*/

/** @brief USART/UART 外设基址映射（索引 0=USART0, 3=UART3, 4=UART4, ...）*/
static uint32_t const s_inst_map[] = {
    USART0, USART1, USART2, UART3, UART4, USART5, UART6, UART7,
};

/*======================== 私有函数 ================================*/

/**
 * @brief   使能指定串口的时钟
 *
 * @param   id   实例编号（1=USART0, 2=USART1, 3=USART2, 4=UART3, 5=UART4,
 *               6=USART5, 7=UART6, 8=UART7）
 */
static void uart_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1:
        rcu_periph_clock_enable(RCU_USART0);
        break;
    case 2:
        rcu_periph_clock_enable(RCU_USART1);
        break;
    case 3:
        rcu_periph_clock_enable(RCU_USART2);
        break;
    case 4:
        rcu_periph_clock_enable(RCU_UART3);
        break;
    case 5:
        rcu_periph_clock_enable(RCU_UART4);
        break;
    case 6:
        rcu_periph_clock_enable(RCU_USART5);
        break;
    case 7:
        rcu_periph_clock_enable(RCU_UART6);
        break;
    case 8:
        rcu_periph_clock_enable(RCU_UART7);
        break;
    default:
        break;
    }
}

/*==================== 枚举 → GD32 常量映射表 =======================*/

/** @brief 停止位 → GD32 常量 */
static const uint32_t s_stopbits_map[] = {
    USART_STB_1BIT,         /**< ZC_UART_STOPBITS_1   */
    USART_STB_0_5BIT,       /**< ZC_UART_STOPBITS_0_5 */
    USART_STB_2BIT,         /**< ZC_UART_STOPBITS_2   */
    USART_STB_1_5BIT,       /**< ZC_UART_STOPBITS_1_5 */
};

/** @brief 校验位 → GD32 常量 */
static const uint32_t s_parity_map[] = {
    USART_PM_NONE,          /**< ZC_UART_PARITY_NONE */
    USART_PM_EVEN,          /**< ZC_UART_PARITY_EVEN */
    USART_PM_ODD,           /**< ZC_UART_PARITY_ODD  */
};

/** @brief 数据位 → GD32 常量 */
static const uint32_t s_databits_map[] = {
    USART_WL_8BIT,          /**< ZC_UART_DATABITS_8 */
    USART_WL_9BIT,          /**< ZC_UART_DATABITS_9 */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 USART/UART 外设
 *
 * @param   cfg   串口配置结构体（id 从 1 开始，1=USART0）
 * @return  0=成功，-1=参数无效或初始化失败
 */
int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > UART_INST_MAX)) {
        return -1;
    }

    uart_clk_enable_static(cfg->id);

    uint32_t usart_periph = s_inst_map[cfg->id - 1];

    /* 复位 USART */
    usart_deinit(usart_periph);

    /* 配置波特率 */
    usart_baudrate_set(usart_periph, cfg->baudrate);

    /* 配置数据位 */
    usart_word_length_set(usart_periph, s_databits_map[cfg->databits]);

    /* 配置停止位 */
    usart_stop_bit_set(usart_periph, s_stopbits_map[cfg->stopbits]);

    /* 配置校验位 */
    usart_parity_config(usart_periph, s_parity_map[cfg->parity]);

    /* 使能发送和接收 */
    usart_receive_config(usart_periph, USART_RECEIVE_ENABLE);
    usart_transmit_config(usart_periph, USART_TRANSMIT_ENABLE);

    /* 使能 USART */
    usart_enable(usart_periph);

    return 0;
}

/**
 * @brief   反初始化 USART/UART 外设
 *
 * @param   id   实例编号
 * @return  0=成功，-1=参数无效
 */
int zc_uart_deinit(uint8_t id)
{
    if ((id < 1) || (id > UART_INST_MAX)) {
        return -1;
    }

    usart_deinit(s_inst_map[id - 1]);
    return 0;
}

/**
 * @brief   阻塞发送数据
 *
 * @param   id          实例编号
 * @param   buf         发送缓冲区
 * @param   len         发送长度（字节）
 * @param   timeout_ms  超时时间（毫秒）
 * @return  实际发送字节数（>=0），-1=错误
 */
int zc_uart_send(uint8_t id, const uint8_t *buf, uint16_t len,
                 uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (buf == NULL) || (len == 0)) {
        return -1;
    }

    uint32_t usart_periph = s_inst_map[id - 1];
    uint16_t sent = 0;

    /* 简单超时计算：每字节约 10bit，估算最大等待时间 */
    uint32_t timeout_ticks = timeout_ms * 1000U;  /* 粗略转换为循环计数 */

    while (sent < len) {
        /* 等待发送数据寄存器空 */
        uint32_t wait = timeout_ticks;
        while ((usart_flag_get(usart_periph, USART_FLAG_TBE) == RESET) && (wait > 0)) {
            wait--;
        }
        if (wait == 0) {
            break;  /* 超时 */
        }

        usart_data_transmit(usart_periph, (uint8_t)buf[sent]);
        sent++;
    }

    /* 等待最后一次发送完成 */
    uint32_t wait = timeout_ticks;
    while ((usart_flag_get(usart_periph, USART_FLAG_TC) == RESET) && (wait > 0)) {
        wait--;
    }

    return (int)sent;
}

/**
 * @brief   阻塞接收数据
 *
 * @param   id          实例编号
 * @param   buf         接收缓冲区
 * @param   len         期望接收长度（字节）
 * @param   timeout_ms  超时时间（毫秒）
 * @return  实际接收字节数（>=0），-1=错误
 */
int zc_uart_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (buf == NULL) || (len == 0)) {
        return -1;
    }

    uint32_t usart_periph = s_inst_map[id - 1];
    uint16_t received = 0;
    uint32_t timeout_ticks = timeout_ms * 1000U;

    while (received < len) {
        uint32_t wait = timeout_ticks;
        while ((usart_flag_get(usart_periph, USART_FLAG_RBNE) == RESET) && (wait > 0)) {
            wait--;
        }
        if (wait == 0) {
            break;  /* 超时 */
        }

        buf[received] = (uint8_t)usart_data_receive(usart_periph);
        received++;
    }

    return (int)received;
}

/**
 * @brief   接收单个字节
 *
 * @param   id          实例编号
 * @param   byte       接收字节存放指针
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=错误或超时
 */
int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    if ((id < 1) || (id > UART_INST_MAX) || (byte == NULL)) {
        return -1;
    }

    uint32_t usart_periph = s_inst_map[id - 1];
    uint32_t timeout_ticks = timeout_ms * 1000U;

    while ((usart_flag_get(usart_periph, USART_FLAG_RBNE) == RESET) && (timeout_ticks > 0)) {
        timeout_ticks--;
    }

    if (timeout_ticks == 0) {
        return -1;  /* 超时 */
    }

    *byte = (uint8_t)usart_data_receive(usart_periph);
    return 0;
}

#endif /* BSP_USING_UART */
