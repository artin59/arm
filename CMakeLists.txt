cmake_minimum_required(VERSION 3.16)
set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/stm32-cmake/cmake/stm32_gcc.cmake)

if (NOT DEFINED STM32_CUBE_F3_PATH)
	set(STM32_CUBE_F3_PATH ${CMAKE_CURRENT_SOURCE_DIR}/STM32CubeF3)
endif ()

if (NOT DEFINED FREERTOS_PATH)
	set(FREERTOS_PATH ${CMAKE_CURRENT_SOURCE_DIR}/FreeRTOS-Kernel)
endif ()

project(firmware C ASM)

find_package(CMSIS COMPONENTS STM32F302 REQUIRED)
find_package(FreeRTOS COMPONENTS ARM_CM4F REQUIRED)

add_custom_command(
	OUTPUT "linker.ld"
	COMMAND ${CMAKE_COMMAND} -E copy
	${CMAKE_SOURCE_DIR}/linker.ld
	${CMAKE_CURRENT_BINARY_DIR}/linker.ld)

add_custom_target(linker_script
	DEPENDS "linker.ld"
)

add_executable(firmware_sparkmax
	main.c
	sys.c
	led.c
	button.c
	adc.c
	analog.c
	spi.c
	drv8320.c
	pwm_enc.c
	encoder.c
	can.c
	message.c
	output.c
	control.c
	ntc.c
	pid.c
)
target_link_libraries(firmware_sparkmax
	CMSIS::STM32::F302xC
	FreeRTOS::ARM_CM4F
)
target_compile_definitions(firmware_sparkmax PUBLIC BOARD_SPARKMAX)
target_compile_options(firmware_sparkmax PRIVATE -g3)
target_compile_options(firmware_sparkmax PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(firmware_sparkmax PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_options(firmware_sparkmax PRIVATE -Xlinker -Map=firmware_sparkmax.map)
stm32_add_linker_script(firmware_sparkmax PRIVATE linker_app_sparkmax.ld)
add_dependencies(firmware_sparkmax linker_script)

add_executable(bootloader_sparkmax
	bootloader.c
	sys.c
	led.c
	can.c
	message.c
	crc.c
	flash.c
)
target_link_libraries(bootloader_sparkmax
	CMSIS::STM32::F302xC
)
target_compile_definitions(bootloader_sparkmax PUBLIC BOARD_SPARKMAX)
target_compile_definitions(bootloader_sparkmax PRIVATE NO_RTOS)
target_compile_options(bootloader_sparkmax PRIVATE -nostdlib)
target_compile_options(bootloader_sparkmax PRIVATE -O3 -g3)
target_compile_options(bootloader_sparkmax PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(bootloader_sparkmax PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_options(bootloader_sparkmax PRIVATE -nostdlib -ffreestanding)
target_link_options(bootloader_sparkmax PRIVATE -Xlinker -Map=bootloader_sparkmax.map)
stm32_add_linker_script(bootloader_sparkmax PRIVATE linker_bl_sparkmax.ld)
add_dependencies(bootloader_sparkmax linker_script)

add_executable(firmware_vroom2
	main.c
	sys.c
	led.c
	button.c
	adc.c
	analog.c
	spi.c
	tle5012b.c
	encoder.c
	can.c
	message.c
	output.c
	control.c
	ntc.c
	pid.c
)
target_link_libraries(firmware_vroom2
	CMSIS::STM32::F302x8
	FreeRTOS::ARM_CM4F
)
target_compile_definitions(firmware_vroom2 PUBLIC BOARD_VROOM2)
target_compile_options(firmware_vroom2 PRIVATE -O3 -g3)
target_compile_options(firmware_vroom2 PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(firmware_vroom2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_options(firmware_vroom2 PRIVATE -Xlinker -Map=firmware_vroom2.map)
stm32_add_linker_script(firmware_vroom2 PRIVATE linker_app_vroom2.ld)
add_dependencies(firmware_vroom2 linker_script)

add_executable(bootloader_vroom2
	bootloader.c
	sys.c
	led.c
	can.c
	message.c
	crc.c
	flash.c
)
target_link_libraries(bootloader_vroom2
	CMSIS::STM32::F302x8
)
target_compile_definitions(bootloader_vroom2 PUBLIC BOARD_VROOM2)
target_compile_definitions(bootloader_vroom2 PRIVATE NO_RTOS)
target_compile_options(bootloader_vroom2 PRIVATE -nostdlib)
target_compile_options(bootloader_vroom2 PRIVATE -O3 -g3)
target_compile_options(bootloader_vroom2 PRIVATE -Wall -Wextra -Wpedantic)
target_include_directories(bootloader_vroom2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_options(bootloader_vroom2 PRIVATE -nostdlib -ffreestanding)
target_link_options(bootloader_vroom2 PRIVATE -Xlinker -Map=bootloader_vroom2.map)
stm32_add_linker_script(bootloader_vroom2 PRIVATE linker_bl_vroom2.ld)
add_dependencies(bootloader_vroom2 linker_script)
