
#CROSS_COMPILER = arm-himix400-linux-
CROSS_COMPILER=arm-hisiv600-linux-

#RELEASE_LIB_PATH = /lib_x86

ifeq ($(CROSS_COMPILER),arm-himix400-linux-)
CFLAGS += -mcpu=cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH:= /lib_v400
endif

ifeq ($(CROSS_COMPILER),arm-hisiv600-linux-)
RELEASE_LIB_PATH :=$(RELEASE_LIB_PATH)/lib_v600
CFLAGS += -mcpu=cortex-a17.cortex-a7 -mfloat-abi=softfp -mfpu=neon-vfpv4 -mno-unaligned-access -fno-aggressive-loop-optimizations
RELEASE_LIB_PATH:= /lib_v600
endif

CFLAGS += -g -DRAPIDJSON_HAS_STDSTRING -std=gnu++11
BOOST_DIR_RS=/home/hedongqin/svn/opensource/opensource_output
HEADER_ONLY_LIB=/home/hedongqin/svn/core_lib_8.2.2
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


CC = $(CROSS_COMPILER)g++
#CC = g++

TARGET = main-v600
	
all: 	
	$(CC) -s $(CFLAGS) demon.cpp -I./ $(LDFLAGS) -std=c++11 -lpthread -lrt -ldl -o $(TARGET) -w

clean:
	rm -rf *.o main-v600

 

