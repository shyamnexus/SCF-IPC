#ifndef CMDERTYPES_H
#define CMDERTYPES_H

#include <sys/types.h>

struct DhcpdCbParm_T {
	unsigned char arucMac[16];
	unsigned int uiIp;	 	
	unsigned char arucLcIp[4];	
	unsigned char arucLcMac[6];
	unsigned char ucMode;	 
	unsigned char ucJdg;
	char arcLcItf[16];
};

typedef void (*dhcpd_mac_filter)(struct DhcpdCbParm_T *);

#endif // CMDERTYPES_H
