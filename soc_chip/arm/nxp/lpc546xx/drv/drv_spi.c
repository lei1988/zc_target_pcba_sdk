#include "zc_spi_api.h"
#include "fsl_spi.h"
#include "fsl_clock.h"
#include "fsl_flexcomm.h"
#include "fsl_reset.h"
#include <string.h>

#ifdef BSP_USING_SPI

#define SPI_INST_MAX  10

static SPI_Type *s_spi_base[SPI_INST_MAX];
static uint32_t  s_spi_clk[SPI_INST_MAX];

static SPI_Type * const s_inst_map[] = {
    SPI0, SPI1, SPI2, SPI3, SPI4,
    SPI5, SPI6, SPI7, SPI8, SPI9
};

static void spi_clk_enable(uint8_t id)
{
    switch (id) {
    case 1:  CLOCK_EnableClock(kCLOCK_FlexComm0); break;
    case 2:  CLOCK_EnableClock(kCLOCK_FlexComm1); break;
    case 3:  CLOCK_EnableClock(kCLOCK_FlexComm2); break;
    case 4:  CLOCK_EnableClock(kCLOCK_FlexComm3); break;
    case 5:  CLOCK_EnableClock(kCLOCK_FlexComm4); break;
    case 6:  CLOCK_EnableClock(kCLOCK_FlexComm5); break;
    case 7:  CLOCK_EnableClock(kCLOCK_FlexComm6); break;
    case 8:  CLOCK_EnableClock(kCLOCK_FlexComm7); break;
    case 9:  CLOCK_EnableClock(kCLOCK_FlexComm8); break;
    case 10: CLOCK_EnableClock(kCLOCK_FlexComm9); break;
    default: break;
    }
}

static const spi_clock_polarity_t s_cpol_map[] = {
    kSPI_ClockPolarityActiveHigh,  /* MODE_0: CPOL=0 */
    kSPI_ClockPolarityActiveHigh,  /* MODE_1: CPOL=0 */
    kSPI_ClockPolarityActiveLow,   /* MODE_2: CPOL=1 */
    kSPI_ClockPolarityActiveLow,   /* MODE_3: CPOL=1 */
};

static const spi_clock_phase_t s_cpha_map[] = {
    kSPI_ClockPhaseFirstEdge,      /* MODE_0: CPHA=0 */
    kSPI_ClockPhaseSecondEdge,     /* MODE_1: CPHA=1 */
    kSPI_ClockPhaseFirstEdge,      /* MODE_2: CPHA=0 */
    kSPI_ClockPhaseSecondEdge,     /* MODE_3: CPHA=1 */
};

static const spi_shift_direction_t s_firstbit_map[] = {
    kSPI_MsbFirst,   /* ZC_SPI_FIRSTBIT_MSB */
    kSPI_LsbFirst,   /* ZC_SPI_FIRSTBIT_LSB */
};

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > SPI_INST_MAX) return -1;

    spi_clk_enable(cfg->id);

    uint8_t idx = cfg->id - 1;
    s_spi_base[idx] = s_inst_map[idx];

    FLEXCOMM_Init((void *)s_spi_base[idx], FLEXCOMM_PERIPH_SPI);

    spi_master_config_t spi_cfg;
    SPI_MasterGetDefaultConfig(&spi_cfg);

    spi_cfg.clockPolarity = s_cpol_map[cfg->mode];
    spi_cfg.clockPhase    = s_cpha_map[cfg->mode];
    spi_cfg.direction     = s_firstbit_map[cfg->firstbit];
    spi_cfg.dataWidth     = (cfg->datasize == ZC_SPI_DATASIZE_16) ? 16U : 8U;
    spi_cfg.baudRate_Bps  = cfg->max_hz;
    spi_cfg.sselNum       = kSPI_Ssel0;
    spi_cfg.sselPol       = kSPI_SpolActiveAllLow;

    s_spi_clk[idx] = CLOCK_GetFreq(kCLOCK_Fro12M);
    status_t st = SPI_MasterInit(s_spi_base[idx], &spi_cfg, s_spi_clk[idx]);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_spi_deinit(uint8_t id)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;
    SPI_Deinit(s_spi_base[id - 1]);
    return 0;
}

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;

    spi_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.txData      = (uint8_t *)tx;
    xfer.rxData      = rx;
    xfer.dataSize    = len;
    xfer.configFlags = kSPI_FrameAssert;

    status_t st = SPI_MasterTransferBlocking(s_spi_base[id - 1], &xfer);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, tx, NULL, len, timeout_ms);
}

int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, NULL, rx, len, timeout_ms);
}

#endif /* BSP_USING_SPI */
