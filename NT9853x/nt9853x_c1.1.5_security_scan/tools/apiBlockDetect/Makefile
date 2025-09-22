PROJECT_ROOT=$(shell pwd)

include $(PROJECT_ROOT)/config.mk


# CROSS_COMPILE:=		# arm-himix200-linux-
CXX=$(CROSS_COMPILE)g++
STRIP:=$(CROSS_COMPILE)strip

EXE_NAME:=blockDetect
# CORELIB_DIR:=/home/kuangzhenfeng/nfs/app/core_lib_r6880

 
PROJECT_SRC:=
PROJECT_SRC+=$(PROJECT_ROOT)/apiBlockDetect.cpp



 
OPENDIR := /home/public/ipc/git/8.2.4/open_lib/
BENDIR := /home/public/ipc/git/C1.2/libplug/normal/ipc
RAPIDJASON_PATH := rapidjson/rapidjson-1.1.0
CURL_PATH := libcurl_no_tls/open_libs/libs
CURL_INCLUDE := libcurl_no_tls/open_libs/include/curl

o_flags += -I$(BENDIR)/$(CURL_INCLUDE) -I$(BENDIR)/$(CURL_PATH) -I$(OPENDIR)/$(RAPIDJASON_PATH)

Plate := lib_gnueabihf-9.1.0

ifeq ($(CROSS_COMPILE),arm-buildroot-linux-uclibcgnueabihf-)
LIBDIR :=lib_uclibcgnueabihf
CFLAGS += -march=armv7-a -DARCH_ARM_V7
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-ca9-linux-gnueabihf-)
LIBDIR :=lib_nt-ca9
CFLAGS += -march=armv7-a -DARCH_ARM_V7
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-linux-gnueabihf-9.1.0-)
LIBDIR :=lib_gnueabihf-9.1.0
CFLAGS += -march=armv7-a -DARCH_ARM_V7
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-linux-gnueabihf-7.5.0-)
LIBDIR :=lib_gnueabihf-7.5.0
CFLAGS += -march=armv7-a -DARCH_ARM_V7
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31-)
C_FLAGS += -D_SDK_SC335X_16M_
LIBDIR :=lib_uclibcgnueabihf-uclibc1.0.31
CFLAGS += -march=armv7-a -DARCH_ARM_V7
endif

ifeq ($(CROSS_COMPILE),aarch64-linux-gnu-sigmastar-10.2.1-)
C_FLAGS += -D_SDK_SC369G_128M_
LIBDIR :=lib_gnu-sigmastar-10.2.1
CFLAGS += -march=armv8-a -DARCH_ARM_V8
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-linux-gnueabihf-sigmastar-11.1.0-)
LIBDIR :=lib_gnueabihf-11.1.0
CFLAGS += -march=armv7-a -DARCH_ARM_V7
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),arm-ca9-linux-uclibcgnueabihf-8.4.0-)
LIBDIR :=lib_nt-ca9-uclibc-8.4.0
CFLAGS += -march=armv8-a -DARCH_ARM_V8
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

ifeq ($(CROSS_COMPILE),aarch64-ca53-linux-gnu-10.4.0-)
LIBDIR :=lib_nt-ca53_aarch64-10.4.0
CFLAGS += -march=armv8-a -DARCH_ARM_V8 -fstack-protector-all
LDFLAGS+= -Wl,-z,relro,-z,now
l_flags += $(BENDIR)/$(CURL_PATH)/$(LIBDIR)/libcurl.a
endif

CFLAGS:=
#CFLAGS+= -g -rdynamic
CFLAGS+=$(PROJECT_INC)
# CFLAGS += -D_SDK_SC329Q_128M_WIFI_			# 329Q WIFI

LDFLAGS+=-lpthread -ldl
LDFLAGS+=$(STATIC_LIB_LIST)


OBJECTS_DIR:=$(PROJECT_ROOT)/object
OBJECT_FILE:=$(addprefix $(OBJECTS_DIR)/, $(addsuffix .o, $(basename $(notdir $(PROJECT_SRC)))))
DEPFILE:=$(PROJECT_ROOT)/deps

all: $(DEPFILE) $(EXE_NAME)

$(DEPFILE): $(PROJECT_SRC)
	@echo "Generating new dependency file ...";

	@-rm -f $(DEPFILE)
	@for f in $(PROJECT_SRC); do \
	OBJ=$(OBJECTS_DIR)/`basename $$f|sed -e 's/\.cpp/\.o/' -e 's/\.c/\.o/'`; \
          echo $$OBJ: $$f>> $(DEPFILE); \
		  echo '	@$(CXX) $(CFLAGS) $$(o_flags) -c -fPIE -pie -o $$@ $$^; echo "$(CXX) -> $$(notdir $$@)"'>> $(DEPFILE); \
        done


-include $(DEPFILE)

############################################
$(EXE_NAME): $(OBJECT_FILE)
	@echo "linking all objects ..."
	@$(CXX) $(o_flags) $(OBJECT_FILE) -pie -o "$@" $(LDFLAGS) $(l_flags)
	$(STRIP) $(EXE_NAME)

clean:
	@-rm -f $(EXE_NAME)
	@-rm -f $(OBJECTS_DIR)/*.o
	@-rm -f $(DEPFILE)
