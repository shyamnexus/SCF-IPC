CHIP:=HI3516D
CUSTOM:=_IE_CUSTOMER_=23
CHIP_TYPE:=CHIP_HI3516D
CHIPINDEX:=0
CROSS_COMPILE=arm-hisiv300-linux-
export PLATFORM=HISI_3516DV100

ifeq ($(CHIP),HI3516D_32M)
CROSS_COMPILE=arm-hisiv300-linux-
export PLATFORM=HISI_3516DV100
CHIPINDEX:=25
endif
ifeq ($(CHIP),HI3516C)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3516CV300
CHIPINDEX=4
endif
ifeq ($(CHIP),HI3516C_32M)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3516CV300
CHIPINDEX=16
endif
ifeq ($(CHIP),HI3519)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=2
endif
ifeq ($(CHIP),HI3516D_HK)
CROSS_COMPILE=arm-hisiv300-linux-
export PLATFORM=HISI_3516DV100
CHIPINDEX=3
endif
ifeq ($(CHIP),HI3519_8M)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=5
endif
ifeq ($(CHIP),HI3519_256M_M)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=6
endif
ifeq ($(CHIP),HI3519_HK)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=7
endif
ifeq ($(CHIP),HI3519_32M)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=8
endif
ifeq ($(CHIP),HI3519_32M_M256M)
CROSS_COMPILE=arm-hisiv500-linux-
export PLATFORM=HISI_3519
CHIPINDEX=9
endif
ifeq ($(CHIP),HI3516CV500)
CROSS_COMPILE=arm-himix200-linux-
export PLATFORM=HISI_3516CV500
CHIPINDEX=14
endif
ifeq ($(CHIP),HI3516DV300)
CROSS_COMPILE=arm-himix200-linux-
export PLATFORM=HISI_3516DV300
CHIPINDEX=15
endif
ifeq ($(CHIP),HI3516DV300_HK)
CROSS_COMPILE=arm-himix200-linux-
export PLATFORM=HISI_3516DV300
CHIPINDEX=27
endif
ifeq ($(CHIP),CH256)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_MSC3XX
CHIPINDEX=10
endif
ifeq ($(CHIP),CH256_16M)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_MSC3XX
CHIPINDEX=12
endif
ifeq ($(CHIP),CH226)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_MSC3XX
CHIPINDEX=11
endif
ifeq ($(CHIP),CH226_16M)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_MSC3XX
CHIPINDEX=13
endif
ifeq ($(CHIP),CH226_16M_CARD)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_MSC3XX
CHIPINDEX=17
endif
ifeq ($(CHIP),HI3516EV300)
CROSS_COMPILE=arm-himix100-linux-
export PLATFORM=HISI_3516E
CHIPINDEX=19
endif
ifeq ($(CHIP),HI3516EV200)
CROSS_COMPILE=arm-himix100-linux-
export PLATFORM=HISI_3516E
CHIPINDEX=20
endif
ifeq ($(CHIP),SC329Q_128M)
CROSS_COMPILE=arm-linux-gnueabihf-
export PLATFORM=MTK_SSC329Q
CHIPINDEX=18
endif
ifeq ($(CHIP),SC327DE_128M)
CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf-
export PLATFORM=MTK_SSC327DE
CHIPINDEX=21
endif
ifeq ($(CHIP),HI3518EV300)
CROSS_COMPILE=arm-himix100-linux-
export PLATFORM=HISI_3518E_V300
CHIPINDEX=22
endif
ifeq ($(CHIP),HI3519AV100)
CROSS_COMPILE=arm-himix200-linux-
export PLATFORM=HISI_3519A_V100
CHIPINDEX=24
endif
ifeq ($(CHIP),SC339G_128M)
CROSS_COMPILE=arm-linux-gnueabihf-9.1.0-
export PLATFORM=MTK_SSC339G
CHIPINDEX=26
endif
ifeq ($(CHIP),SC338G_128M)
CROSS_COMPILE=arm-linux-gnueabihf-9.1.0-
export PLATFORM=MTK_SSC339G
CHIPINDEX=28
endif
ifeq ($(CHIP),SC338Q_128M)
CROSS_COMPILE=arm-linux-gnueabihf-9.1.0-
export PLATFORM=MTK_SSC339G
CHIPINDEX=29
endif
ifeq ($(CHIP),SC335X_128M)
CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31-
export PLATFORM=MTK_SSC335X
CHIPINDEX=30
endif
ifeq ($(CHIP),NT98528)
CROSS_COMPILE=arm-ca9-linux-gnueabihf-
export PLATFORM=NT_9852X
CHIPINDEX=31
endif
ifeq ($(CHIP),NT98529)
CROSS_COMPILE=arm-ca9-linux-gnueabihf-
export PLATFORM=NT_9852X
CHIPINDEX=32
endif
ifeq ($(CHIP),HI3516EV200_HOME)
CROSS_COMPILE=arm-himix100-linux-
export PLATFORM=HISI_3516E
CHIPINDEX=33
endif
ifeq ($(CHIP),SC30KQ_128M)
CROSS_COMPILE=arm-linux-gnueabihf-9.1.0-
export PLATFORM=MTK_SSC339G
CHIPINDEX=34
endif
ifeq ($(CHIP),SC335X_128M_HOME)
CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31-
export PLATFORM=MTK_SSC335X
CHIPINDEX=35
endif
ifeq ($(CHIP),NT98525)
CROSS_COMPILE=arm-ca9-linux-gnueabihf-
export PLATFORM=NT_9852X
CHIPINDEX=36
endif
ifeq ($(CHIP),SC335X_16M)
CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31-
export PLATFORM=MTK_SSC335X
CHIPINDEX=37
endif
ifeq ($(CHIP),NT98525_HK)
CROSS_COMPILE=arm-ca9-linux-gnueabihf-
export PLATFORM=NT_9852X
CHIPINDEX=36
endif
ifeq ($(CHIP),A01)
CROSS_COMPILE=arm-himix310-linux-
export PLATFORM=A01
CHIPINDEX=37
endif
ifeq ($(CHIP),SC369G)
CROSS_COMPILE=aarch64-linux-gnu-sigmastar-10.2.1-
export PLATFORM=MTK_SC369G
CHIPINDEX=38
endif
ifeq ($(CHIP),NT98566)
CROSS_COMPILE=arm-ca9-linux-uclibcgnueabihf-8.4.0-
export PLATFORM=NT_9856X
CHIPINDEX=36
endif

CC=$(CROSS_COMPILE)gcc
CXX=$(CROSS_COMPILE)g++
CPP=$(CC) -E
LD=$(CROSS_COMPILE)ld
AS=$(CROSS_COMPILE)as
STRIP:=$(CROSS_COMPILE)strip
MB_SERIES:=MB_SERIES_A
UPGRADE_FORCE:=YES
IQSERVER:=IQCLOSE

CFLAGS:= -Werror -fPIE -mlittle-endian
ifeq ($(gdbnfs),true)
CFLAGS += -O0 -g
else
CFLAGS += -O2 -fno-strict-aliasing
endif

ifeq ($(PLATFORM),MTK_MSC3XX)
CFLAGS += -march=armv7-a -DARCH_ARM_V7
CFLAGS += -Wall -D__PLATFORM_MTK_MSC3XX__
else ifeq ($(PLATFORM),MTK_SSC329Q)
CFLAGS += -march=armv7-a -DARCH_ARM_V7
CFLAGS += -Wall -D__PLATFORM_MTK_SSC329Q__
else ifeq ($(PLATFORM),MTK_SSC327DE)
CFLAGS += -march=armv7-a -DARCH_ARM_V7
CFLAGS += -Wall -D__PLATFORM_MTK_SSC327DE__
else ifeq ($(PLATFORM),MTK_SSC339G)
CFLAGS += -march=armv7-a -DARCH_ARM_V7
CFLAGS += -Wno-psabi -D__PLATFORM_MTK_SSC339G__
else ifeq ($(PLATFORM),MTK_SC369G)
CFLAGS += -march=armv8-a -DARCH_ARM_V8
CFLAGS += -Wno-psabi -D__PLATFORM_MTK_SC369G__
else	#__PLATFORM_HISILICON__
CFLAGS += -Wall -D__PLATFORM_HISILICON__
ifeq ($(PLATFORM),HISI_3516CV300)
CFLAGS += -mcpu=arm926ej-s  -mno-unaligned-access -fno-aggressive-loop-optimizations -DARCH_ARM_V5
else ifeq ($(PLATFORM),HISI_3519A_V100)
CFLAGS += -mcpu=cortex-a53 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations -DARCH_ARM_V7
else
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations -DARCH_ARM_V7
endif
endif

