
ifeq ($(PLATFORM), V320)
CROSS_COMPILER:=arm-histbv320-linux-
CROSS_LIB:=lib_v320
else ifeq ($(PLATFORM), V400)
CROSS_COMPILER:=arm-hisiv400-linux-
CROSS_LIB:=lib_v400
else ifeq ($(PLATFORM), V500)
CROSS_COMPILER:=arm-hisiv500-linux-
CROSS_LIB:=lib_v500
else ifeq ($(PLATFORM), CA9)
CROSS_COMPILER:=arm-ca9-linux-gnueabihf-
CROSS_LIB:=lib_nt-ca9
else
CROSS_LIB:=lib_x86
endif

PROJECT_ROOT:=$(shell pwd)


CORE_LIB_PATH:=/home/chendanping/nfs/code/core_lib_normal
CORE_LIB_PATH_light:=/home/chendanping/nfs/code/core_lib_light
INTF_INC += -I$(CORE_LIB_PATH_light)/headeronly_lib/
INTF_INC += -I$(CORE_LIB_PATH)/boost
INTF_INC += -I$(CORE_LIB_PATH_light)/headeronly_lib/rtsp
INTF_INC += -I$(CORE_LIB_PATH)/openssl
INTF_INC += -I$(CORE_LIB_PATH)/rapidjson
INTF_INC += -I$(CORE_LIB_PATH)/curl
INTF_INC += -I$(CORE_LIB_PATH)/ssh
INTF_INC += -I$(CORE_LIB_PATH)/zlib
INTF_INC += -I$(CORE_LIB_PATH)/securec

PROJECT_INC += -I$(PROJECT_ROOT)/
PROJECT_SRC += $(wildcard $(PROJECT_ROOT)/*.cpp)

PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/curl/libs/$(CROSS_LIB)/libcurl.a
PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/ssh/libs/$(CROSS_LIB)/libssh2.a
PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/zlib/libs/$(CROSS_LIB)/libz.a
PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/openssl/libs/$(CROSS_LIB)/libssl.a

PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/openssl/libs/$(CROSS_LIB)/libcrypto.a
PROJECT_STATIC_LIB += $(CORE_LIB_PATH)/securec/libs/$(CROSS_LIB)/libsecurec.a

#CC:=$(CROSS_COMPILER)gcc
CPP:=$(CROSS_COMPILER)g++
AR:=$(CROSS_COMPILER)ar

CPPFLAGS+=$(INTF_INC)
CPPFLAGS+=$(PROJECT_INC)
CPPFLAGS+=$(PROJECT_STATIC_LIB)


ifeq ($(CROSS_COMPILER),arm-histbv320-linux-)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=hard -mfpu=vfpv3-d16 -fstack-protector-strong -fPIE -DHI -DARCH_ARM_V7
endif
ifeq ($(CROSS_COMPILER),arm-hisiv400-linux-)
CFLAGS += -march=armv7-a -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations -fstack-protector-all -fPIE -DHI -DARCH_ARM_V7
endif
ifeq ($(CROSS_COMPILER),arm-hisiv500-linux-)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations -fstack-protector-strong -fPIE -DHI -DARCH_ARM_V7
endif
ifeq ($(CROSS_COMPILER),arm-ca9-linux-gnueabihf-)
CFLAGS += -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard -ftree-vectorize -fno-builtin -fno-common -Wformat=1 -Wno-psabi  -D_BSP_NA51068_ -DNT -DARCH_ARM_V7 
endif

ifneq ($(TARGET),)
TARGET_FILE=$(TARGET)
else
TAGET_FILE:=test_a.out
endif
$(warning $(shell echo -e "$(TARGET_FILE) \033[0m"))
.PHONY:all
all:
	$(CPP) $(PROJECT_SRC) -o $(TARGET_FILE) $(CPPFLAGS) $(CFLAGS) -lpthread -ldl -lrt  -Wall -W -Werror=unused-variable -O2 -Wformat=1 -std=gnu++11
    
.PHONY:clean
clean:
	rm -rf $(TARGET_FILE)
    