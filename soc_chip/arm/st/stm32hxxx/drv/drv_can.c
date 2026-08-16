#include "zc_can_api.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_CAN

/* STM32H7 FDCAN 以经典 CAN 2.0B 模式运行（兼容 zc_can_frame_t 接口）
 * FDCAN 时钟源来自 PLL1Q，典型 80 MHz */
#define FDCAN_CLK_HZ  80000000UL
#define CAN_INST_MAX  3

static FDCAN_HandleTypeDef s_hfdcan[CAN_INST_MAX];
static FDCAN_TypeDef * const s_inst_map[] = { FDCAN1, FDCAN2, FDCAN3 };

static void can_clk_enable(uint8_t id) {
    (void)id;
    __HAL_RCC_FDCAN_CLK_ENABLE();
}

/* Nominal bit timing: FDCAN_CLK / (Prescaler * (1 + TimeSeg1 + TimeSeg2))
   固定 SJW=1, TimeSeg1=13, TimeSeg2=2 → 总 16 个时间单位 */
static uint32_t calc_prescaler(uint32_t baud) {
    uint32_t p = FDCAN_CLK_HZ / (baud * 16U);
    return (p == 0) ? 1U : p;
}

static const uint32_t s_mode_map[] = {
    FDCAN_MODE_NORMAL,
    FDCAN_MODE_INTERNAL_LOOPBACK,
    FDCAN_MODE_BUS_MONITORING,
};

int zc_can_init(const zc_can_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > CAN_INST_MAX) return -1;
    can_clk_enable(cfg->id);

    FDCAN_HandleTypeDef *h = &s_hfdcan[cfg->id - 1];
    memset(h, 0, sizeof(*h));
    h->Instance                  = s_inst_map[cfg->id - 1];
    h->Init.ClockDivider         = FDCAN_CLOCK_DIV1;
    h->Init.FrameFormat          = FDCAN_FRAME_CLASSIC;
    h->Init.Mode                 = s_mode_map[cfg->mode];
    h->Init.AutoRetransmission   = ENABLE;
    h->Init.TransmitPause        = DISABLE;
    h->Init.ProtocolException    = DISABLE;
    h->Init.NominalPrescaler     = calc_prescaler(cfg->baudrate);
    h->Init.NominalSyncJumpWidth = 1;
    h->Init.NominalTimeSeg1      = 13;
    h->Init.NominalTimeSeg2      = 2;
    h->Init.MessageRAMOffset     = 0;
    h->Init.StdFiltersNbr        = 1;
    h->Init.ExtFiltersNbr        = 1;
    h->Init.RxFifo0ElmtsNbr     = 8;
    h->Init.RxFifo0ElmtSize      = FDCAN_DATA_BYTES_8;
    h->Init.RxFifo1ElmtsNbr     = 0;
    h->Init.TxEventsNbr          = 0;
    h->Init.TxBuffersNbr         = 0;
    h->Init.TxFifoQueueElmtsNbr  = 8;
    h->Init.TxFifoQueueMode      = FDCAN_TX_FIFO_OPERATION;
    h->Init.TxElmtSize           = FDCAN_DATA_BYTES_8;
    if (HAL_FDCAN_Init(h) != HAL_OK) return -1;
    return zc_can_filter_accept_all(cfg->id);
}

int zc_can_deinit(uint8_t id)
{
    if (id < 1 || id > CAN_INST_MAX) return -1;
    HAL_FDCAN_Stop(&s_hfdcan[id - 1]);
    HAL_FDCAN_DeInit(&s_hfdcan[id - 1]);
    return 0;
}

int zc_can_filter_accept_all(uint8_t id)
{
    if (id < 1 || id > CAN_INST_MAX) return -1;
    FDCAN_FilterTypeDef f = {0};
    f.IdType       = FDCAN_STANDARD_ID;
    f.FilterIndex  = 0;
    f.FilterType   = FDCAN_FILTER_MASK;
    f.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    f.FilterID1    = 0x000;
    f.FilterID2    = 0x000;   /* 掩码全 0 = 接收所有标准帧 */
    if (HAL_FDCAN_ConfigFilter(&s_hfdcan[id - 1], &f) != HAL_OK) return -1;
    /* 接受所有扩展帧到 FIFO0 */
    FDCAN_FilterTypeDef fe = {0};
    fe.IdType       = FDCAN_EXTENDED_ID;
    fe.FilterIndex  = 0;
    fe.FilterType   = FDCAN_FILTER_MASK;
    fe.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    fe.FilterID1    = 0;
    fe.FilterID2    = 0;
    if (HAL_FDCAN_ConfigFilter(&s_hfdcan[id - 1], &fe) != HAL_OK) return -1;
    HAL_FDCAN_ConfigGlobalFilter(&s_hfdcan[id - 1],
        FDCAN_ACCEPT_IN_RX_FIFO0, FDCAN_ACCEPT_IN_RX_FIFO0,
        FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE);
    return (HAL_FDCAN_Start(&s_hfdcan[id - 1]) == HAL_OK) ? 0 : -1;
}

int zc_can_send(uint8_t id, const zc_can_frame_t *frame, uint32_t timeout_ms)
{
    if (id < 1 || id > CAN_INST_MAX || !frame) return -1;
    FDCAN_HandleTypeDef *h = &s_hfdcan[id - 1];

    FDCAN_TxHeaderTypeDef hdr = {0};
    /* DataLength: FDCAN_DLC_BYTES_x 的值就是字节数（0~8），直接赋 dlc */
    hdr.DataLength          = (uint32_t)frame->dlc;
    hdr.TxFrameType         = frame->rtr ? FDCAN_REMOTE_FRAME : FDCAN_DATA_FRAME;
    hdr.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    hdr.BitRateSwitch       = FDCAN_BRS_OFF;
    hdr.FDFormat            = FDCAN_CLASSIC_CAN;
    hdr.TxEventFifoControl  = FDCAN_NO_TX_EVENTS;
    hdr.MessageMarker       = 0;
    if (frame->ide) {
        hdr.IdType     = FDCAN_EXTENDED_ID;
        hdr.Identifier = frame->id & 0x1FFFFFFFU;
    } else {
        hdr.IdType     = FDCAN_STANDARD_ID;
        hdr.Identifier = frame->id & 0x7FFU;
    }

    uint32_t tick = HAL_GetTick();
    while (HAL_FDCAN_GetTxFifoFreeLevel(h) == 0) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }
    return (HAL_FDCAN_AddMessageToTxFifoQ(h, &hdr, (uint8_t *)frame->data) == HAL_OK) ? 0 : -1;
}

int zc_can_recv(uint8_t id, zc_can_frame_t *frame, uint32_t timeout_ms)
{
    if (id < 1 || id > CAN_INST_MAX || !frame) return -1;
    FDCAN_HandleTypeDef *h = &s_hfdcan[id - 1];

    uint32_t tick = HAL_GetTick();
    while (HAL_FDCAN_GetRxFifoFillLevel(h, FDCAN_RX_FIFO0) == 0) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }

    FDCAN_RxHeaderTypeDef hdr = {0};
    if (HAL_FDCAN_GetRxMessage(h, FDCAN_RX_FIFO0, &hdr, frame->data) != HAL_OK) return -1;

    /* DataLength 从 HAL 返回的就是实际字节数（FDCAN_DLC_BYTES_x = 0~8）*/
    frame->dlc = (uint8_t)hdr.DataLength;
    frame->rtr = (hdr.RxFrameType == FDCAN_REMOTE_FRAME) ? 1 : 0;
    frame->ide = (hdr.IdType == FDCAN_EXTENDED_ID) ? 1 : 0;
    frame->id  = hdr.Identifier;
    return 0;
}

#endif /* BSP_USING_CAN */
