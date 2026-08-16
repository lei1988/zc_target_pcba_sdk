/**
 * @file    stub_syscalls_lib.c
 * @brief   交付给客户的静态库中，newlib 系统调用符号的占位说明（本文件不参与编译）
 *
 * 重要：本文件不会被 SConscript 编译，仅作为文档存在。
 *
 * 交付给客户的静态库版本里，_write/_read/_sbrk/_exit 等 newlib 系统调用
 * 一律不提供任何实现——客户工程自己的启动代码/HAL 库/RTOS 移植层通常已经
 * 提供了这些符号的真实实现，我方静态库如果也定义同名符号，链接时会直接
 * 报重复定义错误（这正是 pcba_sdk产品定义说明.md 第八节"风险一"的具体
 * 表现之一，不限于中断向量，普通 libc 符号一样会冲突）。
 *
 * self_test/syscalls_test.c 是仅用于本机自测可执行文件（TARGET_EXEC_FILE）
 * 的实现，SConscript 里通过 GetDepend(['TARGET_EXEC_FILE']) 判断只在生成
 * 自测可执行文件时才编译进去，生成静态库（LIBRARY_FILE）时不包含该文件，
 * 从源头上避免符号冲突，因此这里不需要、也不应该有另一份"空实现"占位代码。
 */
