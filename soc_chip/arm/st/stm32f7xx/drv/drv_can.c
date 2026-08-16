#include "zc_can_api.h"
#include "stm32f7xx_hal.h"
#include <string.h>

#ifdef BSP_USING_CAN

#define CAN_INST_MAX  2

static CAN_HandleTypeDef s_hcan[CAN_INST_MAX];

static CAN_TypeDef * const s_inst_map[] = { CAN1, CAN2 };

static void can_clk_enable(uint8_t id)
{
    if (id == 1) { __HAL_RCC_CAN1_CLK_ENABLE(); }
    else         { __HAL_RCC_CAN1_CLK_ENABLE();   /* CAN2 依赖 CAN1 时钟 */
                   __HAL_RCC_CAN2_CLK_ENABLE(); }
}

/* 波特率预分频计算（APB1=42MHz, BS1=13, BS2=2, SJW=1 → 42M/(1*(13+2+1))=2.625M，需调整）
   使用固定参数表，支持主流波特率 */
typedef struct { uint32_t baud; uint32_t prescaler; uint32_t bs1; uint32_t bs2; } can_baud_t;
static const can_baud_t s_baud_table[] = {
    { 1000000, 3,  CAN_BS1_10TQ, CAN_BS2_3TQ },
    {  500000, 6,  CAN_BS1_10TQ, CAN_BS2_3TQ },
    {  250000, 12, CAN_BS1_10TQ, CAN_BS2_3TQ },
    {  125000, 24, CAN_BS1_10TQ, CAN_BS2_3TQ },
    {  100000, 30, CAN_BS1_10TQ, CAN_BS2_3TQ },
};

static const uint32_t s_mode_map[] = {
    CAN_MODE_NORMAL, CAN_MODE_LOOPBACK, CAN_MODE_SILENT
};

int zc_can_init(const zc_can_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > CAN_INST_MAX) return -1;

    can_clk_enable(cfg->id);

    uint32_t prescaler = 6, bs1 = CAN_BS1_10TQ, bs2 = CAN_BS2_3TQ;
    for (size_t i = 0; i < sizeof(s_baud_table)/sizeof(s_baud_table[0]); i++) {
        if (s_baud_table[i].baud == cfg->baudrate) {
            prescaler = s_baud_table[i].prescaler;
            bs1       = s_baud_table[i].bs1;
            bs2       = s_baud_table[i].bs2;
            break;
        }
    }

    CAN_HandleTypeDef *h = &s_hcan[cfg->id - 1];
    memset(h, 0, sizeof(*h));
    h->Instance                  = s_inst_map[cfg->id - 1];
    h->Init.Prescaler            = prescaler;
    h->Init.Mode                 = s_mode_map[cfg->mode];
    h->Init.SyncJumpWidth        = CAN_SJW_1TQ;
    h->Init.TimeSeg1             = bs1;
    h->Init.TimeSeg2             = bs2;
    h->Init.TimeTriggeredMode    = DISABLE;
    h->Init.AutoBusOff           = DISABLE;
    h->Init.AutoWakeUp           = DISABLE;
    h->Init.AutoRetransmission   = ENABLE;
    h->Init.ReceiveFifoLocked    = DISABLE;
    h->Init.TransmitFifoPriority = DISABLE;

    if (HAL_CAN_Init(h) != HAL_OK) return -1;
    return zc_can_filter_accept_all(cfg->id);
}

int zc_can_deinit(uint8_t id)
{
    if (id < 1 || id > CAN_INST_MAX) return -1;
    HAL_CAN_Stop(&s_hcan[id - 1]);
    HAL_CAN_DeInit(&s_hcan[id - 1]);
    return 0;
}

int zc_can_filter_accept_all(uint8_t id)
{
    if (id < 1 || id > CAN_INST_MAX) return -1;
    CAN_FilterTypeDef f = {0};
    f.FilterBank           = (id == 1) ? 0 : 14;
    f.FilterMode           = CAN_FILTERMODE_IDMASK;
    f.FilterScale          = CAN_FILTERSCALE_32BIT;
    f.FilterIdHigh         = 0x0000;
    f.FilterIdLow          = 0x0000;
    f.FilterMaskIdHigh     = 0x0000;
    f.FilterMaskIdLow      = 0x0000;
    f.FilterFIFOAssignment = CAN_RX_FIFO0;
    f.FilterActivation     = ENABLE;
    f.SlaveStartFilterBank = 14;
    if (HAL_CAN_ConfigFilter(&s_hcan[id - 1], &f) != HAL_OK) return -1;
    return (HAL_CAN_Start(&s_hcan[id - 1]) == HAL_OK) ? 0 : -1;
}

int zc_can_send(uint8_t id, const zc_can_frame_t *frame, uint32_t timeout_ms)
{
    if (id < 1 || id > CAN_INST_MAX || !frame) return -1;
    CAN_TxHeaderTypeDef hdr = {0};
    uint32_t mailbox;

    hdr.DLC   = frame->dlc;
    hdr.RTR   = frame->rtr ? CAN_RTR_REMOTE : CAN_RTR_DATA;
    if (frame->ide) {
        hdr.IDE   = CAN_ID_EXT;
        hdr.ExtId = frame->id;
    } else {
        hdr.IDE   = CAN_ID_STD;
        hdr.StdId = frame->id;
    }

    uint32_t tick = HAL_GetTick();
    while (HAL_CAN_GetTxMailboxesFreeLevel(&s_hcan[id-1]) == 0) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }
    return (HAL_CAN_AddTxMessage(&s_hcan[id-1], &hdr,
                                  (uint8_t *)frame->data, &mailbox) == HAL_OK) ? 0 : -1;
}

int zc_can_recv(uint8_t id, zc_can_frame_t *frame, uint32_t timeout_ms)
{
    if (id < 1 || id > CAN_INST_MAX || !frame) return -1;
    CAN_HandleTypeDef *h = &s_hcan[id - 1];

    uint32_t tick = HAL_GetTick();
    while (HAL_CAN_GetRxFifoFillLevel(h, CAN_RX_FIFO0) == 0) {
        if ((HAL_GetTick() - tick) >= timeout_ms) return -1;
    }

    CAN_RxHeaderTypeDef hdr = {0};
    if (HAL_CAN_GetRxMessage(h, CAN_RX_FIFO0, &hdr, frame->data) != HAL_OK) return -1;

    frame->dlc = hdr.DLC;
    frame->rtr = (hdr.RTR == CAN_RTR_REMOTE) ? 1 : 0;
    if (hdr.IDE == CAN_ID_EXT) {
        frame->ide = 1;
        frame->id  = hdr.ExtId;
    } else {
        frame->ide = 0;
        frame->id  = hdr.StdId;
    }
    return 0;
}

#endif /* BSP_USING_CAN */
