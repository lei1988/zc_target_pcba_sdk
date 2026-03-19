#ifndef RT_CONFIG_H__
#define RT_CONFIG_H__

/* User Config Select */

#define TARGET_EXEC_FILE
#define TARGET_EXEC_FILE_NAME "zc_target_pcba"
#define TARGET_LINK_SCRIPT_PATH "/path/xxx/yyy/zzz."
/* end of User Config Select */

/* Soc Chip Select */

/* Chip Arch Config */

#define ARCH_NONE
/* end of Chip Arch Config */

/* Allwinner SOC Chip select */

/* ST SOC Chip select */

/* Stm32f1xx Chip Serial */

/* end of Stm32f1xx Chip Serial */
/* end of ST SOC Chip select */
/* end of Soc Chip Select */

/* Software Framework Select */

/* Framework for Android */

/* end of Framework for Android */

/* Framework for Linux */

/* end of Framework for Linux */

/* Framework for FreeRTOS */

/* end of Framework for FreeRTOS */

/* Framework for ZC-PcbaSystem */

/* end of Framework for ZC-PcbaSystem */

/* Framework for UCOS */

/* end of Framework for UCOS */

/* Framework for Not OS */

/* end of Framework for Not OS */
/* end of Software Framework Select */

/* Module Components Select */

/* Os(Operating System) Select */

/* ZC-PcbaSystem */

/* end of Os(Operating System) Select */

/* Library Select */

/* Develop tools select */

#define TOOLCHAIN_GCC
#define TOOLCHAIN_GCC_PATH "/usr/bin/gcc"
#define TOOLCHAIN_GCC_TOOLS ""
/* end of Develop tools select */

#endif
