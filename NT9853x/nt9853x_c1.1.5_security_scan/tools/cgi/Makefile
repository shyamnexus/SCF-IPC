COMPILER_PREFIX = $(HOST_FLAG)-
CFLAGS = $(exe_cflags)
CPPFLAGS = $(CFLAGS) -std=gnu++11
LDFLAGS = $(exe_ldflags)
CROSS_LIB = $(lib_dir)
ExecFile = cgi

#PROJECT_ROOT := $(shell cd ../../../../../../../; pwd)

#OPENSOURCE_ROOT := $(PROJECT_ROOT)/opensource
#CORELIB_ROOT := $(PROJECT_ROOT)/core_lib_8.2.3

#RAPIDJSON = rapidjson-1.1.0 
#BOOST = boost_1_76_0
#OPENSSL = openssl-1.1.1l
#CURL = curl-8.12.1

#RAPIDJSON_PATH := $(OPENSOURCE_ROOT)/rapidjson/$(RAPIDJSON)       
#BOOST_PATH := $(OPENSOURCE_ROOT)/boost/$(BOOST)
#OPENSSL_PATH := $(OPENSOURCE_ROOT)/openssl/$(OPENSSL)/include 
#CURL_PATH := $(OPENSOURCE_ROOT)/curl/$(CURL)/include

SrcDir := ./src \
		  ./src/adapter \
		  ./src/funcs \

IncDir := ./src \
		  ./src/adapter \
		  ./src/funcs \


ObjDir := .obj/

#StaticLibs := $(SMART_LIB_DIR)/libs/$(CROSS_LIB)/libsmartctl.a
 
VPATH := $(SrcDir)

CSrcs := $(foreach CurDir,$(SrcDir),$(wildcard $(CurDir)/*.c))
CppSrcs := $(foreach CurDir,$(SrcDir),$(wildcard $(CurDir)/*.cpp))
Objects := $(addprefix $(ObjDir), $(addsuffix .o,$(notdir $(basename $(CSrcs) $(CppSrcs)))))

CDeps:= $(addsuffix .cdep, $(addprefix $(ObjDir), $(basename $(notdir $(CSrcs)))))
CppDeps := $(addsuffix .cppdep, $(addprefix $(ObjDir), $(basename $(notdir $(CppSrcs)))))

#CC := arm-ca9-linux-gnueabihf-g++ -Wno-psabi
#CXX := arm-ca9-linux-gnueabihf-g++ -Wno-psabi

# SC338Q SC30KQ arm-linux-gnueabihf-9.1.0-
CC := arm-linux-gnueabihf-9.1.0-g++ -Wno-psabi
CXX := arm-linux-gnueabihf-9.1.0-g++ -Wno-psabi

AR := $(COMPILER_PREFIX)ar


CFLAGS += $(addprefix -I,$(IncDir))
CPPFLAGS += $(addprefix -I,$(IncDir))
LDFLAGS += -lstdc++ -lm -lpthread -lrt


$(ExecFile): $(Objects) $(StaticLibs)
	$(CC) $(LDFLAGS) $^ -o $@ 
	#$(COMPILER_PREFIX)strip $(ExecFile)
	
	
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(MAKECMDGOALS),cleandep)
-include $(CDeps)
-include $(CppDeps)
endif
endif

$(ObjDir)%.cdep: %.c
	$(create_dep_file)

$(ObjDir)%.cppdep: %.cpp
	$(create_dep_file)

$(ObjDir)%.o:%.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(ObjDir)%.o:%.cpp
	$(CXX) $(CPPFLAGS) -c -o $@ $<

define create_dep_file
	@echo Updating dependance ====\> $@;\
	rm -f $@; \
	$(CC) $(CFLAGS) -MM $< | sed 's,$(*F).o:,$(ObjDir)$*.o $@:,g' > $@;
endef

.PHONY: clean
clean:
	-rm -f $(ExecFile) $(Objects) $(CDeps) $(CppDeps)

.PHONY: cleandep
cleandep:
	-rm -f $(ObjDir)*.cppdep $(ObjDir)*.cdep

