#
# Makefile
#
CC = arm-linux-gcc
LVGL_DIR_NAME ?= lvgl
LVGL_DIR ?= ${shell pwd}
CFLAGS ?= -O3 -g0 -I$(LVGL_DIR)/ -I$(LVGL_DIR)/src/inc -I/home/gec/tools/include/freetype2  -Wall -Wshadow -Wundef -Wmissing-prototypes -Wno-discarded-qualifiers -Wall -Wextra -Wno-unused-function -Wno-error=strict-prototypes -Wpointer-arith -fno-strict-aliasing -Wno-error=cpp -Wuninitialized -Wmaybe-uninitialized -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wno-cast-qual -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wformat-security -Wno-ignored-qualifiers -Wno-error=pedantic -Wno-sign-compare -Wno-error=missing-prototypes -Wdouble-promotion -Wclobbered -Wdeprecated -Wempty-body -Wtype-limits -Wstack-usage=2048 -Wno-unused-value -Wno-unused-parameter -Wno-missing-field-initializers -Wuninitialized -Wmaybe-uninitialized -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wtype-limits -Wsizeof-pointer-memaccess -Wno-format-nonliteral -Wpointer-arith -Wno-cast-qual -Wmissing-prototypes -Wunreachable-code -Wno-switch-default -Wreturn-type -Wmultichar -Wno-discarded-qualifiers -Wformat-security -Wno-ignored-qualifiers -Wno-sign-compare -std=c99

LDFLAGS += -lm  -L/home/gec/tools/lib -lfreetype
BIN = demo

## 移除 usrcode/build 目录，直接编译 src 源码

#Collect the files to compile
MAINSRC = ./main.c lv_font_source_han_sans_bold_20.c chinese_ziku.c

# 应用源码拆分：src 根目录与 src/img 目录
APP_SRC_ROOT = ${shell find $(LVGL_DIR)/src -maxdepth 1 -name '*.c'}
APP_SRC_IMG  = ${shell find $(LVGL_DIR)/src/img -maxdepth 1 -name '*.c'}

# 为 src 根目录的对象文件设置专用输出目录（不包含 img 内的）
APP_OBJ_DIR  = $(LVGL_DIR)/src/build

include $(LVGL_DIR)/lvgl/lvgl.mk
include $(LVGL_DIR)/lv_drivers/lv_drivers.mk

CSRCS +=$(LVGL_DIR)/mouse_cursor_icon.c 

OBJEXT ?= .o

AOBJS = $(ASRCS:.S=$(OBJEXT))
COBJS = $(CSRCS:.c=$(OBJEXT))

MAINOBJ = $(MAINSRC:.c=$(OBJEXT))

# 将 src 根目录的 .c 编译为 src/build/*.o；img 下的 .c 仍在原位生成 .o
APPOBJS_ROOT = $(patsubst $(LVGL_DIR)/src/%.c,$(APP_OBJ_DIR)/%.o,$(APP_SRC_ROOT))
APPOBJS_IMG  = $(APP_SRC_IMG:.c=$(OBJEXT))
APPOBJS      = $(APPOBJS_ROOT) $(APPOBJS_IMG)

SRCS = $(ASRCS) $(CSRCS) $(MAINSRC) $(APP_SRC_ROOT) $(APP_SRC_IMG)
OBJS = $(AOBJS) $(COBJS)

## MAINOBJ -> OBJFILES

all: default

## 直接编译源文件

%.o: %.c
	@$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC $<"

# 专用规则：将 src 根目录的 .c 编译到 src/build/*.o（自动创建目录）
$(APP_OBJ_DIR)/%.o: $(LVGL_DIR)/src/%.c
	@mkdir -p $(APP_OBJ_DIR)
	@$(CC) $(CFLAGS) -c $< -o $@
	@echo "CC $< -> $@"
    
default: $(AOBJS) $(COBJS) $(MAINOBJ) $(APPOBJS)
	$(CC) -o $(BIN) $(MAINOBJ) $(AOBJS) $(COBJS) $(APPOBJS) $(LDFLAGS)

clean: 
	rm -f $(BIN) $(AOBJS) $(COBJS) $(MAINOBJ) $(APPOBJS)
	rm -rf $(APP_OBJ_DIR)

.PHONY: all default clean