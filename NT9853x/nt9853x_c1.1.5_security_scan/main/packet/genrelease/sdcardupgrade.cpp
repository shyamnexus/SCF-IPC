
#include <iostream>
// 1 -- ./package_command image_folder CHIP_ID ForceUpgrade BoardID SensorID SensorLibPath;
int main(int argc, char **argv)
{
    /*
 
 
 
     */
#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    printf("\n\n\n\tRS_genelease Version:1.3\n\n\n");
#else
    printf("\n\n\n\tRS_genelease Version:1.1\n\n\n");
#endif

#ifdef _SUPPORT_UPGRADE_ENCRYPTION_
    return (ipccommon::generate::packet(argc, argv, false,ipccommon::generate::GT_NONE)) ? 0 : -1;
#else
    return (ipccommon::generate::packet(argc, argv, false,ipccommon::generate::GT_NONE)) ? 0 : -1;
#endif
}