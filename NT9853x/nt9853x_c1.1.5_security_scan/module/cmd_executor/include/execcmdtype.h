#ifndef EXECCMDTYPE_H
#define EXECCMDTYPE_H

enum ExecMainCmdType {
    EMCT_QuickCmd,
    EMCT_SlowCmd
};

enum ExecSubCmdType {
    ESCT_Test,
    ESCT_Parted,
    ESCT_CallSystem,
    ESCT_StartDhcpServer,
    ESCT_GetDhcpState,
    ESCT_CallDhcpCallback,
    ESCT_ReadNandFlash,
    ESCT_WriteNandFlash,
    ESCT_WriteNandForUpgrade,
    ESCT_checkHddSmartctl,
    ESCT_CrcNandFlash,
};

#endif // EXECCMDTYPE_H
