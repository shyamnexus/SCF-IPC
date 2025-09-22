
ifeq ($(PLATFORM), V100)
CROSS_COMPILER:=arm-hisiv100nptl-linux-
CROSS_LIB:=lib_v100
else ifeq ($(PLATFORM), V200)
CROSS_COMPILER:=arm-hisiv200-linux-
CROSS_LIB:=lib_v200
else ifeq ($(PLATFORM), V300A7)
CROSS_COMPILER:=arm-hisiv300-linux-
V300FLAG=a7
CROSS_LIB:=lib_v300
else ifeq ($(PLATFORM), V300A9)
CROSS_COMPILER:=arm-hisiv300-linux-
V300FLAG=a9
CROSS_LIB:=lib_v300-A9
else ifeq ($(PLATFORM), V310)
CROSS_COMPILER:=arm-histbv310-linux-
CROSS_LIB:=lib_v310
else ifeq ($(PLATFORM), V400)
CROSS_COMPILER:=arm-hisiv400-linux-
CROSS_LIB:=lib_v400
else ifeq ($(PLATFORM), V500A7)
CROSS_COMPILER:=arm-hisiv500-linux-
V500FLAG=a7
CROSS_LIB:=lib_v500
else ifeq ($(PLATFORM), V500A9)
CROSS_COMPILER:=arm-hisiv500-linux-
V500FLAG=a9
CROSS_LIB:=lib_v500-A9
else ifeq ($(PLATFORM), V510)
CROSS_COMPILER:=arm-hisiv510-linux-
CROSS_LIB:=lib_v510
else ifeq ($(PLATFORM), X200)
CROSS_COMPILER := arm-himix200-linux-
CROSS_LIB:=lib_x200
else ifeq ($(PLATFORM), MALL)
CROSS_COMPILER:=arm-hismall-linux-
else ifeq ($(PLATFORM), V5T)
CROSS_COMPILER:=arm_v5t_le-
else ifeq ($(PLATFORM), GNU)
CROSS_COMPILER:=arm-unknown-linux-uclibcgnueabi-
CROSS_LIB:=lib_gnueabihf
else
CROSS_LIB:=lib_x86
endif

PROJECT_ROOT:=$(shell pwd)

CORE_LIB_PATH:=../../../../core_lib
INTF_INC += -I$(CORE_LIB_PATH)/headeronly_lib/
INTF_INC += -I$(CORE_LIB_PATH)/headeronly_lib/config_store
INTF_INC += -I$(CORE_LIB_PATH)/boost
INTF_INC += -I$(CORE_LIB_PATH)/rapidjson
INTF_INC += -I$(CORE_LIB_PATH)/openssl
#INTF_INC += -I$(CORE_LIB_PATH)/curl

PROJECT_INC += -I$(PROJECT_ROOT)/
PROJECT_SRC += $(wildcard $(PROJECT_ROOT)/*.cpp)
#PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/curl/libs/$(CROSS_LIB)/libcurl.a
#PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/openssl/libs/$(CROSS_LIB)/libssl.a
#PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/openssl/libs/$(CROSS_LIB)/libcrypto.a

#CC:=$(CROSS_COMPILER)gcc
CPP:=$(CROSS_COMPILER)g++
AR:=$(CROSS_COMPILER)ar

CFLAGS += -D__LINUX -D_GNU_SOURCE  -D RAPIDJSON_NAMESPACE_END=you_should_include_hl_version_check_rapidjson_h_first} -lpthread

CPPFLAGS+=$(INTF_INC)
CPPFLAGS+=$(PROJECT_INC)
CPPFLAGS+=$(PROJECT_STATIC_LIB)


ifeq ($(CROSS_COMPILER), arm-himix200-linux-)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations -ffunction-sections -fdata-sections
endif
ifeq ($(CROSS_COMPILER),arm-hisiv100nptl-linux-)
CFLAGS += -O0
endif
ifeq ($(CROSS_COMPILER),arm-hisiv200-linux-)
CFLAGS +=-march=armv7-a -mcpu=cortex-a9
endif
ifeq ($(CROSS_COMPILER),arm-hisiv300-linux-)
CFLAGS += -g -pthread -Wall -D_MXML_ -DXLOCALE_NOT_USED
ifeq ($(V300FLAG), a7)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
ifeq ($(V300FLAG), a9)
CFLAGS += -mcpu=cortex-a9 -mfloat-abi=softfp -mfpu=neon -mno-unaligned-access -fno-aggressive-loop-optimizations -DHI_PLATFORM
endif
endif
ifeq ($(CROSS_COMPILER),arm-histbv310-linux-)
CFLAGS +=-mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=vfpv3-d16
endif
ifeq ($(CROSS_COMPILER),arm-histbv320-linux-)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=hard -mfpu=vfpv3-d16 -D_GNU_SOURCE -Wall -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections
endif
ifeq ($(CROSS_COMPILER),arm-hisiv400-linux-)
CFLAGS += -march=armv7-a -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
ifeq ($(CROSS_COMPILER),arm-hisiv500-linux-)
CFLAGS += -g  -pthread -Wall -D_MXML_ -DXLOCALE_NOT_USED
#3536C
ifeq ($(V500FLAG), a7a17)
CFLAGS += -mcpu=cortex-a17.cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
#3516C
ifeq ($(V500FLAG), a926)
CFLAGS += -mcpu=arm926ej-s  -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
#3519
ifeq ($(V500FLAG), a7)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
ifeq ($(V500FLAG), a9)
CFLAGS += -mcpu=cortex-a9 -mfloat-abi=softfp -mfpu=neon -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
endif
ifeq ($(CROSS_COMPILER),arm-hisiv510-linux-)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif

ifneq ($(TARGET),)
TARGET_FILE=$(TARGET)
else
TAGET_FILE:=test_a.out
endif
$(warning $(shell echo -e "$(TARGET_FILE) \033[0m"))
.PHONY:all
all:
	$(CPP) $(PROJECT_SRC) -o $(TARGET_FILE) $(CFLAGS) $(CPPFLAGS)  -lpthread -ldl -lrt
    
.PHONY:clean
clean:
	rm -rf $(TARGET_FILE)
    