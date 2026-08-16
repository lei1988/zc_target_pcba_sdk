#include "zc_i2c_api.h"
#if defined(BSP_USING_I2C) && (defined(SOC_ESP32) || defined(SOC_ESP32S2) || defined(SOC_ESP32S3))
#include "driver/i2c_master.h"

static i2c_master_bus_handle_t s_bus = NULL;

int zc_i2c_init(uint32_t id, uint32_t freq)
{
    i2c_master_bus_config_t cfg = {
        .i2c_port = id, .sda_io_num = 21, .scl_io_num = 22,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    return i2c_new_master_bus(&cfg, &s_bus);
}

int zc_i2c_deinit(uint32_t id) { (void)id; return 0; }

int zc_i2c_write_reg(uint32_t id, uint32_t addr, uint32_t reg, const uint8_t *d, uint32_t n)
{
    i2c_master_dev_handle_t dev;
    i2c_device_config_t dev_cfg = {.dev_addr_length = I2C_ADDR_BIT_7, .device_address = addr, .scl_speed_hz = 100000};
    i2c_master_bus_add_device(s_bus, &dev_cfg, &dev);
    uint8_t buf[256]; buf[0] = reg;
    for (uint32_t i = 0; i < n; i++) buf[1 + i] = d[i];
    esp_err_t err = i2c_master_transmit(dev, buf, 1 + n, -1);
    i2c_master_bus_rm_device(dev);
    return (err == ESP_OK) ? 0 : -1;
}

int zc_i2c_read_reg(uint32_t id, uint32_t addr, uint32_t reg, uint8_t *d, uint32_t n)
{
    i2c_master_dev_handle_t dev;
    i2c_device_config_t dev_cfg = {.dev_addr_length = I2C_ADDR_BIT_7, .device_address = addr, .scl_speed_hz = 100000};
    i2c_master_bus_add_device(s_bus, &dev_cfg, &dev);
    uint8_t w = reg;
    esp_err_t err = i2c_master_transmit_receive(dev, &w, 1, d, n, -1);
    i2c_master_bus_rm_device(dev);
    return (err == ESP_OK) ? 0 : -1;
}

int zc_i2c_probe(uint32_t id, uint32_t addr)
{
    return zc_i2c_read_reg(id, addr, 0, (uint8_t[1]){0}, 1);
}
#endif
</content>
</write_file>
<write_to_file>
<path>soc_chip/xtensa/espressif/drv/drv_adc.c</path>
<content>#include "zc_adc_api.h"
#if defined(BSP_USING_ADC) && (defined(SOC_ESP32) || defined(SOC_ESP32S2) || defined(SOC_ESP32S3))
#include "driver/adc.h"
#include "esp_adc/adc_oneshot.h"

static adc_oneshot_unit_handle_t s_adc = NULL;

int zc_adc_init(uint32_t id, uint32_t ch)
{
    adc_oneshot_unit_init_cfg_t cfg = {.unit_id = ADC_UNIT_1, .clk_src = ADC_RTC_CLK_SRC_DEFAULT};
    adc_oneshot_new_unit(&cfg, &s_adc);
    adc_oneshot_chan_cfg_t chan_cfg = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    return adc_oneshot_config_channel(s_adc, ch, &chan_cfg);
}

int zc_adc_deinit(uint32_t id) { (void)id; return 0; }

int zc_adc_sample(uint32_t id, uint32_t ch)
{
    int val = 0;
    adc_oneshot_read(s_adc, ch, &val);
    return val;
}

int zc_adc_sample_mv(uint32_t id, uint32_t ch)
{
    int mv = 0;
    adc_oneshot_get_raw_mv(s_adc, ch, &mv);
    return mv;
}
#endif