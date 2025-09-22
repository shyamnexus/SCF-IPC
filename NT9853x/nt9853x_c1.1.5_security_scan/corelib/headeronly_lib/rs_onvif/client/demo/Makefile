MAIN_SOURCES += $(wildcard *.cpp)
SOURCES += $(wildcard ../src/*.cpp)
HEADERS = $(wildcard ../include/*.h)

OBJ_DIR = ./objs
TARGET = client
REL_TARGET = ./$(TARGET)
MAIN_OBJ_FILES = $(MAIN_SOURCES:%.cpp=$(OBJ_DIR)/%.o)
OBJ_FILES  := $(addprefix $(OBJ_DIR)/, $(addsuffix .o, $(basename $(notdir $(SOURCES)))))

OPENSOURCE =  /home/dgq/share/work/opensource
CORE_LIB = /home/dgq/share/work

BOOST_INC_DIR =$(OPENSOURCE)/boost/boost_1_80_0
RAPIDXML_INC_DIR = $(OPENSOURCE)/rapidxml/rapidxml-1.13
RS_INC_DIR = $(CORE_LIB)/headeronly_lib
SEC_LIB_INC_DIR = $(OPENSOURCE)/securec
SSH_INC_DIR = $(OPENSOURCE)/ssh/libssh2-1.9.0
OPENSSL_INC_DIR =$(OPENSOURCE)/openssl/openssl-3.1.1/include
CURL_INC_DIR = $(OPENSOURCE)/curl/curl-7.83.1/include

INCLUDES += -I../include
INCLUDES += -I$(BOOST_INC_DIR)
INCLUDES += -I$(RAPIDXML_INC_DIR)
INCLUDES += -I$(SEC_LIB_INC_DIR) 
INCLUDES += -I$(RS_INC_DIR)
INCLUDES += -I$(OPENSSL_INC_DIR)
INCLUDES += -I$(SSH_INC_DIR)
INCLUDES += -I$(CURL_INC_DIR)

CURL_LIB_DIR += $(OPENSOURCE)/curl/curl-7.83.1/libs/lib_x86/libcurl_libssh2-1.9.0_openssl-3.1.1.a
SSH2_LIB_DIR = $(OPENSOURCE)/ssh/libssh2-1.9.0/libs/lib_x86/libssh2_openssl-3.1.1.a
SECUREC_LIB_DIR = $(OPENSOURCE)/securec/libs/lib_x86/libsecurec.a
OPENSSL_LIB_DIR = $(OPENSOURCE)/openssl/openssl-3.1.1/libs/lib_x86/libssl.a
CRYPTO_LIB_DIR = $(OPENSOURCE)/openssl/openssl-3.1.1/libs/lib_x86/libcrypto.a
ZLIB_LIB_DIR = $(OPENSOURCE)/zlib/zlib-1.2.12/libs/lib_x86/libz.a

LIBRARIES += $(CURL_LIB_DIR)
LIBRARIES += $(SSH2_LIB_DIR)
LIBRARIES += $(SECUREC_LIB_DIR)
LIBRARIES += $(OPENSSL_LIB_DIR)
LIBRARIES += $(CRYPTO_LIB_DIR)
LIBRARIES += $(ZLIB_LIB_DIR)


LINK = $(MVTOOL_PREFIX)g++
CC = $(MVTOOL_PREFIX)g++ $(INCLUDES) -c

C_FLAGS += -O2 -std=c++11 -Wno-unused-result -Wno-deprecated-declarations
LD_FLAGS += $(LIBRARIES) -ldl -lpthread 

.PHONY: clean

all:  $(REL_TARGET) 

$(REL_TARGET):   $(MAIN_OBJ_FILES) $(OBJ_FILES) 
	$(LINK) -o $@ $^ $(LD_FLAGS)

$(MAIN_OBJ_FILES): $(OBJ_DIR)/%.o: ./%.cpp $(HEADERS)
	@mkdir -p $(OBJ_DIR)
	$(CC) $(C_FLAGS) -o $@ $<

$(OBJ_FILES): $(OBJ_DIR)/%.o: ../src/%.cpp $(HEADERS)
	@mkdir -p $(OBJ_DIR)
	$(CC) $(C_FLAGS) -o $@ $<

clean:
	-$(RM) -r $(OBJ_DIR)
	-$(RM) -r $(REL_TARGET)
	-$(RM) -r *.o