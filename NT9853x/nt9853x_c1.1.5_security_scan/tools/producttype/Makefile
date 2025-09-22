CFLAGS += -D_BUILD_PRODUCTTYPE_

ifneq (, $(filter $(CHIP), SC329Q_128M))
export LIB_TYPE?=lib_gnueabihf
else ifneq (, $(filter $(CHIP), SC339G_128M SC338G_128M SC338Q_64M SC30KQ_128M SC30KD_64M))
export LIB_TYPE?=lib_gnueabihf-9.1.0
else ifneq (, $(filter $(CHIP), SC369G_128M))
export LIB_TYPE?=lib_gnu-sigmastar-10.2.1
else ifneq (, $(filter $(CHIP), SC327DE_128M))
export LIB_TYPE?=lib_uclibcgnueabihf
else ifneq (, $(filter $(CHIP), SC335X_128M SC335X_16M))
export LIB_TYPE?=lib_uclibcgnueabihf-uclibc1.0.31
else ifneq (, $(filter $(CHIP), NT98528 NT98529 NT98525 NT98525_DOME NT98528_DOME NT98528_THERMAL NT98529_M512M NT98529_M512M_DOME NT98529_DSENSOR NT98529_DOME))
export LIB_TYPE?=lib_nt-ca9
else ifneq (, $(filter $(CHIP), AX620))
export LIB_TYPE?=lib_gnueabihf-7.5.0
else ifneq (, $(filter $(CHIP), NT98566 NT98566_F16M))
export LIB_TYPE?=lib_nt-ca9-uclibc-8.4.0
else ifneq (, $(filter $(CHIP), SC379G_128M_DOME SC379G_THERMAL))
export LIB_TYPE?=lib_gnueabihf-11.1.0
else ifneq (, $(filter $(CHIP), NT98538 NT98539 NT98539_E8G))
export LIB_TYPE?=lib_nt-ca53_aarch64-10.4.0
else
$(error LIB_TYPE not defined! Please check!)
endif

ifneq (, $(filter $(CHIP), SC369G_128M NT98538 NT98539 NT98539_E8G NT98539_FOUREYE))
	CFLAGS += -DARCH_ARM_V8
else
	CFLAGS += -DARCH_ARM_V7
endif


ifneq (, $(filter $(CHIP), SC339G_128M SC338G_128M SC338Q_64M SC30KQ_128M SC30KD_64M))
	export CPU_TYPE ?= SSC339G
	CROSS_COMPILE ?= arm-linux-gnueabihf-9.1.0
	CFLAGS += -D__PLATFORM_MTK_SSC339G__
	
	ifeq ($(CHIP), SC339G_128M)
		CFLAGS += -D_SDK_SC339G_128M_
	else ifeq ($(CHIP), SC338G_128M)
		CFLAGS += -D_SDK_SC338G_128M_
	else ifeq ($(CHIP), SC338Q_64M)
		CFLAGS += -D_SDK_SC338Q_64M_
	else ifeq ($(CHIP), SC30KQ_128M)
		CFLAGS += -D_SDK_SC30KQ_128M_
	else ifeq ($(CHIP), SC30KD_64M)
		CFLAGS += -D_SDK_SC30KD_64M_
	endif
else ifneq (, $(filter $(CHIP), SC369G_128M))
	export CPU_TYPE ?= SSC369G
	CROSS_COMPILE ?= aarch64-linux-gnu-sigmastar-10.2.1
	CFLAGS += -D__PLATFORM_MTK_SSC369G__
else ifneq (, $(filter $(CHIP), SC327DE_128M))
	export CPU_TYPE ?= SSC327DE
	CROSS_COMPILE ?= arm-buildroot-linux-uclibcgnueabihf
	CFLAGS += -D__PLATFORM_MTK_SSC327DE__
else ifneq (, $(filter $(CHIP), SC335X_128M SC335X_16M))
	export CPU_TYPE ?= SSC335X
	CROSS_COMPILE ?= arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31
	CFLAGS += -D__PLATFORM_MTK_SSC335X__
else ifneq (, $(filter $(CHIP), NT98528 NT98529 NT98525 NT98525_DOME NT98528_DOME NT98528_THERMAL NT98529_M512M NT98529_M512M_DOME NT98529_DSENSOR NT98529_DOME))
	CROSS_COMPILE ?= arm-ca9-linux-gnueabihf
	CFLAGS += -D__PLATFORM_NT9852X__

	ifneq (, $(filter $(CHIP), NT98525 NT98525_DOME))
		export CPU_TYPE ?= NT98525
	else ifneq (, $(filter $(CHIP), NT98528 NT98528_DOME NT98528_THERMAL))
		export CPU_TYPE ?= NT98528
	else ifneq (, $(filter $(CHIP), NT98529 NT98529_DSENSOR NT98529_DOME))
		export CPU_TYPE ?= NT98529
	else ifneq (, $(filter $(CHIP), NT98529_M512M NT98529_M512M_DOME))
		export CPU_TYPE ?= NT98529_2_2
	endif
else ifneq (, $(filter $(CHIP), AX620))
	export CPU_TYPE ?= AX620
	CROSS_COMPILE ?= arm-linux-gnueabihf-7.5.0
else ifneq (, $(filter $(CHIP), NT98566 NT98566_F16M))
	export CPU_TYPE ?= NT98566
	CROSS_COMPILE ?= arm-ca9-linux-uclibcgnueabihf-8.4.0
	CFLAGS += -D__PLATFORM_NT9856X__

	ifeq ($(CHIP), NT98566)
		CFLAGS += -D_SDK_NT98566_
	else ifeq ($(CHIP), NT98566_F16M)
		CFLAGS += -D_SDK_NT98566_F16M_
	endif
else ifneq (, $(filter $(CHIP), SC379G_128M_DOME SC379G_THERMAL))
	export CPU_TYPE ?= SSC379G
	CROSS_COMPILE ?= arm-linux-gnueabihf-sigmastar-11.1.0
	CFLAGS += -D__PLATFORM_MTK_SSC379G__
else ifneq (, $(filter $(CHIP), NT98538 NT98539 NT98539_E8G NT98539_FOUREYE))
	CROSS_COMPILE ?= aarch64-ca53-linux-gnu-10.4.0
	CFLAGS += -D__PLATFORM_NT9853X__

	ifeq ($(CHIP), NT98538)
		export CPU_TYPE ?= NT98538
		CFLAGS += -D_SDK_NT98538_
	else ifeq ($(CHIP), NT98539)
		export CPU_TYPE ?= NT98539
		CFLAGS += -D_SDK_NT98539_
	else ifeq ($(CHIP), NT98539_E8G)
		export CPU_TYPE ?= NT98539
		CFLAGS += -D_SDK_NT98539_E8G_
	else ifeq ($(CHIP), NT98539_FOUREYE)
		export CPU_TYPE ?= NT98539
		CFLAGS += -D_SDK_NT98539_FOUREYE_
	endif
else
	$(error CROSS_COMPILE not defined! Please check!)
endif


include $(IPC_PATH)/main/cfg.mak
include $(IPC_PATH)/main/path.cfg


CFLAGS += -DNOT_LOG_DEBUG -O2 -lpthread


ifeq ($(CONFIG_DEVICE_FLASHNAND_SUPPORT), y)
	CFLAGS += -D_SDK_FLASH_NAND_
endif

LDFLAGS += -Wl,-z,relro,-z,now,-z,noexecstack
CFLAGS += -fstack-protector-all

# rstool
CFLAGS += -I$(RSLIB_RSTOOL_DIR)/include
CFLAGS += -I$(OPENSOURCE_COMPONENT_SECUREC_PATH)/
LDFLAGS += $(OPENSOURCE_COMPONENT_SECUREC_PATH)/libs/$(LIB_TYPE)/libsecurec.a


# common
CFLAGS += -I$(PUBILC_ENUM_DATA_DIR)/pub_ipc_enumdata
CFLAGS += -I$(IPC_PATH)/module/common/include
COMMON_SRC += $(IPC_PATH)/module/common/timerpool.cpp
COMMON_SRC += $(IPC_PATH)/module/common/taskqueue.cpp
COMMON_SRC += $(IPC_PATH)/module/common/chip_sensor_define.cpp

# cmd
CFLAGS += -I$(IPC_PATH)/module/cmd_executor/include
COMMON_SRC += $(IPC_PATH)/module/cmd_executor/cmder.cpp
COMMON_SRC += $(IPC_PATH)/module/cmd_executor/cmdexecutor.cpp
COMMON_SRC += $(IPC_PATH)/module/cmd_executor/cmdparser.cpp
COMMON_SRC += $(IPC_PATH)/module/cmd_executor/localsocketclient.cpp
COMMON_SRC += $(IPC_PATH)/module/cmd_executor/abstractlocalsocket.cpp

# flashmanage
CFLAGS += -I$(IPC_PATH)/module/flashmanage/include
COMMON_SRC += $(IPC_PATH)/module/flashmanage/flashmanage.cpp

# readproducttype
READ_SRC += $(PRODUCTTYPE_PATH)/src/readproducttype.cpp

# writeproducttype
WRITE_SRC += $(PRODUCTTYPE_PATH)/src/writeproducttype.cpp


TARGET_READ:=$(PRODUCTTYPE_PATH)/readproducttype
TARGET_WRITE:=$(PRODUCTTYPE_PATH)/writeproducttype
OBJECTS_DIR := $(PRODUCTTYPE_PATH)/object
DEPFILE := $(PRODUCTTYPE_PATH)/deps
COMMON_OBJECT_FILE := $(addprefix $(OBJECTS_DIR)/, $(addsuffix .o, $(basename $(notdir $(COMMON_SRC)))))
READ_OBJECT_FILE := $(addprefix $(OBJECTS_DIR)/, $(addsuffix .o, $(basename $(notdir $(READ_SRC)))))
WRITE_OBJECT_FILE := $(addprefix $(OBJECTS_DIR)/, $(addsuffix .o, $(basename $(notdir $(WRITE_SRC)))))
ALL_SRC += $(COMMON_SRC) $(READ_SRC) $(WRITE_SRC)
CXX := $(CROSS_COMPILE)-g++
STRIP := $(CROSS_COMPILE)-strip


.PHONY : clean all
all: change $(DEPFILE) $(TARGET_READ) $(TARGET_WRITE)


$(DEPFILE):$(ALL_SRC) Makefile
	@echo "Generating new dependency file ...";
	@-rm -f $(DEPFILE)
	@for f in $(ALL_SRC); do \
	OBJ=$(OBJECTS_DIR)/`basename $$f|sed -e 's/\.cpp/\.o/' -e 's/\.cc/\.o/' -e 's/\.c/\.o/'`; \
          echo $$OBJ: $$f>> $(DEPFILE); \
		  echo '	@$(CXX) $$(CFLAGS) -c -fPIE -pie -o $$@ $$^; echo "[`date '+%H:%M:%S.%N'`]    $(CXX) -> $$(notdir $$@)"'>> $(DEPFILE); \
        done

-include $(DEPFILE)


$(TARGET_READ):$(COMMON_OBJECT_FILE) $(READ_OBJECT_FILE)
	@$(CXX) $(CFLAGS) $(READ_OBJECT_FILE) $(COMMON_OBJECT_FILE) -pie -o "$@" $(LDFLAGS)
	@$(STRIP) $(TARGET_READ)

$(TARGET_WRITE):$(COMMON_OBJECT_FILE) $(WRITE_OBJECT_FILE)
	@$(CXX) $(CFLAGS) $(WRITE_OBJECT_FILE) $(COMMON_OBJECT_FILE) -pie -o "$@" $(LDFLAGS)
	@$(STRIP) $(TARGET_WRITE)


change:
	@if [ ! -d $(OBJECTS_DIR) ]; then \
		mkdir -p $(OBJECTS_DIR); \
	else \
		rm -rf $(OBJECTS_DIR)/*; \
	fi;


clean:
	@-rm -f $(OBJECTS_DIR)/*
	@-rm -f $(DEPFILE)
	@-rm -f $(TARGET_READ)
	@-rm -f $(TARGET_WRITE)
