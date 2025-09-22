PROJECT_ROOT=$(shell pwd)

include $(PROJECT_ROOT)/config.mk


# CROSS_COMPILE:=		# arm-himix200-linux-
CXX=$(CROSS_COMPILE)g++
STRIP:=$(CROSS_COMPILE)strip

EXE_NAME:=ttyDemo
# CORELIB_DIR:=/home/kuangzhenfeng/nfs/app/core_lib_r6880

 
PROJECT_SRC:=
PROJECT_SRC+=$(PROJECT_ROOT)/ttyDemo.cpp


 
PROJECT_INC:=
# PROJECT_INC+=-Iinclude
# PROJECT_INC+=-I$(PROJECT_ROOT)/Rslib/libhal/include
# PROJECT_INC+=-I$(PROJECT_ROOT)/common
# PROJECT_INC+=-I$(CORELIB_DIR)/headeronly_lib
# PROJECT_INC+=-I$(CORELIB_DIR)/boost
# PROJECT_INC+=-I$(CORELIB_DIR)/openssl
# PROJECT_INC+=-I$(CORELIB_DIR)/rapidjson

 
STATIC_LIB_LIST:=
# LDFLAGS+=-L$(PROJECT_ROOT)/Rslib/libhal/lib/$(GCC_TYPE)/$(CPU_TYPE) -ldevhal
# STATIC_LIB_LIST+=$(CORELIB_DIR)/curl/libs/lib_x200/libcurl.a
# STATIC_LIB_LIST+=$(CORELIB_DIR)/openssl/libs/lib_x200/libssl.a
# STATIC_LIB_LIST+=$(CORELIB_DIR)/openssl/libs/lib_x200/libcrypto.a

### MTK	###
# PROJECT_INC+=-I$(PROJECT_ROOT)/Sdklib/CH226/include
###########

#### new buffer ###
# PROJECT_SRC+=$(PROJECT_ROOT)/new_buffer/newbuffer.cpp
# PROJECT_SRC+=$(PROJECT_ROOT)/new_buffer/DoubleIndexList.cpp
# PROJECT_INC+=-I$(PROJECT_ROOT)/new_buffer
###################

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
		  echo '	@$(CXX) $$(CFLAGS) -c -fPIE -pie -o $$@ $$^; echo "$(CXX) -> $$(notdir $$@)"'>> $(DEPFILE); \
        done


-include $(DEPFILE)

############################################
$(EXE_NAME): $(OBJECT_FILE)
	@echo "linking all objects ..."
	@$(CXX) $(CFLAGS) $(OBJECT_FILE) -pie -o "$@" $(LDFLAGS)
	$(STRIP) $(EXE_NAME)

clean:
	@-rm -f $(EXE_NAME)
	@-rm -f $(OBJECTS_DIR)/*.o
	@-rm -f $(DEPFILE)
