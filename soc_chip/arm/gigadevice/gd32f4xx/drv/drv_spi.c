/**
 * @file    drv_spi.c
 * @brief   SPI 外设驱动（GD32F4xx）
 *
 * @author  zc_team
 * @date    2026-08-14
 * @version v1.0
 *
 * 使用 GD32 标准库 API 实现 zc_spi_api.h 接口。
 * GD32F4xx 支持 SPI0 ~ SPI5 共 6 个实例。
 */

#include "gd32f4xx.h"
#include "zc_spi_api.h"
#include <string.h>

#ifdef BSP_USING_SPI

/*======================== 私有常量 ================================*/

/** @brief SPI 实例数量：GD32F4xx 支持 SPI0~SPI5 */
#define SPI_INST_MAX  6

/*======================== 私有变量 ================================*/

/** @brief SPI 外设基址映射（索引 0=SPI0）*/
static uint32_t const s_inst_map[] = {
    SPI0, SPI1, SPI2, SPI3, SPI4, SPI5,
};

/*======================== 私有函数 ================================*/

/**
 * @brief   使能指定 SPI 的时钟
 *
 * @param   id   SPI 实例编号（1=SPI0, 2=SPI1, 3=SPI2, 4=SPI3, 5=SPI4, 6=SPI5）
 */
static void spi_clk_enable_static(uint8_t id)
{
    switch (id) {
    case 1:
        rcu_periph_clock_enable(RCU_SPI0);
        break;
    case 2:
        rcu_periph_clock_enable(RCU_SPI1);
        break;
    case 3:
        rcu_periph_clock_enable(RCU_SPI2);
        break;
    case 4:
        rcu_periph_clock_enable(RCU_SPI3);
        break;
    case 5:
        rcu_periph_clock_enable(RCU_SPI4);
        break;
    case 6:
        rcu_periph_clock_enable(RCU_SPI5);
        break;
    default:
        break;
    }
}

/*==================== 枚举 → GD32 常量映射表 =======================*/

/** @brief SPI 模式 → GD32 常量（frame format 组合）*/
static const uint32_t s_mode_map[] = {
    SPI_CK_PL_HIGH_PH_2EDGE,    /**< ZC_SPI_MODE_0: CPOL=0, CPHA=0 */
    SPI_CK_PL_HIGH_PH_1EDGE,    /**< ZC_SPI_MODE_1: CPOL=0, CPHA=1 */
    SPI_CK_PL_LOW_PH_2EDGE,     /**< ZC_SPI_MODE_2: CPOL=1, CPHA=0 */
    SPI_CK_PL_LOW_PH_1EDGE,     /**< ZC_SPI_MODE_3: CPOL=1, CPHA=1 */
};

/** @brief 数据宽度 → GD32 常量 */
static const uint32_t s_datasize_map[] = {
    SPI_FRAMESIZE_8BIT,         /**< ZC_SPI_DATASIZE_8  */
    SPI_FRAMESIZE_16BIT,        /**< ZC_SPI_DATASIZE_16 */
};

/** @brief 先导位 → GD32 常量 */
static const uint32_t s_firstbit_map[] = {
    SPI_ENDIAN_MSB,             /**< ZC_SPI_FIRSTBIT_MSB */
    SPI_ENDIAN_LSB,             /**< ZC_SPI_FIRSTBIT_LSB */
};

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

    spi_clk_enable_static(cfg->id);

    uint32_t spi_periph = s_inst_map[cfg->id - 1];

    /* 复位 SPI */
    spi_i2s_deinit(spi_periph);

    /* 配置 SPI 参数 */
    spi_parameter_struct spi_cfg;
    memset(&spi_cfg, 0, sizeof(spi_cfg));
    spi_cfg.device_mode          = SPI_MASTER;
    spi_cfg.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_cfg.frame_size           = s_datasize_map[cfg->datasize];
    spi_cfg.clock_polarity_phase = s_mode_map[cfg->mode];
    spi_cfg.nss                  = SPI_NSS_SOFT;
    spi_cfg.prescale             = SPI_PSC_2;        /* 后续可按 max_hz 计算 */
    spi_cfg.endian               = s_firstbit_map[cfg->firstbit];

    spi_init(spi_periph, &spi_cfg);

    /* 使能 SPI */
    spi_enable(spi_periph);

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

    spi_i2s_deinit(s_inst_map[id - 1]);
    return 0;
}

/**
 * @brief   SPI 全双工传输（同时发送和接收）
 *
 * @param   id          SPI 实例编号
 * @param   tx          发送缓冲区（可为 NULL，表示发送 0x00）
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

    uint32_t spi_periph = s_inst_map[id - 1];
    uint32_t timeout_ticks = timeout_ms * 1000U;

    for (uint16_t i = 0; i < len; i++) {
        uint8_t tx_byte = (tx != NULL) ? tx[i] : 0xFF;

        /* 等待发送缓冲区空 */
        uint32_t wait = timeout_ticks;
        while ((spi_i2s_flag_get(spi_periph, SPI_FLAG_TBE) == RESET) && (wait > 0)) {
            wait--;
        }
        if (wait == 0) {
            return -1;  /* 超时 */
        }

        /* 发送数据 */
        spi_i2s_data_transmit(spi_periph, tx_byte);

        /* 等待接收缓冲区非空 */
        wait = timeout_ticks;
        while ((spi_i2s_flag_get(spi_periph, SPI_FLAG_RBNE) == RESET) && (wait > 0)) {
            wait--;
        }
        if (wait == 0) {
            return -1;  /* 超时 */
        }

        /* 读取接收数据 */
        uint8_t rx_byte = (uint8_t)spi_i2s_data_receive(spi_periph);
        if (rx != NULL) {
            rx[i] = rx_byte;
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
