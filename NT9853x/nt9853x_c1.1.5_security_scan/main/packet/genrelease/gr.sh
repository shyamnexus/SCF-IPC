#!/bin/bash
 build_time=$1
 
main_dir_path=$2
#############################################################################################

genrelease_param_file=./genrelease_param.txt
rm -rf $genrelease_param_file

 
chip_type_id=$(echo $CHIP_ID | cut -d'=' -f2)
echo "chip_type_id=$chip_type_id" >> $genrelease_param_file

 
custom_id=$(echo $CUSTOM | cut -d'=' -f2)

 
echo "build_time=$build_time" >> $genrelease_param_file

 
image_dir_path=./Burning_Image
echo "image_dir_path=$image_dir_path" >> $genrelease_param_file

 
if [ "$SUPPORT_SECURE_BOOT" = "y" ]; then
	echo "support_secure_boot=true" >> $genrelease_param_file
fi

 
echo "product_category=$PRODUCT_CATEGORY" >> $genrelease_param_file

#
 
#
if [ ! -f $main_dir_path/release/config ] ; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> $main_dir_path/release/config is non-existent \e[0m"
	exit 1
fi
 
app_image_version_date=`grep AppVersion= $main_dir_path/release/config | awk -F "[_;]" '{print $2}'`
 
upgrade_prefix=`grep UpgradePrefix= $main_dir_path/release/config | awk -F "[=;]" '{print $2}'`
echo "upgrade_prefix=$upgrade_prefix" >> $genrelease_param_file

#
 
#
if [ -f $main_dir_path/www-V*.zip ]; then
	if [ -f $image_dir_path/www-V* ]; then
		echo -e "\e[1;33m Web package (\e[1;31m`ls ../www-V*.zip | cut -d/ -f 2`\e[1;33m) detected, do you want to update?(y/n)\e[0m"
		read g

		if [ "$g" = "yes" ] || [ "$g" = "YES" ] || [ "$g" = "y" ] || [ "$g" = "Y" ]; then
			update_www_image=true
		else
			update_www_image=false
		fi
	else
		echo -e "\e[1;33m Attention: {$(basename "$0")}<$LINENO> www will update, web package (`ls ../www-V*.zip | cut -d/ -f 2`) \e[0m"
		update_www_image=true
	fi

	if [ $update_www_image = "true" ]; then
		if [ "$upgrade_prefix" = "IPCNT9856XF16M" ]; then
			pushd $main_dir_path; \
			chmod 755 $main_dir_path/packwww.sh
			./packwww.sh $custom_id "false" $chip_type_id "true"
			popd;
		else
			pushd $main_dir_path; \
			chmod 755 $main_dir_path/packwww.sh
			./packwww.sh $custom_id "false" $chip_type_id "false"
			popd;
		fi
	else
		echo -e "\e[1;33m Attention: {$(basename "$0")}<$LINENO> Ignore update www \e[0m"
	fi
fi

# search www
for www_image_path in $image_dir_path/www_[TV][0-9][0-9][0-9][0-9][0-9][0-9]
do
	if [ -f $www_image_path ]; then
		break;
	fi
done
if [ ! -f $www_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no www for generate release packet \e[0m"
	exit 1
fi
www_image_version=$(basename ${www_image_path} | gawk '{print substr($1,5,7)}')
echo "www_image_path=$www_image_path" >> $genrelease_param_file
echo "www_image_version=$www_image_version" >> $genrelease_param_file

#
 
#
APP_FILE_SUFFIX=(
"IPC3516D"	#0
"IPC3516A"	#1
"IPC3519"	#2
"IPC3516D_HK"	#3
"IPC3516C"	#4
"IPC3519_8M"	#5
"IPC3519_256M"	#6
"IPC3519_HK"	#7
"IPC3519_32M"	#8
"IPC3519_32M_M256M"	#9
"IPCCH256"	#10
"IPCCH226"	#11
"IPCCH256_16M"	#12
"IPCCH226_16M"	#13
"IPC3516C_V500"	#14
"IPC3516D_V300"	#15
"IPC3516C_32M"	#16
"IPCCH226_16M_CARD"	#17
"IPCSC329Q_128M"	#18
"IPC3516E_V300"	#19
"IPC3516E_V200"	#20
"IPCSC327DE_128M"	#21
"IPC3518E_V300"	#22
"IPC3516D_V300"	#23
"IPC3519AV100"	#24
"IPC3516D_32M"	#25
"IPCSC339G_128M"	#26
"IPC3516D_V300_DOME"	#27
"IPCSC338G_128M"	#28
"IPCSC338Q_128M"	#29
"IPCSC335X_128M"	#30
"IPCNT98528"	#31
"IPCNT98529"	#32
"IPCHI3516E_V200_HOME"	#33
"IPCSC30KQ_128M"	#34
"IPCSC335X_128M_HOME"	#35
"IPCNT98525"	#36
"IPCSC335X_16M"	#37
"IPCSC338Q_64M"	#38
"IPCNT98525_DOME"	#39
"IPCNT98529_M512M"	#40
"IPCSC30KD_64M"	#41
"IPCNT98562"		#42
"IPCNT98566"		#43
"IPCNT98528_DOME"	#44
"IPCAX620"	#45
"IPCNT98529_M512M_DOME"	#46
"IPCSC369G_128M"	#47
"IPCNT98528_THERMAL"  #48
"IPCSC379G_128M_DOME" #49
"IPCSC379G_THERMAL"   #50
"IPCNT98529_DOME"     #51
"IPCSC379G_128M"     #52
"IPCNT98539"	#53
"IPCNT98538"	#54
"IPCNT98539_E8G"	#55
)

rm -rf $image_dir_path/app*
if [ "$upgrade_prefix" = "IPCNT9856XF16M" ]; then
	mksquashfs $main_dir_path/release $image_dir_path/"app_V"$app_image_version_date"_"${APP_FILE_SUFFIX[$chip_type_id]}"_M" -comp xz -b 512K
else
	mksquashfs $main_dir_path/release $image_dir_path/"app_V"$app_image_version_date"_"${APP_FILE_SUFFIX[$chip_type_id]}"_M" -comp xz
fi

#
 
#

if  [ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98528" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98528_THERMAL" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98525_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98528_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529_M512M" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529_M512M_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98566" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98538" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98539" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98539_E8G" ]; then

	# search loader
	loader_image_path=$image_dir_path/$(ls $image_dir_path | grep loader)

	if [ ! -f $loader_image_path ]; then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no loader for generate release packet \e[0m"
		exit 1
	fi
	loader_image_version=$(basename ${loader_image_path} | gawk '{print substr($1,8,7)}')
	echo "loader_image_path=$loader_image_path" >> $genrelease_param_file
	echo "loader_image_version=$loader_image_version" >> $genrelease_param_file
	
	# search fdt
	fdt_image_path=$image_dir_path/$(ls $image_dir_path | grep fdt)
	if [ ! -f $fdt_image_path ]; then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no fdt for generate release packet \e[0m"
		exit 1
	fi
	fdt_image_version=$(basename ${fdt_image_path} | gawk '{print substr($1,5,7)}')
	echo "fdt_image_path=$fdt_image_path" >> $genrelease_param_file
	echo "fdt_image_version=$fdt_image_version" >> $genrelease_param_file

 
	if  [ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98538" ] || \
		[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98539" ] || \
		[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98539_E8G" ]; then
		aft_image_path=$image_dir_path/$(ls $image_dir_path | grep atf)
		if [ ! -f $aft_image_path ]; then
			echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no atf for generate release packet \e[0m"
			exit 1
		fi
		aft_image_version=$(basename ${aft_image_path} | gawk '{print substr($1,5,7)}')
		echo "aft_image_path=$aft_image_path" >> $genrelease_param_file
		echo "aft_image_version=$aft_image_version" >> $genrelease_param_file

		teeos_image_path=$image_dir_path/$(ls $image_dir_path | grep teeos)
		if [ ! -f $teeos_image_path ]; then
			echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no teeos for generate release packet \e[0m"
			exit 1
		fi
		teeos_image_version=$(basename ${teeos_image_path} | gawk '{print substr($1,7,7)}')
		echo "teeos_image_path=$teeos_image_path" >> $genrelease_param_file
		echo "teeos_image_version=$teeos_image_version" >> $genrelease_param_file
	fi

elif [ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98525" ]; then
 

	# search nt98525 loader
	loader_image_path=$image_dir_path/$(ls $image_dir_path | grep loader | grep -v 528)
	if [ ! -f $loader_image_path ];then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no nt98525 loader for generate release packet \e[0m"
		exit 1
	fi
	loader_image_version=$(basename ${loader_image_path} | gawk '{print substr($1,8,7)}')
	echo "loader_image_path=$loader_image_path" >> $genrelease_param_file
	echo "loader_image_version=$loader_image_version" >> $genrelease_param_file

	# search nt98528 loader
	nt98528_for_nt98525_loader_image_path=$image_dir_path/$(ls $image_dir_path | grep loader | grep -v 525)
	if [ ! -f $nt98528_for_nt98525_loader_image_path ];then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no nt98528 loader for generate release packet \e[0m"
		exit 1
	fi
	echo "nt98528_for_nt98525_loader_image_path=$nt98528_for_nt98525_loader_image_path" >> $genrelease_param_file

	# search nt98525 fdt
	fdt_image_path=$image_dir_path/$(ls $image_dir_path | grep fdt | grep -v 528)
	if [ ! -f $fdt_image_path ];then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no nt98525 fdt for generate release packet \e[0m"
		exit 1
	fi
	fdt_image_version=$(basename ${fdt_image_path} | gawk '{print substr($1,5,7)}')
	echo "fdt_image_path=$fdt_image_path" >> $genrelease_param_file
	echo "fdt_image_version=$fdt_image_version" >> $genrelease_param_file

	# search nt98528 fdt
	nt98528_for_nt98525_fdt_image_path=$image_dir_path/$(ls $image_dir_path | grep fdt | grep 528_22_use525mem)
	if [ !  -f $fdt_528 ];then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no nt98528 fdt for generate release packet \e[0m"
		exit 1
	fi
	echo "nt98528_for_nt98525_fdt_image_path=$nt98528_for_nt98525_fdt_image_path" >> $genrelease_param_file

elif [ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCAX620" ]; then

	# search spl
	spl_image_path=$image_dir_path/$(ls $image_dir_path | grep spl)
	if [ ! -f $spl_image_path ]; then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no spl for generate release packet \e[0m"
		exit 1
	fi
	spl_image_version=$(basename ${spl_image_path} | gawk '{print substr($1,5,7)}')
	echo "spl_image_path=$spl_image_path" >> $genrelease_param_file
	echo "spl_image_version=$spl_image_version" >> $genrelease_param_file

	# search dtb
	dtb_image_path=$image_dir_path/$(ls $image_dir_path | grep dtb)
	if [ ! -f $dtb_image_path ]; then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no dtb for generate release packet \e[0m"
		exit 1
	fi
	dtb_image_version=$(basename ${dtb_image_path} | gawk '{print substr($1,5,7)}')
	echo "dtb_image_path=$dtb_image_path" >> $genrelease_param_file
	echo "dtb_image_version=$dtb_image_version" >> $genrelease_param_file

fi

# search uboot
uboot_image_path=$image_dir_path/$(ls $image_dir_path | grep uboot)
if [ ! -f $uboot_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no uboot for generate release packet \e[0m"
	exit 1
fi
uboot_image_version=$(basename ${uboot_image_path} | gawk '{print substr($1,7,7)}')
echo "uboot_image_path=$uboot_image_path" >> $genrelease_param_file
echo "uboot_image_version=$uboot_image_version" >> $genrelease_param_file

# search kernel
kernel_image_path=$image_dir_path/$(ls $image_dir_path | grep kernel)
if [ ! -f $kernel_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no kernel for generate release packet \e[0m"
	exit 1
fi
kernel_image_version=$(basename ${kernel_image_path} | gawk '{print substr($1,8,7)}')
echo "kernel_image_path=$kernel_image_path" >> $genrelease_param_file
echo "kernel_image_version=$kernel_image_version" >> $genrelease_param_file

# search rootfs
rootfs_image_path=$image_dir_path/$(ls $image_dir_path | grep rootfs)
if [ ! -f $rootfs_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no rootfs for generate release packet \e[0m"
	exit 1
fi
rootfs_image_version=$(basename ${rootfs_image_path} | gawk '{print substr($1,8,7)}')
echo "rootfs_image_path=$rootfs_image_path" >> $genrelease_param_file
echo "rootfs_image_version=$rootfs_image_version" >> $genrelease_param_file

# search app
for app_image_path in $image_dir_path/app_[TV][0-9][0-9][0-9][0-9][0-9][0-9]_${APP_FILE_SUFFIX[$chip_type_id]}_[A-Z]
do
	if [ -f $app_image_path ]; then
		break;
	fi
done
if [ ! -f $app_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no app for generate release packet \e[0m"
	exit 1
fi
app_image_version=$(basename ${app_image_path} | gawk '{print substr($1,5,7)}')
echo "app_image_path=$app_image_path" >> $genrelease_param_file
echo "app_image_version=$app_image_version" >> $genrelease_param_file

 
app_support_language=`echo $app_image_path |awk -F '[_]' '{print $NF}'`
echo "app_support_language=$app_support_language" >> $genrelease_param_file

# search logo
if  [ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPC3516D_V300_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529_M512M_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98528_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCSC379G_128M_DOME" ] || \
	[ "${APP_FILE_SUFFIX[$chip_type_id]}" = "IPCNT98529_DOME" ]; then

 
	for stm32app in $image_dir_path/ptz_image/STM32-DEMO-APP-[0-9][0-9][0-9][0-9].bin
	do
		if [ -f $stm32app ]; then 
			cp -f $stm32app $image_dir_path/mcu1_V$app_image_version_date
			break;
		fi
	done

	for n32app in $image_dir_path/ptz_image/N32-DEMO-APP-[0-9][0-9][0-9][0-9].bin
	do
		if [ -f $n32app ]; then 
			cp -f $n32app $image_dir_path/mcu2_V$app_image_version_date
			break;
		fi
	done

 
	rm -rf $image_dir_path/logo_V*
	for mcu1 in $image_dir_path/mcu1_[TV][0-9][0-9][0-9][0-9][0-9][0-9]
	do
		if [ -f $mcu1 ]; then break;fi
	done
	for mcu2 in $image_dir_path/mcu2_[TV][0-9][0-9][0-9][0-9][0-9][0-9]
	do
		if [ -f $mcu2 ]; then break;fi
	done
	if [ ! -f $mcu1 ]; then
		echo "There is no mcu1";
		exit 1
	elif [ ! -f $mcu2 ]; then
		echo "There is no mcu2";
		exit 1
	fi
	logo=${mcu1/mcu1/logo}
	cat $mcu1 $mcu2 > $logo
fi
for logo_image_path in $image_dir_path/logo_[TV][0-9][0-9][0-9][0-9][0-9][0-9]
do
	if [ -f $logo_image_path ]; then
		break;
	fi
done
if [ ! -f $logo_image_path ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no logo for generate release packet \e[0m"
	exit 1
fi
logo_image_version=$(basename ${logo_image_path} | gawk '{print substr($1,6,7)}')
echo "logo_image_path=$logo_image_path" >> $genrelease_param_file
echo "logo_image_version=$logo_image_version" >> $genrelease_param_file

# search attach
if [ "$SUPPORT_IMAGES_DOUBLE_BACKUP" = "y" ]; then
	attach_image_path=$image_dir_path/$(ls $image_dir_path | grep attach)
	if [ ! -f $attach_image_path ]; then
		echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> There is no attach for generate release packet \e[0m"
		exit 1
	fi
	attach_image_version=$(basename ${attach_image_path} | cut -d '_' -f2)
	echo "support_images_double_backup=true" >> $genrelease_param_file
	echo "attach_image_path=$attach_image_path" >> $genrelease_param_file
	echo "attach_image_version=$attach_image_version" >> $genrelease_param_file
fi



######################################## start generate ########################################

echo -e "\n************************************************** start generate **************************************************\n"
./genrelease $genrelease_param_file
if [ $? -ne 0 ]; then 
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> generate failed \e[0m"
	exit 1
fi

#./sdcardupgrade $image_dir_path $chip_type_id
# if [ $? -ne 0 ]; then 
# 	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> generate failed \e[0m"
# 	exit 1
# fi

chmod 777 ./*.bin

echo -e "\n#################### generate succ, md5sum info ####################\n"
md5sum ./*.bin
echo -e "\n********************************************************************************************************************\n"

#mv ./*SDCard?.bin ./Uboot_Upgrade/
mv ./*.bin ./IPC_Firmware_Upgrade/
rm $image_dir_path/logo*
rm -rf $genrelease_param_file

exit 0
