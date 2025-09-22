PROJDIR = .
LIBSDIR = /home/abiao/win-share-svn/nvr/device/corelib/openssl/libs
SEC_DIR = /home/abiao/win-share-svn/nvr/device/corelib/securec/libs
CORE_LIB_DIR=/home/abiao/win-share-svn/nvr/device/corelib
INCS += -I$(CORE_LIB_DIR)/headeronly_lib
INCS += -I$(CORE_LIB_DIR)/openssl
INCS += -I$(CORE_LIB_DIR)/boost
INCS += -I$(CORE_LIB_DIR)/headeronly_lib/gb28181_north
INCS += -I$(CORE_LIB_DIR)/securec

#
# if need update the svn release ,set 'RELEASE_PATH' 
# remove all of the '#' before RELEASE_PATH 
# remove the '#' before cp command with the RELEASE_PATH  line  
# the release path is http://172.18.1.242/svn/RS-DEVICE-MODULE/network-module/release/dyndns/

#RELEASE_PATH:=/home/lipeiquan/svn-co-release/dyndns/1.1.1

#CROSS_COMPILER = arm-hismall-linux-
#CROSS_COMPILER = arm-hisiv100nptl-linux-
#CROSS_COMPILER = arm-unknown-linux-uclibcgnueabi-
#CROSS_COMPILER = arm-hisiv300-linux-
#CROSS_COMPILER = arm-hisiv200-linux-
#CROSS_COMPILER = arm-himix200-linux-
#CROSS_COMPILER = arm-hisiv500-linux-
#CROSS_COMPILER = arm-hisiv400-linux-
#CROSS_COMPILER = arm-histbv320-linux-
#CROSS_COMPILER = arm-hisiv510-linux-
#CROSS_COMPILER = arm-ca53-linux-gnueabihf-
#CROSS_COMPILER = aarch64-himix200-linux-

CC = $(CROSS_COMPILER)g++
AR = $(CROSS_COMPILER)ar
RANLIB = $(CROSS_COMPILER)ranlib
CFLAGS += -std=gnu++11 -Wall -g $(INCS) #-m32
LIBDIR := $(LIBSDIR)/lib_x86
SECDIR := $(SEC_DIR)/lib_x86
#PT := a7

ifeq ($(CROSS_COMPILER),aarch64-himix200-linux-)
CFLAGS += -mcpu=cortex-a53 -fno-aggressive-loop-optimizations -ldl -ffunction-sections -fdata-sections -O2 -fstack-protector-strong -fPIC  -DHI -DARCH_ARM_V7 -fpermissive
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x200-a53_64

LIBDIR=/home/abiao/win-share-svn/nvr/device/corelib/openssl/libs/lib_x200-a53_64
SECDIR=/home/abiao/win-share-svn/nvr/device/corelib/securec/libs/lib_x200-a53_64
endif



ifeq ($(CROSS_COMPILER), arm-ca53-linux-gnueabihf-)
CFLAGS += -march=armv8-a -mtune=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=hard -ftree-vectorize -fno-builtin -fno-common -O2
endif

ifeq ($(CROSS_COMPILER), arm-hismall-linux-)
RELEASE_PATH := $(RELEASE_PATH)/arm-hismall
LIBDIR:=$(LIBSDIR)/hismall
endif
ifeq ($(CROSS_COMPILER), arm-unknown-linux-uclibcgnueabi-)
RELEASE_PATH := $(RELEASE_PATH)/arm-unknown
LIBDIR:=$(LIBSDIR)/unknown
endif

ifeq ($(CROSS_COMPILER),arm-hisiv100nptl-linux-)
CFLAGS += -O0
endif

ifeq ($(CROSS_COMPILER),arm-hisiv200-linux-)
CFLAGS +=-march=armv7-a -mcpu=cortex-a9
endif

ifeq ($(CROSS_COMPILER), arm-himix200-linux-)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations -ffunction-sections -fdata-sections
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
LIBDIR=/home/abiao/win-share-svn/nvr/device/corelib/openssl/libs/lib_v400
SECDIR=/home/abiao/win-share-svn/nvr/device/corelib/securec/libs/lib_v400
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

TARGET=$(PROJDIR)/testexe
DEPDIR := $(LIBDIR)/libssl.a $(LIBDIR)/libcrypto.a $(SECDIR)/libsecurec.a -lpthread -ldl -lrt
DEPFILE = deps
.PHONY:all
all: $(TARGET)


$(TARGET): 
	$(CC) $(CFLAGS) $(INCSDIR)  demo_main.cpp -o $@ $(DEPDIR)
	
.PHONY:clean

clean:
	rm -fr $(LIBNAME) 
	rm -fr $(OBJS)
	rm -fr $(DEPFILE)
	rm -rf $(TARGET)

