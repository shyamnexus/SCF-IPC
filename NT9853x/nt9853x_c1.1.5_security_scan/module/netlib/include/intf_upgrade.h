
/**
 * Zhong caiwang <caiwang213@gmail.com>
 * Apr 2011-06-04
 *
 * Paramenter config relevant interface defines.
 */

#ifndef __INTF_UPGRADE_H__
#define __INTF_UPGRADE_H__

#include "exception.h"
#include "RS_Upgrade.h"
typedef enum tag_StateBitmap_E
{
	SB_UPGRADE_DOING = 0,
	SB_UPGRADE_SUCC,
	SB_IN_USERINTERFACE

}StateBitmap_E;
typedef enum tag_UPVersion_E
{
	UPVer_UBoot = 0,
	UPVer_Kernel,
	UPVer_Rootfs,
	UPVer_App,
	UPVer_Logo,
	UPVer_SlaveBoot,
	UPVer_SlaveKernel,
	UPVer_SlaveRootfs,
	UPVer_WWW,
	UPVer_FPGA
}UPVersion_E;

#endif
