/**
 * @file    drv_spi.c
 * @brief   SPI 外设驱动（PSoC4）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 Infineon PSoC4 PDL API 实现 zc_spi_api.h 接口。
 * PSoC4 通过 SCB（Serial Communication Block）实现 SPI，
 * 典型支持 SCB0 ~ SCB1。
 */

#include "cy_pdl.h"
#include "cy_device.h"
#include "zc_spi_api.h"
#include <string.h>

#ifdef BSP_USING_SPI

/*======================== 私有常量 ================================*/

/** @brief SPI（SCB）实例数量 */
#define SPI_INST_MAX  2

/*======================== 私有变量 ================================*/

/** @brief SCB 外设基址映射 */
static CySCB_Type * const s_scb_map[] = {
    SCB0, SCB1,
};

/*==================== 枚举 → PSoC4 常量映射表 =======================*/

/** @brief SPI 模式 → PSoC4 SCB 时钟模式
 *  CPOL CPHA
 *   0    0   => CY_SCB_SPI_CPHA0_CPOL0
 *   0    1   => CY_SCB_SPI_CPHA1_CPOL0
 *   1    0   => CY_SCB_SPI_CPHA0_CPOL1
 *   1    1   => CY_SCB_SPI_CPHA1_CPOL1
 */
static const cy_en_scb_spi_mode_t s_spi_mode_map[] = {
    CY_SCB_SPI_CPHA0_CPOL0,    /**< ZC_SPI_MODE_0 */
    CY_SCB_SPI_CPHA1_CPOL0,    /**< ZC_SPI_MODE_1 */
    CY_SCB_SPI_CPHA0_CPOL1,    /**< ZC_SPI_MODE_2 */
    CY_SCB_SPI_CPHA1_CPOL1,    /**< ZC_SPI_MODE_3 */
};

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 SPI 外设（Master 模式）
 *
 * @param   cfg   SPI 配置
 * @return  0=成功，-1=失败
 */
int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > SPI_INST_MAX)) {
        return -1;
    }

    CySCB_Type *base = s_scb_map[cfg->id - 1];
    cy_stc_scb_spi_config_t spi_cfg;

    memset(&spi_cfg, 0, sizeof(spi_cfg));

    spi_cfg.spiMode        = s_spi_mode_map[cfg->mode];
    spi_cfg.oversample     = 16UL;
    spi_cfg.enableMsbFirst = (cfg->firstbit == ZC_SPI_FIRSTBIT_MSB) ? true : false;
    spi_cfg.dataWidth      = (cfg->datasize == ZC_SPI_DATASIZE_8) ? 8UL : 16UL;
    spi_cfg.subMode        = CY_SCB_SPI_MOTOROLA;
    spi_cfg.sclkMode       = CY_SCB_SPI_CPHA0_CPOL0; /* managed by spiMode */
    spi_cfg.enableFreeRunSclk = false;
    spi_cfg.enableInputFilter = false;
    spi_cfg.enableMisoLateSample = false;
    spi_cfg.enableSepClk       = false;
    spi_cfg.enableWakeFromSleep = false;
    spi_cfg.selInactiveDrvMode  = (cy_en_scb_spi_sel_inactive_drv_mode_t)0;
    spi_cfg.selPolarity     = 0U;
    spi_cfg.rxFifoTriggerLevel = 0U;
    spi_cfg.rxFifoIntEnableMask = 0U;
    spi_cfg.slaveSelect     = CY_SCB_SPI_SLAVE_SELECT_0;
    spi_cfg.slaveSelectOutput = true;
    spi_cfg.txFifoTriggerLevel = 0U;
    spi_cfg.txFifoIntEnableMask = 0U;

    cy_stc_scb_spi_context_t spi_context;
    if (Cy_SCB_SPI_Init(base, &spi_cfg, &spi_context) != CY_SCB_SPI_SUCCESS) {
        return -1;
    }

    Cy_SCB_SPI_Enable(base);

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

    Cy_SCB_SPI_Disable(s_scb_map[id - 1]);
    Cy_SCB_SPI_DeInit(s_scb_map[id - 1]);
    return 0;
}

/**
 * @brief   SPI 同步全双工收发
 *
 * @param   id          SPI 实例编号
 * @param   tx          发送数据缓冲区
 * @param   rx          接收数据缓冲区（可为 NULL）
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx,
                    uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > SPI_INST_MAX) || (tx == NULL) || (len == 0)) {
        return -1;
    }

    CySCB_Type *base = s_scb_map[id - 1];

    if (Cy_SCB_SPI_Transfer(base, (void *)tx, (void *)rx, (uint32_t)len,
                            NULL) != CY_SCB_SPI_SUCCESS) {
        return -1;
    }

    return 0;
}

/**
 * @brief   SPI 只发送（不关心接收数据）
 *
 * @param   id          SPI 实例编号
 * @param   tx          发送数据缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len,
                uint32_t timeout_ms)
{
    return zc_spi_transfer(id, tx, NULL, len, timeout_ms);
}

/**
 * @brief   SPI 只接收（发送 dummy 字节）
 *
 * @param   id          SPI 实例编号
 * @param   rx          接收数据缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > SPI_INST_MAX) || (rx == NULL) || (len == 0)) {
        return -1;
    }

    /* 发送全 0xFF 作为 dummy 数据同时接收 */
    uint8_t dummy = 0xFF;
    CySCB_Type *base = s_scb_map[id - 1];

    if (Cy_SCB_SPI_Transfer(base, &dummy, rx, (uint32_t)len, NULL)
        != CY_SCB_SPI_SUCCESS) {
        return -1;
    }

    return 0;
}

#endif /* BSP_USING_SPI */
