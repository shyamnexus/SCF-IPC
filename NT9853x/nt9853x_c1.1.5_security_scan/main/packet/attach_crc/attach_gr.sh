 
 
main_dir_path=$1
 
image_dir_path=$2
 
build_time=$3
#############################################################################################

if [ ! -d "$main_dir_path/release" ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> $main_dir_path/release non-existent \e[0m"
	exit 1
elif [ ! -d "$main_dir_path/attach_release" ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> $main_dir_path/attach_release non-existent \e[0m"
	exit 1
elif [ ! -d "$image_dir_path" ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> $image_dir_path non-existent \e[0m"
	exit 1
elif [ -z "$build_time" ]; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> BuildTime is empty \e[0m"
	exit 1
fi

attach_info_path=./attach_info.json
attach_image_crc_path=./attach_image_crc

 
rm -rf $main_dir_path/attach_release/attach_info.json

 
./attach_crc $build_time $main_dir_path/attach_release $attach_info_path $attach_image_crc_path
Result=$?
if [ "$Result" != 0 ] ; then
	echo -e "\e[1;31m Error: {$(basename "$0")}<$LINENO> attach_crc failed, return $Result \e[0m"
	exit 1
fi

 
cp -rf $attach_info_path $main_dir_path/release
cp -rf $attach_info_path $main_dir_path/attach_release

 
mksquashfs $main_dir_path/attach_release $image_dir_path/attach_V"`cat ./attach_image_crc`" -comp xz

 
rm -rf $attach_info_path
rm -rf $attach_image_crc_path
