OPTEE_DIR = ../../linkoptee
TEEC_EXPORT = $(OPTEE_DIR)/optee_client/build/output

CFLAGS += -I$(TEEC_EXPORT)/include -I./ -fstack-protector-all -fPIC	
LDFLAGS += -lteec -L$(TEEC_EXPORT)/lib -Wl,-z,relro,-z,now,-z,noexecstack -shared

LDFLAGS_TEST += -lsecureinterface -L./

.PHONY:all
all:
	aarch64-ca53-linux-gnu-10.4.0-gcc $(CFLAGS) ./secureinterface.c -O2 -shared -o libsecureinterface.so $(LDFLAGS)
	@aarch64-ca53-linux-gnu-10.4.0-strip *.so
	cp -rf *.so ../../BSP/root-fs/rootfs/lib/
test:
	aarch64-ca53-linux-gnu-10.4.0-gcc -I./  $(LDFLAGS_TEST) -g ./test_secureinterface.c  -o test_secureinterface 
.PHONY:clean
clean:
	rm -rf libdevhal.so 


 