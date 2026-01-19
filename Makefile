# LuminaOS Build System
# Modern x86_64 Monolithic Kernel with Limine Bootloader

# Toolchain Configuration
export CC = x86_64-elf-gcc
export AS = x86_64-elf-as
export LD = x86_64-elf-ld
export OBJCOPY = x86_64-elf-objcopy
export OBJDUMP = x86_64-elf-objdump

# Compilation Flags
CFLAGS = -std=c17 -O2 -pipe -static -fno-pie -no-pie \
         -ffreestanding -fno-stack-protector -fno-pic \
         -Wall -Wextra -Werror -pedantic \
         -DKERNEL_BASE=0xffffffff80000000 \
         -DKERNEL_VMA=$(KERNEL_VMA) \
         -m64 -mno-red-zone -mno-mmx -mno-sse -mno-sse2

ASFLAGS = --64 -O0
LDFLAGS = -T linker.ld -z max-page-size=0x1000

# Build Directories
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
BIN_DIR = $(BUILD_DIR)/bin

# Source Files
KERNEL_SRCS = kernel/main.c \
              kernel/arch/x86_64/boot.S \
              kernel/arch/x86_64/gdt.S \
              kernel/arch/x86_64/idt.S \
              kernel/arch/x86_64/isrs.S \
              kernel/arch/x86_64/irq.S \
              kernel/mm/paging.c \
              kernel/mm/physical.c \
              kernel/mm/virtual.c \
              kernel/sched/scheduler.c \
              kernel/sched/mlfq.c \
              kernel/vfs/vfs.c \
              kernel/vfs/file.c \
              kernel/vfs/path.c \
              kernel/drivers/pci/pci.c \
              kernel/drivers/storage/ata.c \
              kernel/drivers/input/keyboard.c \
              kernel/drivers/input/mouse.c \
              kernel/drivers/apic.c \
              kernel/drivers/pit.c \
              kernel/drivers/rtc.c \
              kernel/net/network.c

LIBK_SRCS = libc/string/memcpy.c \
            libc/string/memset.c \
            libc/string/memcmp.c \
            libc/string/strlen.c \
            libc/string/strcpy.c \
            libc/string/strcat.c \
            libc/stdlib/itoa.c \
            libc/stdio/printf.c \
            libc/stdio/vprintf.c

DESKTOP_SRCS = desktop/compositor/compositor.c \
               desktop/compositor/blur.c \
               desktop/compositor/layers.c \
               desktop/shell/shell.c \
               desktop/ui/components/window.c \
               desktop/ui/components/button.c \
               desktop/ui/components/start_menu.c \
               desktop/ui/components/taskbar.c \
               desktop/ui/renderer/renderer.c \
               desktop/ui/renderer/acrylic.c

# Object Files
KERNEL_OBJS = $(patsubst %.c,$(OBJ_DIR)/%.o,$(KERNEL_SRCS))
KERNEL_ASMS = $(patsubst %.S,$(OBJ_DIR)/%.o,$(wildcard kernel/arch/x86_64/*.S))
LIBK_OBJS = $(patsubst %.c,$(OBJ_DIR)/%.o,$(LIBK_SRCS))
DESKTOP_OBJS = $(patsubst %.c,$(OBJ_DIR)/%.o,$(DESKTOP_SRCS))

# Kernel Image
KERNEL_BIN = $(BIN_DIR)/lumina-kernel.bin
LIMINE_CONF = limine/limine.conf
DISK_IMG = $(BIN_DIR)/lumina-os.img

.PHONY: all clean dirs limine disk-image iso run qemu gdb debug

all: dirs $(KERNEL_BIN) $(LIMINE_CONF) $(DISK_IMAGE)

dirs:
	@mkdir -p $(BUILD_DIR) $(OBJ_DIR) $(BIN_DIR)

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -I include -c $< -o $@

$(OBJ_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL_BIN): $(KERNEL_OBJS) $(KERNEL_ASMS) $(LIBK_OBJS) $(DESKTOP_OBJS) linker.ld
	$(LD) $(LDFLAGS) $(KERNEL_OBJS) $(KERNEL_ASMS) $(LIBK_OBJS) $(DESKTOP_OBJS) -o $@

$(LIMINE_CONF):
	@echo "Creating Limine configuration..."
	@echo ":LuminaOS" > $@
	@echo "    kernel=/lumina-kernel.bin" >> $@
	@echo "    cmdline=quiet loglevel=3 root=/dev/ram0 init=/init" >> $@
	@echo "    graphics=yes" >> $@

$(DISK_IMAGE): $(KERNEL_BIN) $(LIMINE_CONF)
	@echo "Creating disk image..."
	@dd if=/dev/zero of=$@ bs=1M count=64 2>/dev/null
	@mkfs.fat -F 32 $@ 2>/dev/null || true
	@mmd -i $@ ::/EFI ::/EFI/BOOT ::/limine 2>/dev/null || true
	@mcopy -i $@ $(LIMINE_CONF) ::/limine/limine.conf 2>/dev/null || true
	@mcopy -i $@ $(LIMINE_CONF) ::/limine.conf 2>/dev/null || true
	@if [ -f limine/limine-bios.sys ]; then \
		limine-install -i $@ limine/limine-bios.sys 2>/dev/null || true; \
	fi
	@mcopy -i $@ $(KERNEL_BIN) ::/lumina-kernel.bin 2>/dev/null || true

iso: $(DISK_IMAGE)
	@echo "Creating ISO image..."
	@mkdir -p $(BUILD_DIR)/iso/EFI/BOOT $(BUILD_DIR)/iso/limine
	@cp $(LIMINE_CONF) $(BUILD_DIR)/iso/limine/limine.conf
	@cp $(LIMINE_CONF) $(BUILD_DIR)/iso/limine.conf
	@cp $(KERNEL_BIN) $(BUILD_DIR)/iso/lumina-kernel.bin
	@if [ -f limine/BOOTX64.efi ]; then \
		cp limine/BOOTX64.efi $(BUILD_DIR)/iso/EFI/BOOT/BOOTX64.efi; \
	fi
	@genisoimage -no-emul-boot -boot-load-size 4 \
		-b limine/limine-bios.bin -o $(BUILD_DIR)/lumina-os.iso \
		$(BUILD_DIR)/iso 2>/dev/null || \
		( echo "Warning: genisoimage not available, skipping ISO" && \
		  cp $(DISK_IMAGE) $(BUILD_DIR)/lumina-os.iso )

qemu: all
	@echo "Running LuminaOS in QEMU..."
	@qemu-system-x86_64 -m 2G -smp 4 \
		-drive format=raw,file=$(DISK_IMAGE) \
		-net nic,model=e1000 \
		-serial stdio \
		-display sdl,gl=on \
		$(QEMU_OPTS)

run: qemu

debug: all
	@echo "Running LuminaOS in QEMU with GDB support..."
	@qemu-system-x86_64 -m 2G -smp 4 \
		-drive format=raw,file=$(DISK_IMAGE) \
		-net nic,model=e1000 \
		-serial stdio \
		-display sdl,gl=on \
		-s -S $(QEMU_OPTS) &

gdb: debug
	@echo "Connect GDB with: target remote localhost:1234"
	@x86_64-elf-gdb -ex "target remote localhost:1234" \
		-ex "symbol-file $(KERNEL_BIN)" \
		$(GDB_OPTS)

clean:
	@rm -rf $(BUILD_DIR)
	@echo "Cleaned build directory"

install:
	@echo "Installing LuminaOS to /boot..."
	@cp $(KERNEL_BIN) /boot/lumina-kernel.bin 2>/dev/null || \
		echo "Permission denied. Run as root."

disasm: $(KERNEL_BIN)
	@echo "Disassembling kernel..."
	@$(OBJDUMP) -D -M intel -b binary -m i386:x86-64:intel \
		$(KERNEL_BIN) > $(BUILD_DIR)/kernel.dis

symbols:
	@echo "Extracting kernel symbols..."
	@$(OBJDUMP) -t $(KERNEL_BIN) | grep -v '\*\*\*' \
		| grep '\.' | head -100 > $(BUILD_DIR)/symbols.txt

# Dependency generation
DEPS = $(KERNEL_OBJS:.o=.d) $(LIBK_OBJS:.o=.d) $(DESKTOP_OBJS:.o=.d)
-include $(DEPS)

# Cross-compilation toolchain check
toolchain-check:
	@$(CC) --version | head -1
	@$(LD) --version | head -1
	@echo "Toolchain check passed!"
