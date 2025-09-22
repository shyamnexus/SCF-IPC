PROJECT_SRC := attach_crc.cpp

CFLAGS += --std=c++17 -w
CFLAGS += -I$(OPENSOURCE_COMPONENT_RAPIDJSON_PATH)/$(OSC_RAPIDJSON)
CFLAGS += -include $(OPENSOURCE_COMPONENT_RAPIDJSON_PATH)/$(OSC_RAPIDJSON)/rapidjson_config.h

.PHONY:all clean
all:
	@g++ -o ./attach_crc $(PROJECT_SRC) $(CFLAGS)
	@chmod 755 ./attach_crc

clean:
	@-rm -rf ./*.o
	@-rm -rf ./attach_crc
