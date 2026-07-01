# stc_test

STM32CubeIDE project for STM32F103RBTx firmware.

## Build

1. Install STM32CubeIDE with STM32Cube FW_F1 support.
2. Clone this repository.
3. Open STM32CubeIDE.
4. Use `File -> Import -> Existing Projects into Workspace`.
5. Select the cloned repository root.
6. Build the `Debug` or `Release` configuration.

The repository keeps source files, CubeMX project metadata, the linker script, CMSIS, and STM32 HAL drivers. Generated build directories such as `Debug/` and `Release/` are intentionally ignored because they contain local machine paths.

## Notes

- Target MCU: STM32F103RBTx.
- Main configuration file: `stc_test.ioc`.
- Linker script: `STM32F103RBTX_FLASH.ld`.
- The last 1 KB Flash page is reserved for persistent settings.
