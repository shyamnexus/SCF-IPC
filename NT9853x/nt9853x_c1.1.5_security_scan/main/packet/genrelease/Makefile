export BUILDDATE=$(shell date '+%Y%m%d%H%M%S')

CFLAGS += -I$(IPC_PATH)/module/common/include
CFLAGS += -I$(PUBILC_ENUM_DATA_DIR)/pub_ipc_enumdata
CFLAGS += -I$(PUBILC_ENUM_DATA_DIR)/pub_ipc_nvr_enumdata
CFLAGS += -I$(RSLIB_MEDIA_DIR)/libmedia/include/common/
CFLAGS += -I./include
PROJECT_SRC:= genrelease.cpp
PROJECT_SRC += $(IPC_PATH)/module/common/chip_sensor_define.cpp
SD_PROJECT_SRC:= sdcardupgrade.cpp
PRODUCT_ENCRYPT_CONFIG_SRC:= encrypt_config.cpp

CFLAGS += -I$(CORELIB_DIR)/headeronly_lib
CFLAGS += -I$(OPENSOURCE_COMPONENT_BOOST_PATH)/$(OSC_BOOST)
CFLAGS += -include $(OPENSOURCE_COMPONENT_BOOST_PATH)/$(OSC_BOOST)/boost_config.h
CFLAGS += -I$(OPENSOURCE_COMPONENT_RAPIDJSON_PATH)/$(OSC_RAPIDJSON)
CFLAGS += -include $(OPENSOURCE_COMPONENT_RAPIDJSON_PATH)/$(OSC_RAPIDJSON)/rapidjson_config.h

ifeq ($(SUPPORT_COMPONENT_UPGRADE),y)
	CFLAGS += -D_SUPPORT_COMPONENT_UPGRADE_
	PROJECT_SRC += $(IPC_PATH)/module/common/base64.c
endif

ifeq ($(CONFIG_DEVICE_UPGRADEENCRYPT_SUPPORT), y)
	CFLAGS += -D_SUPPORT_UPGRADE_ENCRYPTION_
	LDFLAGS += -ldl -lpthread
	PROJECT_SRC += cipher.c
	CFLAGS += -I$(OPENSOURCE_COMPONENT_OPENSSL_PATH)/$(OSC_OPENSLL)/include
	CFLAGS += $(OPENSOURCE_COMPONENT_OPENSSL_PATH)/$(OSC_OPENSLL)/libs/lib_x86/libcrypto.a
	CFLAGS += $(OPENSOURCE_COMPONENT_OPENSSL_PATH)/$(OSC_OPENSLL)/libs/lib_x86/libssl.a
endif

# pseudo_rand_bytes
LDFLAGS += $(OPENSOURCE_COMPONENT_PSEUDO_RAND_BYTES_PATH)/libs/lib_x86/$(OSC_PSEUDO_RAND_BYTES)_$(OSC_OPENSLL).a

# libsecurec
CFLAGS += -I$(OPENSOURCE_COMPONENT_SECUREC_PATH)
LDFLAGS += $(OPENSOURCE_COMPONENT_SECUREC_PATH)/libs/lib_x86/libsecurec.a

ifeq ($(CONFIG_DEVICE_FLASHNAND_SUPPORT), y)
	CFLAGS += -D_FLASH_TYPE_NAND_
endif

ifeq ($(SUPPORT_IMAGES_DOUBLE_BACKUP), y)
    CFLAGS += -D_SUPPORT_IMAGES_DOUBLE_BACKUP_
endif

CFLAGS += -D_APP_GENRELEASE_X86 -Wno-error=deprecated-declarations -Wno-deprecated-declarations -w

.PHONY:all clean
all:
	@g++ -o ./genrelease $(PROJECT_SRC) $(CFLAGS) -std=c++2a $(LDFLAGS)
# @g++ -D__BUILDDATE__=$(BUILDDATE) -D_PRODUCT_CATEGORY_$(PRODUCT_CATEGORY)_ -o ./sdcardupgrade $(SD_PROJECT_SRC) $(CFLAGS) -std=c++2a $(LDFLAGS)
	@g++ -o ./encrypt_config $(PRODUCT_ENCRYPT_CONFIG_SRC) $(CFLAGS) -std=c++14 $(LDFLAGS)
	@chmod 755 ./genrelease
# @chmod 755 ./sdcardupgrade
	@chmod 755 ./encrypt_config
	
	@chmod 755 ./gr.sh
clean:
	@-rm -rf ./*.o
	@-rm -rf ./genrelease
	@-rm -rf ./sdcardupgrade
	@-rm -rf ./encrypt_config
