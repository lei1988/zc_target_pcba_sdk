/**
 * @file    board_app.c
 * @brief   智能插座 PCBA 测试组件组装入口
 */
#include "board.h"

#include "zc_button_comp.h"
#include "zc_gpio_comp.h"
#include "zc_meter_comp.h"
#include "zc_temp_comp.h"

void board_app_init(void)
{
#ifdef ZC_METER_COMP_EN
    {
        zc_meter_cfg_t c = {0};
        zc_meter_init(&c);
    }
#endif

#ifdef ZC_TEMP_COMP_EN
    {
        zc_temp_cfg_t c = {0};
        zc_temp_init(&c);
    }
#endif

#ifdef ZC_BUTTON_COMP_EN
    {
        zc_button_cfg_t c = {0};
        zc_button_init(&c);
    }
#endif

}