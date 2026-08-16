#include "zc_sdio_api.h"
#include "stm32f7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_SDIO

/* STM32F7 使用 SDMMC1（寄存器名从 SDIO 改为 SDMMC1，HAL API 保持 HAL_SD_xxx）*/
static SD_HandleTypeDef s_hsd;

static const uint32_t s_bus_width_map[] = {
    SDMMC_BUS_WIDE_1B, SDMMC_BUS_WIDE_4B, SDMMC_BUS_WIDE_8B
};

int zc_sdio_init(const zc_sdio_cfg_t *cfg) {
    if (!cfg || cfg->id != 1) return -1;
    __HAL_RCC_SDMMC1_CLK_ENABLE();
    memset(&s_hsd, 0, sizeof(s_hsd));
    s_hsd.Instance                 = SDMMC1;
    s_hsd.Init.ClockEdge           = SDMMC_CLOCK_EDGE_RISING;
    s_hsd.Init.ClockBypass         = SDMMC_CLOCK_BYPASS_DISABLE;
    s_hsd.Init.ClockPowerSave      = SDMMC_CLOCK_POWER_SAVE_DISABLE;
    s_hsd.Init.BusWide             = s_bus_width_map[cfg->bus_width];
    s_hsd.Init.HardwareFlowControl = SDMMC_HARDWARE_FLOW_CONTROL_DISABLE;
    /* SDMMC_CK = SDMMCCLK(48MHz) / (ClockDiv + 2) */
    s_hsd.Init.ClockDiv            = (cfg->clk_hz > 0) ? (48000000UL/cfg->clk_hz - 2) : 116;
    return (HAL_SD_Init(&s_hsd) == HAL_OK) ? 0 : -1;
}

int zc_sdio_deinit(uint8_t id) {
    if (id != 1) return -1;
    HAL_SD_DeInit(&s_hsd);
    return 0;
}

int zc_sdio_get_card_info(uint8_t id, zc_sdio_card_info_t *info) {
    if (id != 1 || !info) return -1;
    HAL_SD_CardInfoTypeDef ci = {0};
    if (HAL_SD_GetCardInfo(&s_hsd, &ci) != HAL_OK) return -1;
    info->block_count = ci.LogBlockNbr;
    info->block_size  = ci.LogBlockSize;
    info->capacity_mb = ((uint64_t)ci.LogBlockNbr * ci.LogBlockSize) / (1024*1024);
    return 0;
}

int zc_sdio_read_blocks(uint8_t id, uint8_t *buf, uint32_t block_addr,
                        uint32_t block_cnt, uint32_t timeout_ms) {
    if (id != 1 || !buf) return -1;
    if (HAL_SD_ReadBlocks(&s_hsd, buf, block_addr, block_cnt, timeout_ms) != HAL_OK) return -1;
    uint32_t t = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER)
        if ((HAL_GetTick()-t) >= timeout_ms) return -1;
    return 0;
}

int zc_sdio_write_blocks(uint8_t id, const uint8_t *buf, uint32_t block_addr,
                          uint32_t block_cnt, uint32_t timeout_ms) {
    if (id != 1 || !buf) return -1;
    if (HAL_SD_WriteBlocks(&s_hsd, (uint8_t*)buf, block_addr, block_cnt, timeout_ms) != HAL_OK) return -1;
    uint32_t t = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER)
        if ((HAL_GetTick()-t) >= timeout_ms) return -1;
    return 0;
}

int zc_sdio_erase(uint8_t id, uint32_t start_addr, uint32_t end_addr, uint32_t timeout_ms) {
    if (id != 1) return -1;
    if (HAL_SD_Erase(&s_hsd, start_addr, end_addr) != HAL_OK) return -1;
    uint32_t t = HAL_GetTick();
    while (HAL_SD_GetCardState(&s_hsd) != HAL_SD_CARD_TRANSFER)
        if ((HAL_GetTick()-t) >= timeout_ms) return -1;
    return 0;
}

#endif /* BSP_USING_SDIO */
