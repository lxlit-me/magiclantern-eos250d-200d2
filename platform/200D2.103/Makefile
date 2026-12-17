MODEL = 200D2
FW_VERSION = 103

TOP_DIR = ../..

AUTOEXEC_BASE = 0x800000
FIR_BASE = 0x800120

# Canon EOS 200D Mark II / 250D (ModelId 0x80000436, Firmware 1.0.3, CCF20103.FIR)
FIRMWARE_ID = 0x80000436
CANON_FIR = CCF20103.FIR
ROMBASEADDR = 0xE0000000
MAIN_FIRMWARE_ADDR = 0xE0040000

# user_mem_start from cstart (0xe00400fc):
# r5 = [0xe00400e0] = 0xd8da8; + 0x800 -> 0xd95a8; aligned up to 0x10 -> 0xd95b0
RESTARTSTART = 0xD95B0

# Cortex-A9 / ARMv7-A, firmware & ML compiled as Thumb-2
CFLAGS_PLATFORM = -mthumb -mlong-calls
PLATFORM_ARCH = armv7-a

ML_BOOT_OBJ = boot-d678.o
ML_BITRATE_OBJ = bitrate.o
ML_AF_PATTERNS_OBJ = n
ML_BOOTFLAGS_OBJ = n
ML_AUDIO_OBJ = audio-ak.o
ML_ZEBRA_OBJ = y
ML_SRC_EXTRA_OBJS += $(BUILD_DIR)/function_overrides.o $(BUILD_DIR)/stage1_stubs.o

include ../Makefile

autoexec.bin: $(BUILD_DIR)/autoexec.bin
	$(CP) $< $@

all: autoexec.bin $(BUILD_DIR)/$(ML_MODULES_SYM_NAME)

.DEFAULT_GOAL := all
