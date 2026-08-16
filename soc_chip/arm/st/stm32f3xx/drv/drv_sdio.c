#include "zc_sdio_api.h"
/* STM32F3xx 系列不含 SDIO/SDMMC 外设，本文件为空实现 */
#ifdef BSP_USING_SDIO
#warning "STM32F3xx does not have SDIO peripheral"
int zc_sdio_init(const zc_sdio_cfg_t *cfg)          { (void)cfg; return -1; }
int zc_sdio_deinit(uint8_t id)                       { (void)id; return -1; }
int zc_sdio_get_card_info(uint8_t id, zc_sdio_card_info_t *info) { return -1; }
int zc_sdio_read_blocks(uint8_t id, uint8_t *buf, uint32_t ba, uint32_t bc, uint32_t tm) { return -1; }
int zc_sdio_write_blocks(uint8_t id, const uint8_t *buf, uint32_t ba, uint32_t bc, uint32_t tm) { return -1; }
int zc_sdio_erase(uint8_t id, uint32_t sa, uint32_t ea, uint32_t tm) { return -1; }
#endif
