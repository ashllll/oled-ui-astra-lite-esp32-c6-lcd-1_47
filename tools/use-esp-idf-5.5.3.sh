#!/usr/bin/env sh

export IDF_PATH=$HOME/.platformio/packages/framework-espidf@3.50503.0
export IDF_TOOLS_PATH=$HOME/.espressif
export IDF_PYTHON_ENV_PATH=$HOME/.espressif/python_env/idf5.5_py3.9_env
export ESP_ROM_ELF_DIR=$HOME/.espressif/tools/esp-rom-elfs/20241011

export PATH="$IDF_PATH/tools:$IDF_TOOLS_PATH/tools/cmake/3.30.2/CMake.app/Contents/bin:$HOME/.platformio/packages/toolchain-riscv32-esp@14.2.0+20251107/bin:$PATH"

idf.py() {
  "$IDF_PYTHON_ENV_PATH/bin/python" "$IDF_PATH/tools/idf.py" "$@"
}
