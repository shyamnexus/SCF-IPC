
include $(IPC_PATH)/main/Makefile.param

ifneq (, $(filter $(CPU_TYPE), SSC327DE))
	SOURCE_PATH ?= $(SENSORS_DIR)/MTK/MS327DE
else ifneq (, $(filter $(CPU_TYPE), SSC339G))
	SOURCE_PATH ?= $(SENSORS_DIR)/MTK/MS33X
else ifneq (, $(filter $(CPU_TYPE), SSC369G))
	SOURCE_PATH ?= $(SENSORS_DIR)/MTK/MS369
else ifneq (, $(filter $(CPU_TYPE), SSC335X))
	SOURCE_PATH ?= $(SENSORS_DIR)/MTK/MS335
else ifneq (, $(filter $(CPU_TYPE), NT98525 NT98528 NT98529 NT98529_2_2))
	SOURCE_PATH ?= $(SENSORS_DIR)/NOVATEK/NT9852X
else ifneq (, $(filter $(CPU_TYPE), AX620))
	SOURCE_PATH ?= $(SENSORS_DIR)/AXERA/AX620
else ifneq (, $(filter $(CPU_TYPE), NT98566))
	SOURCE_PATH ?= $(SENSORS_DIR)/NOVATEK/NT9856X
else ifneq (, $(filter $(CPU_TYPE), SSC379G))
	SOURCE_PATH ?= $(SENSORS_DIR)/MTK/MS379
else ifneq (, $(filter $(CPU_TYPE), NT98538 NT98539))
	SOURCE_PATH ?= $(SENSORS_DIR)/NOVATEK/NT9853X
else
	$(error SOURCE_PATH not defined! Please check!)
endif

TARGET_PATH ?= $(IPC_PATH)/main/release
PG_SOURCE_PATH ?= $(IPC_PATH)/main/common/$(CPU_TYPE)

ifneq (, $(filter $(CPU_TYPE), SSC327DE))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ms327de.so
else ifneq (, $(filter $(CPU_TYPE), SSC339G))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ms33x.so
else ifneq (, $(filter $(CPU_TYPE), SSC369G))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ms369.so
else ifneq (, $(filter $(CPU_TYPE), SSC335X))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ms335.so
else ifneq (, $(filter $(CPU_TYPE), NT98525 NT98528 NT98529 NT98529_2_2))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_nt9852x.so
else ifneq (, $(filter $(CPU_TYPE), AX620))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ax620.so
else ifneq (, $(filter $(CPU_TYPE), NT98566))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_nt9856x.so
else ifneq (, $(filter $(CPU_TYPE), SSC379G))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_ms379g.so
else ifneq (, $(filter $(CPU_TYPE), NT98538 NT98539))
	SENSOR_MAIN_LIKER := $(SOURCE_PATH)/libsensor/libsns_nt9853x.so
else
	$(error SENSOR_MAIN_LIKER not defined! Please check!)
endif

.PHONY : all change
all:
ifeq (,$(wildcard $(SOURCE_PATH)))
	$(error $(shell echo -e "$(SOURCE_PATH) is non-existent ..."));
endif
ifneq ( , $(filter $(CPU_TYPE), NT98538 NT98539))
	@cp -f $(PG_SOURCE_PATH)/* $(TARGET_PATH);
endif
	@mkdir -p $(TARGET_PATH)/sensor_configs;
	@mkdir -p $(TARGET_PATH)/sensorlib;
	@cp -rfa $(SOURCE_PATH)/* $(TARGET_PATH)/sensor_configs;
	@rm -rf $(TARGET_PATH)/sensor_configs/libsensor;
	@cp -f $(SENSOR_MAIN_LIKER) $(TARGET_PATH)/sensor_configs;
ifneq (, $(filter $(CHIP_TYPE), CHIP_NT98566_F16M))	
	@rm -rf $(TARGET_PATH)/sensor_configs/sc401ai;
endif

change:
	@ln -fs $(SENSOR_MAIN_LIKER) $(IPC_PATH)/main/libs/libsensor.so
