/**
 * @file    drv_uart.c
 * @brief   UART 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 使用 Nordic nRF5 SDK HAL API（nrf_uarte.h）实现：
 * - nRF52xx 使用 UARTE（带 EasyDMA 的 UART）
 * - 实例数量：nRF52810=1, nRF52832=2, nRF52840=3
 * - 本驱动使用阻塞轮询模式，不使用中断
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_uarte.h"

#include "zc_uart_api.h"
#include <string.h>

#ifdef BSP_USING_UART

/*======================== 私有常量 ================================*/

/** @brief UARTE 实例数量 */
#if defined(NRF52840_XXAA)
#define UART_INST_MAX  3
#elif defined(NRF52832_XXAA)
#define UART_INST_MAX  1
#elif defined(NRF52810_XXAA)
#define UART_INST_MAX  1
#else
#define UART_INST_MAX  2
#endif

/*======================== 私有变量 ================================*/

/** @brief UARTE 外设基址映射（索引 0=UARTE0）*/
static NRF_UARTE_Type * const s_inst_map[] = {
    NRF_UARTE0,
#if UART_INST_MAX >= 2
    NRF_UARTE1,
#endif
#if UART_INST_MAX >= 3
    NRF_UARTE2,
#endif
};

/** @brief 记录各 UARTE 实例是否已初始化 */
static uint8_t s_initialized[UART_INST_MAX] = { 0 };

/*==================== 枚举 → Nordic 常量映射表 =======================*/

/** @brief 停止位 → Nordic 常量 */
static const uint8_t s_stopbits_map[] = {
    NRF_UARTE_STOP_ONE,         /**< ZC_UART_STOPBITS_1   */
    NRF_UARTE_STOP_ONE,         /**< ZC_UART_STOPBITS_0_5 → 不支持，映射为 1 */
    NRF_UARTE_STOP_TWO,         /**< ZC_UART_STOPBITS_2   */
    NRF_UARTE_STOP_TWO,         /**< ZC_UART_STOPBITS_1_5 → 不支持，映射为 2 */
};

/** @brief 校验位 → Nordic 常量 */
static const uint8_t s_parity_map[] = {
    NRF_UARTE_PARITY_EXCLUDED,  /**< ZC_UART_PARITY_NONE */
    NRF_UARTE_PARITY_INCLUDED,  /**< ZC_UART_PARITY_EVEN */
    NRF_UARTE_PARITY_INCLUDED,  /**< ZC_UART_PARITY_ODD  */
};

/** @brief 数据位 → Nordic 常量（nRF UARTE 仅支持 5/6/7/8 bit）*/
static const uint8_t s_databits_map[] = {
    NRF_UARTE_HWFC_DISABLED,    /**< ZC_UART_DATABITS_8 → 使用 8 位 */
    NRF_UARTE_HWFC_DISABLED,    /**< ZC_UART_DATABITS_9 → 不支持，映射为 8 */
};

/*======================== 私有函数 ================================*/

/**
 * @brief   将 ZC 波特率转换为 Nordic UARTE 波特率枚举
 *
 * @param   baudrate  波特率值
 * @return  Nordic 波特率枚举，不支持返回 NRF_UARTE_BAUDRATE_9600
 */
static nrf_uarte_baudrate_t baudrate_to_nrf_static(uint32_t baudrate)
{
    switch (baudrate) {
    case 1200:    return NRF_UARTE_BAUDRATE_1200;
    case 2400:    return NRF_UARTE_BAUDRATE_2400;
    case 4800:    return NRF_UARTE_BAUDRATE_4800;
    case 9600:    return NRF_UARTE_BAUDRATE_9600;
    case 14400:   return NRF_UARTE_BAUDRATE_14400;
    case 19200:   return NRF_UARTE_BAUDRATE_19200;
    case 28800:   return NRF_UARTE_BAUDRATE_28800;
    case 38400:   return NRF_UARTE_BAUDRATE_38400;
    case 57600:   return NRF_UARTE_BAUDRATE_57600;
    case 76800:   return NRF_UARTE_BAUDRATE_76800;
    case 115200:  return NRF_UARTE_BAUDRATE_115200;
    case 230400:  return NRF_UARTE_BAUDRATE_230400;
    case 250000:  return NRF_UARTE_BAUDRATE_250000;
    case 460800:  return NRF_UARTE_BAUDRATE_460800;
    case 921600:  return NRF_UARTE_BAUDRATE_921600;
    case 1000000: return NRF_UARTE_BAUDRATE_1000000;
    default:      return NRF_UARTE_BAUDRATE_9600;
    }
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 UARTE 外设
 *
 * @param   cfg   UART 配置结构体（id 从 1 开始）
 * @return  0=成功，-1=参数无效或初始化失败
 */
int zc_uart_init(const zc_uart_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > UART_INST_MAX)) {
        return -1;
    }

    uint8_t idx = cfg->id - 1;
    NRF_UARTE_Type *p_uarte = s_inst_map[idx];

    /* 配置波特率 */
    nrf_uarte_baudrate_set(p_uarte, baudrate_to_nrf_static(cfg->baudrate));

    /* 配置数据格式 */
    nrf_uarte_config_t uart_cfg;
    memset(&uart_cfg, 0, sizeof(uart_cfg));
    uart_cfg.hwfc   = NRF_UARTE_HWFC_DISABLED;
    uart_cfg.parity = s_parity_map[cfg->parity];
    uart_cfg.stop   = s_stopbits_map[cfg->stopbits];
    nrf_uarte_configure(p_uarte, &uart_cfg);

    /* 使能 UARTE */
    nrf_uarte_enable(p_uarte);

    s_initialized[idx] = 1;
    return 0;
}

/**
 * @brief   反初始化 UARTE 外设
 *
 * @param   id   UART 实例编号
 * @return  0=成功，-1=参数无效
 */
int zc_uart_deinit(uint8_t id)
{
    if ((id < 1) || (id > UART_INST_MAX)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_UARTE_Type *p_uarte = s_inst_map[idx];

    /* 禁用 UARTE */
    nrf_uarte_disable(p_uarte);

    s_initialized[idx] = 0;
    return 0;
}

/**
 * @brief   阻塞发送数据
 *
 * @param   id          UART 实例编号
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

    uint8_t idx = id - 1;
    NRF_UARTE_Type *p_uarte = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 清除 ENDTX 事件 */
    nrf_uarte_event_clear(p_uarte, NRF_UARTE_EVENT_ENDTX);

    /* 设置 TX 缓冲区 */
    nrf_uarte_tx_buffer_set(p_uarte, (uint8_t *)buf, len);

    /* 触发 STARTTX 任务 */
    nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STARTTX);

    /* 等待发送完成或超时 */
    uint32_t start_tick = 0;
    /* 使用简单的循环等待（Nordic 无 HAL_GetTick，使用 SysTick 或简单计数） */
    /* 此处使用 nrf_uarte_event_check 轮询 */
    while (!nrf_uarte_event_check(p_uarte, NRF_UARTE_EVENT_ENDTX)) {
        /* 简单超时计数（约 1ms 精度，取决于主频） */
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        start_tick++;
        if (start_tick >= timeout_ms) {
            /* 超时，停止发送 */
            nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STOPTX);
            return -1;
        }
    }

    /* 清除事件并停止 TX */
    nrf_uarte_event_clear(p_uarte, NRF_UARTE_EVENT_ENDTX);
    nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STOPTX);

    return (int)len;
}

/**
 * @brief   阻塞接收数据
 *
 * @param   id          UART 实例编号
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

    uint8_t idx = id - 1;
    NRF_UARTE_Type *p_uarte = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 清除 ENDRX 事件 */
    nrf_uarte_event_clear(p_uarte, NRF_UARTE_EVENT_ENDRX);

    /* 设置 RX 缓冲区 */
    nrf_uarte_rx_buffer_set(p_uarte, buf, len);

    /* 触发 STARTRX 任务 */
    nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STARTRX);

    /* 等待接收完成或超时 */
    uint32_t elapsed = 0;
    while (!nrf_uarte_event_check(p_uarte, NRF_UARTE_EVENT_ENDRX)) {
        volatile uint32_t delay = 0;
        for (delay = 0; delay < 1000; delay++);
        elapsed++;
        if (elapsed >= timeout_ms) {
            /* 超时，停止接收 */
            nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STOPRX);
            return -1;
        }
    }

    /* 清除事件并停止 RX */
    nrf_uarte_event_clear(p_uarte, NRF_UARTE_EVENT_ENDRX);
    nrf_uarte_task_trigger(p_uarte, NRF_UARTE_TASK_STOPRX);

    return (int)len;
}

/**
 * @brief   接收单个字节
 *
 * @param   id          UART 实例编号
 * @param   byte       接收字节存放指针
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=错误或超时
 */
int zc_uart_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_uart_recv(id, byte, 1, timeout_ms);
}

#endif /* BSP_USING_UART */
