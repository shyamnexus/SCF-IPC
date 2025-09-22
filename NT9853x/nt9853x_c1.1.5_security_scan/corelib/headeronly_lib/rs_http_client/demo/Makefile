#CROSS_COMPILER=arm-hisiv200-linux-
#CROSS_COMPILER=arm-hisiv300-linux-
#CROSS_COMPILER=arm-histbv310-linux-
#CROSS_COMPILER=arm-hisiv100nptl-linux-
#CROSS_COMPILER=arm-linux-gnueabihf-
#CROSS_COMPILER=arm-hisiv500-linux-
#CROSS_COMPILER=arm-hisiv400-linux-
#CROSS_COMPILER=arm-histbv320-linux-
#CROSS_COMPILER=arm-hisiv600-linux-
#CROSS_COMPILER=arm-hisiv510-linux-
#CROSS_COMPILER=arm-himix200-linux-
#CROSS_COMPILER=arm-buildroot-linux-uclibcgnueabihf-
#CROSS_COMPILER = arm-himix100-linux-
#CROSS_COMPILER =  arm-ca53-linux-gnueabihf-
#CROSS_COMPILER = aarch64-himix200-linux-
#CROSS_COMPILER = arm-himix400-linux-
#CROSS_COMPILER = arm-linux-gnueabihf-9.1.0-
#CROSS_COMPILER = arm-ca9-linux-gnueabihf-
#CROSS_COMPILER = arm-ca9-linux-uclibcgnueabihf-8.4.0-

#CROSS_COMPILER = 
RELEASE_LIB_PATH = /lib_x86

#CORTEX=a926

CORTEX=a7
ifeq ($(CROSS_COMPILER),arm-linux-gnueabihf-)
CFLAGS += -march=armv7-a -DARCH_ARM_V7
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v256
endif

ifeq ($(CROSS_COMPILER),arm-none-linux-gnueabi-)
CFLAGS += -g -O2 -pthread -Wall -D_MXML_ -DXLOCALE_NOT_USED
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/arm-none
endif

ifeq ($(CROSS_COMPILER),arm-hisiv300-linux-)
CFLAGS += -g -O2 -pthread -Wall -D_MXML_ -DXLOCALE_NOT_USED
ifeq ($(CORTEX), a7)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v300
else
ifeq ($(CORTEX), a9)
CFLAGS += -mcpu=cortex-a9 -mfloat-abi=softfp -mfpu=neon -mno-unaligned-access -fno-aggressive-loop-optimizations -DHI_PLATFORM
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v300-A9
else
CFLAGS += -mcpu=arm926ej-s -mfloat-abi=softfp -mfpu=neon -mno-unaligned-access -fno-aggressive-loop-optimizations -DHI_PLATFORM
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v300-926
endif
endif
endif

ifeq ($(CROSS_COMPILER),arm-ca53-linux-gnueabihf-)
CFLAGS += -O2 -Wall -march=armv8-a -mtune=cortex-a53 -mfpu=neon-fp-armv8 -mfloat-abi=hard -ftree-vectorize -fno-builtin -fno-common
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_nt-ca53
endif
ifeq ($(CROSS_COMPILER),arm-histbv310-linux-)

CFLAGS +=-mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=vfpv3-d16
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v310
endif

ifeq ($(CROSS_COMPILER),arm-hisiv100nptl-linux-)

CFLAGS += -DHI_MEM_H
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v100
endif

ifeq ($(CROSS_COMPILER),arm-hisiv200-linux-)
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v200
CFLAGS +=-march=armv7-a -mcpu=cortex-a9
endif

ifeq ($(CROSS_COMPILER),arm-hisiv500-linux-)
CFLAGS += -g -O2 -pthread -Wall -D_MXML_ -DXLOCALE_NOT_USED

ifeq ($(CORTEX), a17)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v500-a17
CFLAGS += -mcpu=cortex-a17.cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif

ifeq ($(CORTEX), a7)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v500-a7
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
ifeq ($(CORTEX), a926)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v500-926
CFLAGS += -mcpu=arm926ej-s  -mno-unaligned-access -fno-aggressive-loop-optimizations
endif
ifeq ($(CORTEX), a9)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v500-a9
CFLAGS += -mcpu=cortex-a9 -mfloat-abi=softfp -mfpu=neon -mno-unaligned-access -fno-aggressive-loop-optimizations 
endif
endif

ifeq ($(CROSS_COMPILER),arm-hisiv400-linux-)
CFLAGS += -march=armv7-a -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v400
endif
ifeq ($(CROSS_COMPILER),arm-histbv320-linux-)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=hard -mfpu=vfpv3-d16 -D_GNU_SOURCE -Wall -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_v320
endif
ifeq ($(CROSS_COMPILER),arm-hisiv600-linux-)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v600
CFLAGS += -mcpu=cortex-a17.cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
endif

ifeq ($(CROSS_COMPILER),arm-hisiv510-linux-)

CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v510
endif

ifeq ($(CROSS_COMPILER),arm-buildroot-linux-uclibcgnueabihf-)

CFLAGS += -Wall -fPIC -mlittle-endian -march=armv7-a
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_buildroot
endif


ifeq ($(CROSS_COMPILER),arm-himix200-linux-)
CFLAGS += -O2 -Werror  -fno-strict-aliasing -Wno-sign-compare -Wno-unused-value -Wno-deprecated-declarations -Wno-unused-variable
ifeq ($(CORTEX), a53)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations -ffunction-sections -fdata-sections -DARCH_ARM_V7
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x200-A53
endif

ifeq ($(CORTEX), a7)
CFLAGS +=-mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations -DARCH_ARM_V5
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x200-A7
endif
endif


ifeq ($(CROSS_COMPILER),arm-himix100-linux-)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x100
endif

ifeq ($(CROSS_COMPILER),arm-himix400-linux-)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x400
endif

ifeq ($(CROSS_COMPILER),aarch64-himix200-linux-)

CFLAGS += -mcpu=cortex-a53 -fno-aggressive-loop-optimizations -ldl -ffunction-sections -fdata-sections -O2 -fstack-protector-strong -fPIC  -DHI -DARCH_ARM_V8
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_x200-a53_64
endif

ifeq ($(CROSS_COMPILER), arm-linux-gnueabihf-9.1.0-)
CFLAGS += -march=armv7-a -DARCH_ARM_V7 -std=c++11
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_gnu910
endif
ifeq ($(CROSS_COMPILER), arm-ca9-linux-gnueabihf-)
CFLAGS += -O2 -W -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard -ftree-vectorize -fno-builtin -fno-common -Wformat=1 -D_BSP_NA51068_
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_nt-ca9
endif

ifeq ($(CROSS_COMPILER), arm-ca9-linux-uclibcgnueabihf-8.4.0-)
CFLAGS += -march=armv7-a -mtune=cortex-a9 -mfpu=neon -mfloat-abi=hard -ftree-vectorize -fno-builtin -fno-common -Wformat=1 -D_BSP_NA51089_
RELEASE_LIB_PATH:=$(RELEASE_LIB_PATH)/lib_nt-ca9-uclibc-8.4.0
endif

CFLAGS += -g -DRAPIDJSON_HAS_STDSTRING -std=gnu++11
BOOST_DIR_RS=/home/lijinbiao/svn/opensource/opensource_output
HEADER_ONLY_LIB=/home/lijinbiao/svn/RS-DEVICE-MODULE/network-module/release/core_lib_light
CFLAGS += -I$(HEADER_ONLY_LIB)/headeronly_lib/
CFLAGS += -I$(HEADER_ONLY_LIB)/headeronly_lib/hl
CFLAGS += -I$(HEADER_ONLY_LIB)/headeronly_lib/rs_buffer
CFLAGS += -I$(HEADER_ONLY_LIB)/securec

RAPID_VERSION=rapidjson-1.1.0
OPENSSL_VERSION=openssl-1.1.1c
BOOST_VERSION=boost_1_76_0


export RAPID_VERSION
export OPENSSL_VERSION
export BOOST_VERSION
LDFLAGS += $(HEADER_ONLY_LIB)/securec/libs$(RELEASE_LIB_PATH)/libsecurec.a
LDFLAGS += $(BOOST_DIR_RS)/openssl/$(OPENSSL_VERSION)/libs$(RELEASE_LIB_PATH)/libssl.a
LDFLAGS += $(BOOST_DIR_RS)/openssl/$(OPENSSL_VERSION)/libs$(RELEASE_LIB_PATH)/libcrypto.a

CFLAGS += -I$(BOOST_DIR_RS)/rapidjson/$(RAPID_VERSION)
CFLAGS += -I$(BOOST_DIR_RS)/openssl/$(OPENSSL_VERSION)/include
CFLAGS += -I$(BOOST_DIR_RS)/boost/$(BOOST_VERSION)


all: 	
	$(CROSS_COMPILER)g++ -s $(CFLAGS) main.cpp -I./ $(LDFLAGS) -lpthread -lrt -ldl -o execli.out -w


clean:
	rm -rf *.o client.out
