#include "zc_sdio_api.h"
#include "stm32f1xx_hal.h"
#include <string.h>

#ifdef BSP_USING_SDIO

static SD_HandleTypeDef s_hsd;

static const uint32_t s_bus_width_map[] = {
    SDIO_BUS_WIDE_1B,
    SDIO_BUS_WIDE_4B,
    SDIO_BUS_WIDE_8B,
};

int zc_sdio_init(const zc_sdio_cfg_t *cfg)
{
    if (!cfg || cfg->id != 1) return -1;

    __HAL_RCC_SDIO_CLK_ENABLE();

    memset(&s_hsd, 0, sizeof(s_hsd));
    s_hsd.Instance                 = SDIO;
    s_hsd.Init.ClockEdge           = SDIO_CLOCK_EDGE_RISING;
    s_hsd.Init.ClockBypass         = SDIO_CLOCK_BYPASS_DISABLE;
    s_hsd.Init.ClockPowerSave      = SDIO_CLOCK_POWER_SAVE_DISABLE;
    s_hsd.Init.BusWide             = s_bus_width_map[cfg->bus_width];
    s_hsd.Init.HardwareFlowControl = SDIO_HARDWARE_FLOW_CONTROL_DISABLE;
    /* SDIO_CK = SDIOCLK(48MHz) / (ClockDiv + 2)，初始化阶段 ≤400kHz → ClockDiv=116 */
    s_hsd.Init.ClockDiv            = (cfg->clk_hz > 0) ?
                                     (48000000UL / cfg->clk_hz - 2) : 116;

    return (HAL_SD_Init(&s_hsd) == HAL_OK) ? 0 : -1;
}

int zc_sdio_deinit(uint8_t id)
{
    if (id != 1) return -1;
    HAL_SD_DeInit(&s_hsd);
    return 0;
}

int zc_sdio_get_card_info(uint8_t id, zc_sdio_card_info_t *info)
{
    if (id != 1 || !info) return -1;
    HAL_SD_CardInfoTypeDef ci = {0};
    if (HAL_SD_GetCardInfo(&s_hsd, &ci) != HAL_OK) return -1;
    info->block_count = ci.LogBlockNbr;
    info->block_size  = ci.LogBlockSize;
    info->capacity_mb = ((uint64_t)ci.LogBlockNbr * ci.LogBlockSize) / (1024 * 1024);
    return 0;
}

int zc_sdio_read_blocks(uint8_t id, uint8_t *buf, uint32_t block_addr,
                        uint32_t block_cnt, uint32_t timeout_ms)
{
    if (id != 1 || !buf) return -1;
    HAL_StatusTypeDef st = HAL_SD_ReadBlocks(&s_hsd, buf, block_addr,
                                              block_cnt, timeout_ms);
    if (st != HAL_OK) return -1;
    /* 等待传输完成 */
    uint32_t tick = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }
    return 0;
}

int zc_sdio_write_blocks(uint8_t id, const uint8_t *buf, uint32_t block_addr,
                          uint32_t block_cnt, uint32_t timeout_ms)
{
    if (id != 1 || !buf) return -1;
    HAL_StatusTypeDef st = HAL_SD_WriteBlocks(&s_hsd, (uint8_t *)buf, block_addr,
                                               block_cnt, timeout_ms);
    if (st != HAL_OK) return -1;
    uint32_t tick = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }
    return 0;
}

int zc_sdio_erase(uint8_t id, uint32_t start_addr, uint32_t end_addr, uint32_t timeout_ms)
{
    if (id != 1) return -1;
    HAL_StatusTypeDef st = HAL_SD_Erase(&s_hsd, start_addr, end_addr);
    if (st != HAL_OK) return -1;
    uint32_t tick = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }
    return 0;
}

#endif /* BSP_USING_SDIO */
