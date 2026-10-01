SHELL = cmd.exe
.SHELLFLAGS = /C

#======== Paths ==============#
SRC  = main.c
SRC += asf/source/startup_samd21.c
SRC += asf/source/system_samd21.c

INC  = -Iasf/include
INC += -Iasf/source
INC += -Iasf/cmsis

LDSCRIPT = samd21e18a_bootloader.ld
PORT = COM7

#======== MCU Settings =======#
MCPU = cortex-m0plus
F_CPU = 48000000UL
BAUD = 115200

#======== Toolchain =========#
CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
BOSSAC = $(LOCALAPPDATA)\Arduino15\packages\adafruit\tools\bossac\1.8.0-48-gb176eee\bossac.exe

main.elf: $(SRC) $(LDSCRIPT)
	$(CC) -mcpu=$(MCPU) -mthumb -D__SAMD21E18A__ -DF_CPU=$(F_CPU) -DBAUD_RATE=$(BAUD) -Os -Wall -Wextra $(INC) $(SRC) -T$(LDSCRIPT) -Wl,--gc-sections --specs=nano.specs --specs=nosys.specs -o main.elf

main.hex: main.elf
	$(OBJCOPY) -O ihex main.elf main.hex
	
main.bin: main.elf
	$(OBJCOPY) -O binary main.elf main.bin

flash: main.bin
	$(BOSSAC) -i -d --port=$(PORT) -U -i --offset=0x2000 -w -v main.bin -R
	
clean:
	del /Q main.elf main.hex main.bin 2>nul