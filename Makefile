# (C) 2026, Cornell University
# All rights reserved.

# 工具链定义
QEMU        	= tool_chain/xpack-qemu-riscv-8.2.2-1/bin/qemu-system-riscv32
RISCV_CC    	= tool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/bin/riscv-none-elf-gcc
OBJDUMP     	= tool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/bin/riscv-none-elf-objdump
OBJCOPY     	= tool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/bin/riscv-none-elf-objcopy

# 可配置参数（支持命令行覆盖）
ARCH		?= riscv32
OUTDIR		?= out
TARGET		?= my_os

# 路径定义
LDS		:= arch/$(ARCH)/$(ARCH)_os.lds

# 源文件目录（新增目录在此添加）
SRC_DIRS     := . kernel driver/device driver/tty subsystem/terminnal arch/riscv32 kernel/preemptive_sched

# C 和汇编源文件自动收集
C_SOURCES    := $(foreach dir,$(SRC_DIRS),$(wildcard $(dir)/*.c))
ASM_SOURCES  := $(wildcard arch/$(ARCH)/*.s)

# 头文件搜索路径
INC_DIRS    	:= $(SRC_DIRS) arch/$(ARCH)
INC_DIRS		+=  include


# 目标文件列表（带输出目录前缀）
OBJ_DIR		:= $(OUTDIR)/obj
ELF_FILE	:= $(OUTDIR)/$(TARGET).elf
BIN_FILE	:= $(OUTDIR)/$(TARGET).bin
LST_FILE	:= $(OUTDIR)/$(TARGET).lst

# 编译对象列表
C_OBJECTS	:= $(addprefix $(OBJ_DIR)/, $(C_SOURCES:.c=.o))
ASM_OBJECTS	:= $(addprefix $(OBJ_DIR)/, $(notdir $(ASM_SOURCES:.s=.o)))
OBJECTS		:= $(C_OBJECTS) $(ASM_OBJECTS)

# 编译选项
LDFLAGS    	= -nostdlib
CFLAGS      	= -march=rv32ima_zicsr -mabi=ilp32 -ffunction-sections -fdata-sections \
		  -fdiagnostics-show-option -fno-builtin $(addprefix -I, $(INC_DIRS)) \
		  -Itool_chain/xpack-riscv-none-elf-gcc-14.2.0-3/riscv-none-elf/include
DEBUG_FLAGS	= --source --all-headers --demangle --line-numbers --wide

# 默认目标
all: $(BIN_FILE)

# 创建输出目录和所有目标子目录
OBJ_SUBDIRS := $(sort $(dir $(C_OBJECTS) $(ASM_OBJECTS)))
$(shell mkdir -p $(OBJ_SUBDIRS) $(OUTDIR))

# C文件编译规则
$(OBJ_DIR)/%.o: %.c
	@printf "  [CC]    $<\n"
	$(RISCV_CC) $(CFLAGS) -c -o $@ $<

# 汇编文件编译规则
$(OBJ_DIR)/%.o: %.s
	@printf "  [AS]    $<\n"
	$(RISCV_CC) $(CFLAGS) -c -o $@ $<

# 汇编文件（带路径）编译规则
$(OBJ_DIR)/%.o: arch/$(ARCH)/%.s
	@printf "  [AS]    $<\n"
	$(RISCV_CC) $(CFLAGS) -c -o $@ $<

# 链接规则
$(ELF_FILE): $(OBJECTS) $(LDS)
	@printf "  [LD]    $@\n"
	$(RISCV_CC) $(CFLAGS) $(LDFLAGS) -T$(LDS) -o $@ $(OBJECTS) -lc -lgcc

# 生成列表文件
$(LST_FILE): $(ELF_FILE)
	@printf "  [OBJDUMP] $@\n"
	$(OBJDUMP) $(DEBUG_FLAGS) $< > $@

# 生成二进制镜像
$(BIN_FILE): $(ELF_FILE)
	@printf "  [OBJCOPY] $@\n"
	$(OBJCOPY) -O binary $< $@

# QEMU运行目标
qemu: $(BIN_FILE)
	@echo "-------- Run $(TARGET) on QEMU --------"
	$(QEMU) -nographic -machine virt -smp 1 -m 4M -bios $<

# 清理规则
clean:
	@printf "  [CLEAN] Removing build artifacts\n"
	rm -rf $(OUTDIR)

# 生成 clangd 索引所需的 compile_commands.json（供 Zed / VS Code 等编辑器使用）
compiledb:
	@printf "  [COMPILEDB] Generating compile_commands.json\n"
	compiledb make -B -n

# 伪目标声明
.PHONY: all clean qemu compiledb
.SECONDARY: $(OBJECTS) $(ELF_FILE) $(LST_FILE)
