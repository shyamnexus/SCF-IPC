ROOT_PATH ?= $(shell pwd)
CPU_TYPE ?= NT9853X

ifneq (, $(filter $(CPU_TYPE), SSC369G NT9853X))
	CFLAGS += -DARCH_ARM_V8
else
	CFLAGS += -DARCH_ARM_V7
endif


ifneq (, $(filter $(CPU_TYPE), SSC339G))
	CROSS_COMPILE ?= arm-linux-gnueabihf-9.1.0
	LIB_TYPE ?= lib_gnueabihf-9.1.0
else ifneq (, $(filter $(CPU_TYPE), SSC369G))
	CROSS_COMPILE ?= aarch64-linux-gnu-sigmastar-10.2.1
	LIB_TYPE ?= lib_gnu-sigmastar-10.2.1
else ifneq (, $(filter $(CPU_TYPE), SSC327DE))
	CROSS_COMPILE ?= arm-buildroot-linux-uclibcgnueabihf
	LIB_TYPE ?= lib_uclibcgnueabihf
else ifneq (, $(filter $(CPU_TYPE), SSC335X))
	CROSS_COMPILE ?= arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31
	LIB_TYPE ?= lib_uclibcgnueabihf-uclibc1.0.31
	CFLAGS += -D_SDK_SC335X_16M_
else ifneq (, $(filter $(CPU_TYPE), NT9852X))
	CROSS_COMPILE ?= arm-ca9-linux-gnueabihf
	LIB_TYPE ?= lib_nt-ca9
else ifneq (, $(filter $(CPU_TYPE), AX620))
	CROSS_COMPILE ?= arm-linux-gnueabihf-7.5.0
	LIB_TYPE ?= lib_gnueabihf-7.5.0
else ifneq (, $(filter $(CPU_TYPE), MT9856X))
	CROSS_COMPILE ?= arm-ca9-linux-uclibcgnueabihf-8.4.0
	LIB_TYPE ?= lib_nt-ca9-uclibc-8.4.0
else ifneq (, $(filter $(CPU_TYPE), SSC379G))
	CROSS_COMPILE ?= arm-linux-gnueabihf-sigmastar-11.1.0
	LIB_TYPE ?= lib_gnueabihf-11.1.0
else ifneq (, $(filter $(CPU_TYPE), NT9853X))
	CROSS_COMPILE ?= aarch64-ca53-linux-gnu-10.4.0
	LIB_TYPE ?= lib_nt-ca53_aarch64-10.4.0
else
	$(error Not match $(CPU_TYPE))
endif

LDFLAGS += -Wl,-z,relro,-z,now,-z,noexecstack,-pie
CFLAGS += -fstack-protector-all -fPIE
 
# CFLAGS += -D_DEBUG_
CFLAGS += -O2 -lpthread


 
PUBLIC_PATH:=/home/public/ipc/git/C1.2/libplug/normal


# curl
CURL_PATH := $(PUBLIC_PATH)/ipc/libcurl_no_tls/open_libs
CFLAGS += -I$(CURL_PATH)/include
LDFLAGS += $(CURL_PATH)/libs/$(LIB_TYPE)/libcurl.a

#securec
CFLAGS += -I$(ROOT_PATH)/../../module/common/include
CFLAGS += -I$(PUBLIC_PATH)/opensource/securec
LDFLAGS += $(PUBLIC_PATH)/opensource/securec/libs/$(LIB_TYPE)/libsecurec.a

# rapidjson
RAPIDJSON_PATH := $(PUBLIC_PATH)/opensource/rapidjson/rapidjson-1.1.0
CFLAGS += -I$(RAPIDJSON_PATH)


SRC_FILE += $(ROOT_PATH)/ftp-manager.cpp
SRC_FILE += $(ROOT_PATH)/debug_tools.cpp
SRC_FILE += $(ROOT_PATH)/logmanage.cpp
SRC_FILE += $(ROOT_PATH)/serialog.cpp


TARGET := $(ROOT_PATH)/debug_tools
OBJECTS_DIR := $(ROOT_PATH)/object
DEPFILE := $(ROOT_PATH)/deps
OBJECT_FILE := $(addprefix $(OBJECTS_DIR)/, $(addsuffix .o, $(basename $(notdir $(SRC_FILE)))))
CXX := $(CROSS_COMPILE)-g++
STRIP := $(CROSS_COMPILE)-strip


.PHONY : clean all
all: change $(DEPFILE) $(TARGET)

$(DEPFILE):$(SRC_FILE) Makefile
	@echo "Generating new dependency file ...";
	@-rm -f $(DEPFILE)
	@for f in $(SRC_FILE); do \
	OBJ=$(OBJECTS_DIR)/`basename $$f|sed -e 's/\.cpp/\.o/' -e 's/\.cc/\.o/' -e 's/\.c/\.o/'`; \
          echo $$OBJ: $$f>> $(DEPFILE); \
		  echo '	@$(CXX) $$(CFLAGS) -c -o $$@ $$^; echo "[`date '+%H:%M:%S.%N'`]    $(CXX) -> $$(notdir $$@)"'>> $(DEPFILE); \
        done

-include $(DEPFILE)


$(TARGET):$(OBJECT_FILE)
	@$(CXX) $(CFLAGS) $(OBJECT_FILE) -pie -o "$@" $(LDFLAGS)
	@$(STRIP) $(TARGET)


change:
	@if [ ! -d $(OBJECTS_DIR) ]; then \
		mkdir -p $(OBJECTS_DIR); \
	else \
		rm -rf $(OBJECTS_DIR)/*; \
	fi;


clean:
	@-rm -f $(OBJECTS_DIR)/*
	@-rm -f $(DEPFILE)
