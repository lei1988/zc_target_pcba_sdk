/**
 * @file    drv_spi.c
 * @brief   SPI 外设驱动（Nordic nRF52xx 系列）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 支持芯片：nRF52810 / nRF52832 / nRF52840
 *
 * 使用 Nordic nRF5 SDK HAL API（nrf_spi.h）实现：
 * - nRF52xx 使用 SPI（带 EasyDMA）
 * - 实例数量：nRF52810=1, nRF52832=2, nRF52840=3
 * - 本驱动使用阻塞轮询模式，不使用中断
 */

/*======================== 芯片 HAL 头文件 ==========================*/
#include "nrf.h"
#include "nrf_spi.h"

#include "zc_spi_api.h"
#include <string.h>

#ifdef BSP_USING_SPI

/*======================== 私有常量 ================================*/

/** @brief SPI 实例数量 */
#if defined(NRF52840_XXAA)
#define SPI_INST_MAX  3
#elif defined(NRF52832_XXAA)
#define SPI_INST_MAX  2
#elif defined(NRF52810_XXAA)
#define SPI_INST_MAX  1
#else
#define SPI_INST_MAX  2
#endif

/*======================== 私有变量 ================================*/

/** @brief SPI 外设基址映射（索引 0=SPI0）*/
static NRF_SPI_Type * const s_inst_map[] = {
    NRF_SPI0,
#if SPI_INST_MAX >= 2
    NRF_SPI1,
#endif
#if SPI_INST_MAX >= 3
    NRF_SPI2,
#endif
};

/** @brief 记录各 SPI 实例是否已初始化 */
static uint8_t s_initialized[SPI_INST_MAX] = { 0 };

/*==================== 枚举 → Nordic 常量映射表 =======================*/

/** @brief SPI 模式 → Nordic 常量 */
static const uint8_t s_mode_map[] = {
    NRF_SPI_MODE_0,     /**< ZC_SPI_MODE_0: CPOL=0, CPHA=0 */
    NRF_SPI_MODE_1,     /**< ZC_SPI_MODE_1: CPOL=0, CPHA=1 */
    NRF_SPI_MODE_2,     /**< ZC_SPI_MODE_2: CPOL=1, CPHA=0 */
    NRF_SPI_MODE_3,     /**< ZC_SPI_MODE_3: CPOL=1, CPHA=1 */
};

/** @brief 数据宽度 → Nordic 常量 */
static const uint8_t s_datasize_map[] = {
    NRF_SPI_DATA_SIZE_8BIT,     /**< ZC_SPI_DATASIZE_8  */
    NRF_SPI_DATA_SIZE_8BIT,     /**< ZC_SPI_DATASIZE_16 → 不支持，映射为 8 */
};

/** @brief 先导位 → Nordic 常量 */
static const uint8_t s_firstbit_map[] = {
    NRF_SPI_BIT_ORDER_MSB_FIRST,    /**< ZC_SPI_FIRSTBIT_MSB */
    NRF_SPI_BIT_ORDER_LSB_FIRST,    /**< ZC_SPI_FIRSTBIT_LSB */
};

/** @brief 频率 → Nordic 频率枚举 */
static const uint32_t s_freq_table[] = {
    125000,     /* 125 kHz */
    250000,     /* 250 kHz */
    500000,     /* 500 kHz */
    1000000,    /* 1 MHz */
    2000000,    /* 2 MHz */
    4000000,    /* 4 MHz */
    8000000,    /* 8 MHz */
};

/**
 * @brief   将 Hz 频率转换为 Nordic SPI 频率枚举
 *
 * @param   hz   目标频率（Hz）
 * @return  Nordic 频率枚举
 */
static nrf_spi_frequency_t freq_to_nrf_static(uint32_t hz)
{
    if (hz >= 8000000)  return NRF_SPI_FREQ_8M;
    if (hz >= 4000000)  return NRF_SPI_FREQ_4M;
    if (hz >= 2000000)  return NRF_SPI_FREQ_2M;
    if (hz >= 1000000)  return NRF_SPI_FREQ_1M;
    if (hz >= 500000)   return NRF_SPI_FREQ_500K;
    if (hz >= 250000)   return NRF_SPI_FREQ_250K;
    return NRF_SPI_FREQ_125K;
}

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 SPI 外设（Master 模式）
 *
 * @param   cfg   SPI 配置（id 从 1 开始）
 * @return  0=成功，-1=失败
 */
int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > SPI_INST_MAX)) {
        return -1;
    }

    uint8_t idx = cfg->id - 1;
    NRF_SPI_Type *p_spi = s_inst_map[idx];

    /* 配置 SPI：模式、位顺序、数据宽度、频率 */
    nrf_spi_configure(p_spi, s_mode_map[cfg->mode],
                      s_firstbit_map[cfg->firstbit]);

    /* 设置频率 */
    nrf_spi_frequency_set(p_spi, freq_to_nrf_static(cfg->max_hz));

    /* 使能 SPI */
    nrf_spi_enable(p_spi);

    s_initialized[idx] = 1;
    return 0;
}

/**
 * @brief   反初始化 SPI 外设
 *
 * @param   id   SPI 实例编号
 * @return  0=成功，-1=失败
 */
int zc_spi_deinit(uint8_t id)
{
    if ((id < 1) || (id > SPI_INST_MAX)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_SPI_Type *p_spi = s_inst_map[idx];

    nrf_spi_disable(p_spi);
    s_initialized[idx] = 0;
    return 0;
}

/**
 * @brief   SPI 全双工传输（同时发送和接收）
 *
 * @param   id          SPI 实例编号
 * @param   tx          发送缓冲区（可为 NULL，表示发送 0xFF）
 * @param   rx          接收缓冲区（可为 NULL，表示丢弃接收数据）
 * @param   len         传输长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx,
                    uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > SPI_INST_MAX) || (len == 0)) {
        return -1;
    }

    uint8_t idx = id - 1;
    NRF_SPI_Type *p_spi = s_inst_map[idx];

    if (!s_initialized[idx]) {
        return -1;
    }

    /* 准备 TX 缓冲区（NULL 时发送 0xFF） */
    uint8_t dummy_tx = 0xFF;
    const uint8_t *tx_ptr = (tx != NULL) ? tx : &dummy_tx;

    /* 准备 RX 缓冲区（NULL 时丢弃） */
    uint8_t dummy_rx = 0;
    uint8_t *rx_ptr = (rx != NULL) ? rx : &dummy_rx;

    /* 清除事件 */
    nrf_spi_event_clear(p_spi, NRF_SPI_EVENT_READY);

    /* 设置 TX 和 RX 缓冲区 */
    nrf_spi_tx_buffer_set(p_spi, tx_ptr, len);
    nrf_spi_rx_buffer_set(p_spi, rx_ptr, len);

    /* 触发 START 任务 */
    nrf_spi_task_trigger(p_spi, NRF_SPI_TASK_START);

    /* 等待传输完成 */
    uint32_t elapsed = 0;
    while (!nrf_spi_event_check(p_spi, NRF_SPI_EVENT_READY)) {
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
 * @brief   SPI 发送数据（忽略接收）
 *
 * @param   id          SPI 实例编号
 * @param   tx          发送缓冲区
 * @param   len         发送长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len,
                uint32_t timeout_ms)
{
    return zc_spi_transfer(id, tx, NULL, len, timeout_ms);
}

/**
 * @brief   SPI 接收数据（发送 0xFF）
 *
 * @param   id          SPI 实例编号
 * @param   rx          接收缓冲区
 * @param   len         接收长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len,
                uint32_t timeout_ms)
{
    return zc_spi_transfer(id, NULL, rx, len, timeout_ms);
}

#endif /* BSP_USING_SPI */
