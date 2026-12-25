enable_language(ASM)
set(CUBE_F4 "$ENV{USERPROFILE}/STM32Cube/Repository/STM32Cube_FW_F4_V1.28.3"
    CACHE PATH "Unpacked STM32CubeF4 package root")
file(TO_CMAKE_PATH "${CUBE_F4}" sdk)
set(example "${sdk}/Projects/STM32F429I-Discovery/Examples/BSP")
set(ide "${example}/STM32CubeIDE")
set(bsp "${sdk}/Drivers/BSP/STM32F429I-Discovery")
set(hal "${sdk}/Drivers/STM32F4xx_HAL_Driver")
set(cmsis "${sdk}/Drivers/CMSIS")
set(linker "${ide}/STM32F429ZITX_FLASH.ld")
if(NOT EXISTS "${linker}")
  message(FATAL_ERROR "Set -DCUBE_F4=... to STM32Cube_FW_F4_V1.28.3 including Projects and Drivers")
endif()
find_program(ARM_SIZE arm-none-eabi-size REQUIRED)
find_program(ARM_COPY arm-none-eabi-objcopy REQUIRED)
# Reserve space for nested circuit scans and interrupt entry. Leave the SDK untouched.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${linker}")
file(READ "${linker}" script)
string(REPLACE "_Min_Stack_Size = 0x400;" "_Min_Stack_Size = 0x1000;" script "${script}")
set(linker "${CMAKE_CURRENT_BINARY_DIR}/STM32F429ZITX_FLASH.ld")
file(CONFIGURE OUTPUT "${linker}" CONTENT "@script@" @ONLY)
add_library(discovery OBJECT
  "${ide}/Example/Startup/startup_stm32f429zitx.s"
  "${example}/Src/system_stm32f4xx.c"
  "${bsp}/stm32f429i_discovery.c"
  "${bsp}/stm32f429i_discovery_lcd.c"
  "${bsp}/stm32f429i_discovery_sdram.c"
  "${sdk}/Drivers/BSP/Components/ili9341/ili9341.c"
  "${ide}/Example/User/syscalls.c"
  "${ide}/Example/User/sysmem.c"
  "${hal}/Src/stm32f4xx_ll_fmc.c"
  "${hal}/Src/stm32f4xx_hal.c")
foreach(module cortex dma dma2d flash flash_ex gpio i2c ltdc ltdc_ex pwr pwr_ex
               rcc rcc_ex rng sdram spi tim tim_ex)
  target_sources(discovery PRIVATE "${hal}/Src/stm32f4xx_hal_${module}.c")
endforeach()
set_target_properties(discovery PROPERTIES C_EXTENSIONS ON)
target_compile_definitions(discovery PUBLIC STM32F429xx USE_HAL_DRIVER USE_STM32F429I_DISCO
  HAL_RNG_MODULE_ENABLED HAL_TIM_MODULE_ENABLED)
target_include_directories(discovery SYSTEM PUBLIC "${example}/Inc" "${hal}/Inc"
  "${cmsis}/Include" "${cmsis}/Device/ST/STM32F4xx/Include" "${bsp}")
add_executable(ThirtySix Firmware/Core/main.c ${APP}/Platform/STM32/board.c)
strict(ThirtySix)
target_link_libraries(ThirtySix PRIVATE circuit_drop discovery)
set_target_properties(ThirtySix PROPERTIES SUFFIX ".elf" LINK_DEPENDS "${linker}")
target_link_options(ThirtySix PRIVATE "-T${linker}" "-Wl,-Map=ThirtySix.map" -Wl,--print-memory-usage)
add_custom_command(TARGET ThirtySix POST_BUILD
  COMMAND "${ARM_SIZE}" $<TARGET_FILE:ThirtySix>
  COMMAND "${ARM_COPY}" -O ihex $<TARGET_FILE:ThirtySix> ThirtySix.hex
  COMMAND "${ARM_COPY}" -O binary $<TARGET_FILE:ThirtySix> ThirtySix.bin
  BYPRODUCTS ThirtySix.bin ThirtySix.hex VERBATIM)

# Export the same source list for the optional native CubeIDE project.
get_target_property(includes discovery INCLUDE_DIRECTORIES)
get_target_property(symbols discovery COMPILE_DEFINITIONS)
set(manifest "template=${ide}\nlinker=${linker}\ninclude=${CMAKE_SOURCE_DIR}/${APP}\n")
foreach(dir IN LISTS includes)
  string(APPEND manifest "include=${dir}\n")
endforeach()
foreach(symbol IN LISTS symbols)
  string(APPEND manifest "define=${symbol}\n")
endforeach()
foreach(target circuit_drop ThirtySix discovery)
  get_target_property(sources ${target} SOURCES)
  foreach(source IN LISTS sources)
    get_filename_component(path "${source}" ABSOLUTE)
    string(APPEND manifest "source=${path}\n")
  endforeach()
endforeach()
file(CONFIGURE OUTPUT "cubeide.txt" CONTENT "@manifest@" @ONLY)
