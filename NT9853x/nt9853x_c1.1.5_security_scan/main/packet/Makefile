
include $(IPC_PATH)/main/Makefile.param
include $(IPC_PATH)/main/public_cpy.param

ifeq ($(CHIP_TYPE), CHIP_SC327DE_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/release/IPCSC327/$(SC327_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	README_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep txt)
	PATITION_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_SC339G_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/SC339x/$(SC339X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs | grep 339G)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot | grep 339G | grep -v RVI)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel | grep 339G)
	ROOTFS_TARGET_FILE=rootfs_$(shell echo $(shell ls $(SOURCE_PATH) | grep rootfs | grep 339G) | awk -F '_' '{ print $$2 }')
	UBOOT_TARGET_FILE=uboot_$(shell echo $(shell ls $(SOURCE_PATH) | grep uboot | grep 339G | grep -v RVI) | awk -F '_' '{ print $$2 }')
	KERNEL_TARGET_FILE=kernel_$(shell echo $(shell ls $(SOURCE_PATH) | grep kernel | grep 339G) | awk -F '_' '{ print $$2 }')
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep 128M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep MS339G)
else ifeq ($(CHIP_TYPE), CHIP_SC338G_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/SC339x//$(SC339X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs | grep 339G)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot | grep 339G | grep -v RVI)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel | grep 339G)
	ROOTFS_TARGET_FILE=rootfs_$(shell echo $(shell ls $(SOURCE_PATH) | grep rootfs | grep 339G) | awk -F '_' '{ print $$2 }')
	UBOOT_TARGET_FILE=uboot_$(shell echo $(shell ls $(SOURCE_PATH) | grep uboot | grep 339G | grep -v RVI) | awk -F '_' '{ print $$2 }')
	KERNEL_TARGET_FILE=kernel_$(shell echo $(shell ls $(SOURCE_PATH) | grep kernel | grep 339G) | awk -F '_' '{ print $$2 }')
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep 128M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep MS339G)
else ifeq ($(CHIP_TYPE), CHIP_SC338Q_64M)
	SOURCE_PATH ?= $(IMAGE_DIR)/SC339x//$(SC339X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs | grep -v 339G)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot | grep 338Q )
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel | grep -v 339G)
	ROOTFS_TARGET_FILE=rootfs_$(shell echo $(shell ls $(SOURCE_PATH) | grep rootfs | grep -v 339G) | awk -F '_' '{ print $$2 }')
	UBOOT_TARGET_FILE=uboot_$(shell echo $(shell ls $(SOURCE_PATH) | grep uboot | grep 338Q ) | awk -F '_' '{ print $$2 }')
	KERNEL_TARGET_FILE=kernel_$(shell echo $(shell ls $(SOURCE_PATH) | grep kernel | grep -v 339G) | awk -F '_' '{ print $$2 }')
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep 64M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep MS338Q)
else ifeq ($(CHIP_TYPE), CHIP_SC335X_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/RS_IPCSC335X_128M
else ifeq ($(CHIP_TYPE), CHIP_SC30KQ_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/SC339x//$(SC339X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs | grep -v 339G)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot | grep 30KQ )
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel | grep -v 339G)
	ROOTFS_TARGET_FILE=rootfs_$(shell echo $(shell ls $(SOURCE_PATH) | grep rootfs | grep -v 339G) | awk -F '_' '{ print $$2 }')
	UBOOT_TARGET_FILE=uboot_$(shell echo $(shell ls $(SOURCE_PATH) | grep uboot | grep 30KQ ) | awk -F '_' '{ print $$2 }')
	KERNEL_TARGET_FILE=kernel_$(shell echo $(shell ls $(SOURCE_PATH) | grep kernel | grep -v 339G) | awk -F '_' '{ print $$2 }')
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep 128M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep MS30KQ.csv)
else ifeq ($(CHIP_TYPE), CHIP_SC30KD_64M)
	SOURCE_PATH ?= $(IMAGE_DIR)/RS_IPCSC30KD_64M
else ifeq ($(CHIP_TYPE), CHIP_SC369G_128M)
	SOURCE_PATH ?= $(IMAGE_DIR)/release/IPCSC369/$(SC369_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot )
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	README_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep 128M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep MS369G.csv)
else ifeq ($(CHIP_TYPE), CHIP_SC335X_16M)
	SOURCE_PATH ?= $(IMAGE_DIR)/release/IPCSC335/$(SC335_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot )
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	README_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep txt)
else ifeq ($(CHIP_TYPE), CHIP_SC335X_128M_HOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/RS_IPCSC335X_128M_HOME
else ifeq ($(CHIP_TYPE), CHIP_NT98528)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 528_22 | grep -v 5gkt | grep -v use525mem)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 528)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98529)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 529_42)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 529)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98525)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 525 | grep -v 528_22_use525mem)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 525)
	528_FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 528_22_use525mem)
	528_LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 528)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98525_DOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 525)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 525)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98528_DOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 528_22 | grep -v 5gkt | grep -v use525mem)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 528)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
	MCU_PATH ?= $(IMAGE_DIR)/MCU_PTZ_DOME
else ifeq ($(CHIP_TYPE), CHIP_NT98528_THERMAL)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 528 | grep 42 | grep t1cd)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 528)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98529_M512M)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 529_22)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 529)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98529_M512M_DOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 529_22)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 529)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
	MCU_PATH ?= $(IMAGE_DIR)/MCU_PTZ_DOME
else ifeq ($(CHIP_TYPE), CHIP_NT98529_DOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9852x/$(NT9852X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 529_42)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 529)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
	MCU_PATH ?= $(IMAGE_DIR)/MCU_PTZ_DOME
else ifeq ($(CHIP_TYPE), CHIP_AX620)
	SOURCE_PATH ?= $(IMAGE_DIR)/release/IPCAX620/$(AX620_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	DTB_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep dtb)
	SPL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep spl)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98566)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9856x/$(NT9856X_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep IPCNT98566F64M | grep -v cLOREX)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep loader | grep IPCNT98566F64M)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98566_F16M)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9856x/$(NT9856XF16M_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	FDT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep fdt | grep IPCNT98566F16M)
	LOADER_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep loader | grep IPCNT98566F16M)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_SC379G_128M_DOME)
	SOURCE_PATH ?= $(IMAGE_DIR)/sc379g/$(SC379_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
	MCU_PATH ?= $(IMAGE_DIR)/MCU_PTZ_DOME
else ifeq ($(CHIP_TYPE), CHIP_SC379G_THERMAL)
	SOURCE_PATH ?= $(IMAGE_DIR)/sc379g/$(SC379_SDK_VER)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98538)
	ifeq ($(SUPPORT_SECURE_BOOT), y)
		SOURCE_PATH ?= $(IMAGE_DIR)/nt9853x/$(NT9853X_SDK_VER)/secure
	else
		SOURCE_PATH ?= $(IMAGE_DIR)/nt9853x/$(NT9853X_SDK_VER)/normal
	endif
	ATF_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep atf)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	TEEOS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep teeos)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 538a)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 538a)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme_128M.txt)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep 128M.csv)
else ifeq ($(CHIP_TYPE), CHIP_NT98539)
	ifeq ($(SUPPORT_SECURE_BOOT), y)
		SOURCE_PATH ?= $(IMAGE_DIR)/nt9853x/$(NT9853X_SDK_VER)/secure
	else
		SOURCE_PATH ?= $(IMAGE_DIR)/nt9853x/$(NT9853X_SDK_VER)/normal
	endif
	ATF_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep atf)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	TEEOS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep teeos)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep 539a)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep 539a)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme | grep .txt | grep -v 128M)
	PATITION_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep csv | grep -v 128M)
else ifeq ($(CHIP_TYPE), CHIP_NT98539_E8G)
	SOURCE_PATH ?= $(IMAGE_DIR)/nt9853x/$(NT9853X_SDK_VER)_emmc
	ATF_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep atf)
	ROOTFS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep rootfs)
	UBOOT_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep uboot)
	KERNEL_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep kernel)
	TEEOS_PATH ?= $(SOURCE_PATH)/$(shell ls $(SOURCE_PATH) | grep teeos)
	FDT_PATH ?= $(SOURCE_PATH)/fdt/$(shell ls $(SOURCE_PATH)/fdt | grep fdt)
	LOADER_PATH ?= $(SOURCE_PATH)/loader/$(shell ls $(SOURCE_PATH)/loader | grep emmc_539a)
	README_PATH ?= $(SOURCE_PATH)/doc/$(shell ls $(SOURCE_PATH)/doc | grep readme_emmc.txt)
else
	$(error CHIP_TYPE not defined! Please check!)
endif

LOGO_PATH ?= ./$(shell ls | grep logo)
TARGET_IMG_PATH ?= $(MAIN_PATH)/sw_package/Burning_Image
TARGET_SW_PATH ?= $(MAIN_PATH)/sw_package/IPC_Firmware_Upgrade
TARGET_MODESW_PATH ?= $(MAIN_PATH)/sw_package/IPC_Firmware_Upgrade/modeUpgrade
#TARGET_SD_SW_PATH ?= $(MAIN_PATH)/sw_package/Uboot_Upgrade
SOURCE_EXE_FILE ?= ./genrelease/genrelease
#SOURCE_EXE_SD_FILE ?= ./genrelease/sdcardupgrade
SOURCE_SHELL_FILE ?= ./genrelease/gr.sh
SOURCE_KEY_FILE ?= ./genrelease/generate_key*
SOURCE_RSA_FILE ?= ./genrelease/rsa*
ifneq (, $(filter $(CHIP), NT98529_DSENSOR))
	SOURCE_SUPPORT_SENSOR_FILE ?= ./support_sensor/$(CHIP)/sw_support_sensor.info
else
	SOURCE_SUPPORT_SENSOR_FILE ?= ./support_sensor/NORMAL/sw_support_sensor.info
endif
SOURCE_ENCRYPT_CONFIG_FILE ?= ./genrelease/encrypt_config

TARGET_EXE_FILE ?= $(MAIN_PATH)/sw_package/genrelease
#TARGET_EXE_SD_FILE ?= $(MAIN_PATH)/sw_package/sdcardupgrade
TARGET_SHELL_FILE ?= $(MAIN_PATH)/sw_package/gr.sh
TARGET_KEY_FILE ?= $(MAIN_PATH)/sw_package/
TARGET_RSA_FILE ?= $(MAIN_PATH)/sw_package/
TARGET_SUPPORT_SENSOR_FILE ?= $(MAIN_PATH)/sw_package/sw_support_sensor.info
TARGET_ENCRYPT_CONFIG_FILE ?= $(MAIN_PATH)/sw_package/encrypt_config

.PHONY : all clean
all:
ifeq ($(SUPPORT_IMAGES_DOUBLE_BACKUP), y)
	@pushd ./attach_crc; \
		make clean;make; \
	popd;
endif

	@pushd ./genrelease; \
		make clean;make; \
	popd;

	@if [ ! -d $(TARGET_IMG_PATH) ]; then \
		mkdir -p $(TARGET_IMG_PATH); \
	else \
		rm -rf $(TARGET_IMG_PATH)/*; \
	fi;

	@if [ ! -d $(TARGET_SW_PATH) ]; then \
		mkdir -p $(TARGET_SW_PATH); \
	else \
		rm -rf $(TARGET_SW_PATH)/*; \
	fi;
    
# @if [ ! -d $(TARGET_SD_SW_PATH) ]; then \
	# 	mkdir -p $(TARGET_SD_SW_PATH); \
	# else \
	# 	rm -rf $(TARGET_SD_SW_PATH)/*; \
	# fi;

ifeq ($(SUPPORT_COMPONENT_UPGRADE),y)
	@if [ ! -d $(TARGET_MODESW_PATH) ]; then \
		mkdir -p $(TARGET_MODESW_PATH); \
	else \
		rm -rf $(TARGET_MODESW_PATH)/*; \
	fi;
endif

	@if [ ! -d $(TARGET_IMG_PATH)/doc ]; then \
		mkdir -p $(TARGET_IMG_PATH)/doc; \
	fi;

ifneq ( , $(filter $(CHIP_TYPE), CHIP_SC338Q_64M CHIP_SC338G_128M CHIP_SC30KQ_128M CHIP_SC339G_128M CHIP_SC369G_128M CHIP_SC379G_THERMAL))
	@cp -f $(ROOTFS_PATH) $(TARGET_IMG_PATH)/$(ROOTFS_TARGET_FILE)
	@cp -f $(UBOOT_PATH) $(TARGET_IMG_PATH)/$(UBOOT_TARGET_FILE) 
	@cp -f $(KERNEL_PATH) $(TARGET_IMG_PATH)/$(KERNEL_TARGET_FILE)
else
	@cp -f $(ROOTFS_PATH) $(TARGET_IMG_PATH)/
	@cp -f $(UBOOT_PATH) $(TARGET_IMG_PATH)/
	@cp -f $(KERNEL_PATH) $(TARGET_IMG_PATH)/
endif

	@cp -f $(LOGO_PATH) $(TARGET_IMG_PATH)/

ifneq ( , $(filter $(CPU_TYPE), NT98525 NT98528 NT98529 NT98528_2_2 NT98538 NT98539))
	@cp -f $(FDT_PATH) $(TARGET_IMG_PATH)/
	@cp -f $(LOADER_PATH) $(TARGET_IMG_PATH)/
endif

ifneq ( , $(filter $(CHIP_TYPE), CHIP_NT98525))
	@cp -f $(528_FDT_PATH) $(TARGET_IMG_PATH)/
	@cp -f $(528_LOADER_PATH) $(TARGET_IMG_PATH)/
endif

ifneq ( , $(filter $(CHIP_TYPE),  CHIP_NT98528_DOME CHIP_NT98529_M512M_DOME CHIP_SC379G_128M_DOME CHIP_NT98529_DOME))
	@cp -rf $(MCU_PATH) $(TARGET_IMG_PATH)/ptz_image/
endif

ifneq ( , $(filter $(CPU_TYPE), AX620))
	@cp -f $(DTB_PATH) $(TARGET_IMG_PATH)/;
	@cp -f $(SPL_PATH) $(TARGET_IMG_PATH)/;
endif

ifneq ( , $(filter $(CPU_TYPE), NT98538 NT98539))
	@cp -f $(ATF_PATH) $(TARGET_IMG_PATH)/
	@cp -f $(TEEOS_PATH) $(TARGET_IMG_PATH)/
endif

ifeq ( , $(filter $(CHIP_TYPE),  CHIP_SC335X_16M CHIP_NT98566_F16M CHIP_NT98539_E8G))
	@cp -f $(PATITION_PATH) $(TARGET_IMG_PATH)/doc/
endif

	@cp -f $(README_PATH) $(TARGET_IMG_PATH)/doc/
	@cp -f $(SOURCE_EXE_FILE) $(TARGET_EXE_FILE)
#	@cp -f $(SOURCE_EXE_SD_FILE) $(TARGET_EXE_SD_FILE)
	@cp -f $(SOURCE_SHELL_FILE) $(TARGET_SHELL_FILE)
	@cp -f $(SOURCE_SUPPORT_SENSOR_FILE) $(TARGET_SUPPORT_SENSOR_FILE)
	@cp -f $(SOURCE_ENCRYPT_CONFIG_FILE) $(TARGET_ENCRYPT_CONFIG_FILE)
	@cp -f $(SOURCE_RSA_FILE) $(TARGET_RSA_FILE)
ifeq ($(SUPPORT_COMPONENT_UPGRADE),y)
	@cp -f $(SOURCE_KEY_FILE) $(TARGET_KEY_FILE)
endif

clean:
ifeq ($(SUPPORT_IMAGES_DOUBLE_BACKUP), y)
	@pushd ./attach_crc; \
		make clean; \
	popd;
endif

	@pushd ./genrelease; \
		make clean; \
	popd;

	@-rm -f $(TARGET_EXE_FILE)
	@-rm -f $(TARGET_SHELL_FILE)
#	@-rm -f $(TARGET_EXE_SD_FILE)
	@-rm -f $(MAIN_PATH)/sw_package/*.file
	@-rm -f $(TARGET_SUPPORT_SENSOR_FILE)
ifeq ($(SUPPORT_COMPONENT_UPGRADE),y)
	@-rm -f $(TARGET_KEY_FILE)/generate_key*
endif
	@-rm -f $(TARGET_ENCRYPT_CONFIG_FILE)
	@-rm -f $(TARGET_RSA_FILE)/rsa*