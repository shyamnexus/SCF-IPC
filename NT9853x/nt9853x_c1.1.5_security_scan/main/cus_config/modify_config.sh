echo "****************************** show $IPC_PATH/main/release/config info ******************************"
 

#if [ "$CUSTOM" = "_IE_CUSTOMER_=23" ]; then
#    CLOUD_CUSTOMER=se0-normal
#elif [ "$CUSTOM" = "_IE_CUSTOMER_=452" ]; then
#    CLOUD_CUSTOMER=a00-iptronic
#fi


if [ "$CHIP_TYPE" = "CHIP_SC339G_128M" ]; then
    UPGRADE_PREFIX=IPCSC339G_128M
    OTA_DIR_NAME=CH122Mx_F128M
    MODEL_NAME=CH122Mx_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC369G_128M" ]; then
    UPGRADE_PREFIX=IPCSC369G_128M
    OTA_DIR_NAME=CH9xM8_F128M
    MODEL_NAME=CH9xM8_F128M
    PRODUCT_CODE=RPP4A
elif [ "$CHIP_TYPE" = "CHIP_SC338G_128M" ]; then
    UPGRADE_PREFIX=IPCSC338G_128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC338Q_64M" ]; then
    UPGRADE_PREFIX=IPCSC338Q_64M
    OTA_DIR_NAME=CH48Mx_F64M
    MODEL_NAME=CH48Mx_F64M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC335X_16M" ]; then
    UPGRADE_PREFIX=IPCSC335X_16M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC335X_128M" ]; then
    UPGRADE_PREFIX=IPCSC335X_128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC335X_128M_HOME" ]; then
    UPGRADE_PREFIX=IPCSC335X_128M_HOME
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC30KQ_128M" ]; then
    UPGRADE_PREFIX=IPCSC30KQ_128M
    OTA_DIR_NAME=CH56Mx_F128M
    MODEL_NAME=CH56Mx_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98529" ]; then
    UPGRADE_PREFIX=IPCNT98529
    if [ "$CHIP" = "NT98529_DSENSOR" ]; then
        OTA_DIR_NAME=CHx4N6_F128M
        MODEL_NAME=CHx4N6_F128M
    else
        OTA_DIR_NAME=CH122Nx_F128M_768
        MODEL_NAME=CH122Nx_F128M_768
    fi
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98528" ]; then
    UPGRADE_PREFIX=IPCNT98528
    OTA_DIR_NAME=CH48N3_F128M
    MODEL_NAME=CH48N3_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98525" ]; then
    UPGRADE_PREFIX=IPCNT98525
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98525_DOME" ]; then
    UPGRADE_PREFIX=IPCNT98525_DOME
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98528_DOME" ]; then
    UPGRADE_PREFIX=IPCNT98528_DOME
    OTA_DIR_NAME=CH8N8_F128M
    MODEL_NAME=CH8N8_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98529_M512M" ]; then
    UPGRADE_PREFIX=IPCNT98529_M512M
    OTA_DIR_NAME=CH96Nx_F128M_512
    MODEL_NAME=CH96Nx_F128M_512
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98529_M512M_DOME" ]; then
    UPGRADE_PREFIX=IPCNT98529_M512M_DOME
    OTA_DIR_NAME=CH8N9_F128M
    MODEL_NAME=CH8N9_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_AX620" ]; then
    UPGRADE_PREFIX=IPCAX620
    OTA_DIR_NAME=CH41Ax_F256M
    MODEL_NAME=CH41Ax_F256M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98528_THERMAL" ]; then
    UPGRADE_PREFIX=IPCNT98528_THERMAL
    PRODUCT_CODE=undefined
elif [ "$CHIP_TYPE" = "CHIP_NT98566" ]; then
    UPGRADE_PREFIX=IPCNT9856XF64M
    OTA_DIR_NAME=CH98N5_F128M_WiFi
    MODEL_NAME=CH98N5_F128M_WiFi
    PRODUCT_CODE=undefined
elif [ "$CHIP_TYPE" = "CHIP_NT98566_F16M" ]; then
    UPGRADE_PREFIX=IPCNT9856XF16M
    PRODUCT_CODE=undefined
elif [ "$CHIP_TYPE" = "CHIP_NT98566_F64M_LOREX" ]; then
    UPGRADE_PREFIX=IPCNT9856XF64M
    PRODUCT_CODE=undefined
elif [ "$CHIP_TYPE" = "CHIP_SC379G_THERMAL" ]; then
    UPGRADE_PREFIX=IPCSC379G_THERMAL
    OTA_DIR_NAME=CT52Mx_F128M
    MODEL_NAME=CT52Mx_F128M
    PRODUCT_CODE=undefined
elif [ "$CHIP_TYPE" = "CHIP_NT98529_DOME" ]; then
    UPGRADE_PREFIX=IPCNT98529_DOME
    OTA_DIR_NAME=CH8N4_F128M
    MODEL_NAME=CH8N4_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC379G_128M_DOME" ]; then
    UPGRADE_PREFIX=IPCSC379G_128M_DOME
    OTA_DIR_NAME=CH8xM6_F128M
    MODEL_NAME=CH8xM6_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_SC379G_128M" ]; then
    UPGRADE_PREFIX=IPCSC379G_128M
    OTA_DIR_NAME=CH94Mx_F128M
    MODEL_NAME=CH94Mx_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98538" ]; then
    UPGRADE_PREFIX=IPCNT98538
    OTA_DIR_NAME=CH56N0_F128M
    MODEL_NAME=CH56N0_F128M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98539" ]; then
    UPGRADE_PREFIX=IPCNT98539
    OTA_DIR_NAME=CH121Nx_F256M
    MODEL_NAME=CH121Nx_F256M
    PRODUCT_CODE=RPC
elif [ "$CHIP_TYPE" = "CHIP_NT98539_E8G" ]; then
    UPGRADE_PREFIX=IPCNT98539_E8G
    OTA_DIR_NAME=CB48NX_E8G
    MODEL_NAME=CB48NX_E8G
    PRODUCT_CODE=undefined
fi

 
if [ -z "$MODEL_NAME" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> MODEL_NAME is empty \e[0m"
	exit 1
else
    echo "model = $MODEL_NAME"
    sed -i 's/"model": "undefined",/"model": "'$MODEL_NAME'",/' $IPC_PATH/main/release/CloudConfigSync.json
fi

 
APP_VERSION=V2.1.6.0_$BUILD_DATE
if [ -z "$APP_VERSION" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> APP_VERSION is empty \e[0m"
	exit 1
else
    echo "AppVersion = $APP_VERSION"
    sed -i 's/^AppVersion=V.*/AppVersion='$APP_VERSION';/' $IPC_PATH/main/release/config
fi

 
if [ -z "$UPGRADE_PREFIX" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> UPGRADE_PREFIX is empty \e[0m"
	exit 1
else
    echo "UpgradePrefix = $UPGRADE_PREFIX"
    sed -i 's/^UpgradePrefix=IPC.*/UpgradePrefix='$UPGRADE_PREFIX';/' $IPC_PATH/main/release/config
fi

 
#if [ -z "$CLOUD_CUSTOMER" ]; then
#    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> CLOUD_CUSTOMER is empty \e[0m"
#	exit 1
#else
#    echo "CloudCustomer = $CLOUD_CUSTOMER"
#    sed -i 's/^CloudCustomer=.*/CloudCustomer='$CLOUD_CUSTOMER';/' $IPC_PATH/main/release/config
#fi

 
if [ -z "$OTA_DIR_NAME" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> OTA_DIR_NAME is empty \e[0m"
	exit 1
else
    echo "OTADirName = $OTA_DIR_NAME"
    sed -i 's/^OTADirName=undefined;/OTADirName='$OTA_DIR_NAME';/' $IPC_PATH/main/release/config
fi

 
if [ -z "$PRODUCT_CODE" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> PRODUCT_CODE is empty \e[0m"
	exit 1
elif [ "$PRODUCT_CODE" = "undefined" ]; then
    echo "ProductCode = $PRODUCT_CODE"
    sed -i 's/^ProductCode=.*/#ProductCode=undefined;/' $IPC_PATH/main/release/config
else
    echo "ProductCode = $PRODUCT_CODE"
    sed -i 's/^ProductCode=.*/ProductCode='$PRODUCT_CODE';/' $IPC_PATH/main/release/config
fi

 
echo -e "\n" >> $IPC_PATH/main/release/config

 
if [ "$PRODUCT_CATEGORY" = "GP" ]; then
    SOURCE_PRODUCT_CATEGORY=$PUBILC_ENUM_DATA_DIR/product_category/GP_product_category_config
	PROGRAM_SIGN=0xa0c1
elif [ "$PRODUCT_CATEGORY" = "RP" ]; then
    SOURCE_PRODUCT_CATEGORY=$PUBILC_ENUM_DATA_DIR/product_category/RP_product_category_config
	PROGRAM_SIGN=0xa0c2
elif [ "$PRODUCT_CATEGORY" = "OP" ]; then
	SOURCE_PRODUCT_CATEGORY=$PUBILC_ENUM_DATA_DIR/product_category/OP_product_category_config
	PROGRAM_SIGN=0xa0c3
else
	SOURCE_PRODUCT_CATEGORY=$PUBILC_ENUM_DATA_DIR/product_category/non-existent
fi

 
if [ -z "$PROGRAM_SIGN" ]; then
    echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> PROGRAM_SIGN is empty \e[0m"
    exit 1
else
    echo "PROGRAM_SIGN = $PROGRAM_SIGN"
    echo -e "\nPROGRAM_SIGN=$PROGRAM_SIGN;" >> $IPC_PATH/main/release/config
fi

 
echo -e "\n" >> $IPC_PATH/main/release/config

if [ -f $SOURCE_PRODUCT_CATEGORY ]; then
	cp $SOURCE_PRODUCT_CATEGORY $IPC_PATH/main/release/product_category_config
	$IPC_PATH/main/sw_package/encrypt_config $IPC_PATH/main/release/product_category_config $IPC_PATH/main/release/config
fi

echo "****************************** end ******************************"