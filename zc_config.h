#ifndef RT_CONFIG_H__
#define RT_CONFIG_H__

/* User Config Select */

/* Board Select */

/* end of Board Select */
#define LIBRARY_FILE
#define LIBRARY_NAME "libzc_target_pcba_robotvacuum"
#define LIBRARY_TYPE "static"
/* end of User Config Select */

/* Soc Chip Select */

#define STM32F429x

/* On-chip Peripheral Drivers */

#define BSP_USING_GPIO
#define BSP_USING_ADC
#define BSP_USING_PWM
#define BSP_USING_TIMER
/* end of On-chip Peripheral Drivers */
#define XTENSA_ARCH
#define SOC_ONCHIP_PERIPHERAL_DRIVER
/* end of Soc Chip Select */

/* Os(Operating System) Select */

#define USING_OS
#define USING_RTTHREAD
/* end of Os(Operating System) Select */

/* Module Components Select */

#define ZC_AUDIO_CLASS_EN
#define ZC_INPUT_CLASS_EN
#define ZC_MEDIA_CLASS_EN
#define ZC_MOTOR_CLASS_EN
#define ZC_SENSOR_CLASS_EN
#define ZC_LIGHT_COMP_EN
#define ZC_SOC_PERIPHERAL_CLASS_EN
/* end of Module Components Select */

/* Library Select */

/* Develop tools select */

#define TOOLCHAIN_GCC
#define TOOLCHAIN_GCC_PATH "/Volumes/work/zc_project/src/zc_target_pcba_sdk/tools/xtensa-esp-elf/bin"
#define TOOLCHAIN_GCC_TOOLS "xtensa-esp32s3-elf-"
/* end of Develop tools select */
#define ZC_ACTUATOR_CLASS_EN
#define ZC_TEMP_COMP_EN
#define ZC_BUTTON_COMP_EN
#define ZC_POWER_CLASS_EN
#define ZC_BATTERY_COMP_EN
#define ZC_LED_COMP_EN
#define ZC_PPG_COMP_EN
#define ZC_DISPLAY_COMP_EN
#define ZC_HAPTIC_COMP_EN
#define ZC_IMU_COMP_EN
#define SOC_ESPRESSIF_XTENSA
#define SOC_ESP32S3
#define BOARD_ESP32S3_ROBOTVACUUM

#endif
