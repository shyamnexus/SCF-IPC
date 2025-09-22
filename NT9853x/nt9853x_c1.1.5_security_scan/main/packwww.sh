#!/bin/bash
#
 filepath=`find -name "www-V*"`
webfilename=$(basename ${filepath} | gawk '{print substr($1,1)}')
wwwversionpath="www/version"
wwwversion=$(unzip -p "$filepath" "$wwwversionpath" | grep -oP -m 1 '(?<=version = ").*?(?=")')
if [[ "$wwwversion" =~ ^[C]?([0-9]\.){3}[0-9]+-[0-9]{6}$ ]]; then
date=$(basename ${wwwversion#*-} | gawk '{print substr($1,1,6)}')
NewIEVersion="V"${wwwversion}
else
date=$(basename ${webfilename#*_} | gawk '{print substr($1,3,6)}')
IEVersionTmp=${webfilename%%_[0-9]*}"-"$date
NewIEVersion=$(basename ${IEVersionTmp} | gawk '{print substr($1,5)}')
fi
IEVersion=`grep IEVersion= release/config | awk -F "[=;]" '{print $2}'`
Upgradefixname="www_V"$date

sed -i 's|IEVersion='$IEVersion'|IEVersion='$NewIEVersion'|g' release/config

if [ "$4" = "true" ]; then
rm -rf release/plugs
unzip -q $webfilename -d release/plugs > /dev/null
chmod -R 755 release/plugs
sleep 1
pushd release/plugs/www/img/LOGO; \
	ls | grep "LOG" | grep -v "c$1.png" | xargs rm -f; \
	ls | grep "BACK" | grep -v "c$1.jpg" | xargs rm -f; \
popd;

pushd release/plugs/www/img/LOGO/VideoBackPic; \
	ls | grep "c" | grep -v "c$1.png" | xargs rm -f; \
popd;

echo $NewIEVersion > release/plugs/version

exe_file=`ls release/plugs/www/*.exe`
mv $exe_file $exe_file.gz
gzip -d $exe_file.gz
mv release/plugs/www/*.exe sw_package/

rm -f sw_package/Burning_Image/$Upgradefixname
mksquashfs release/plugs/www sw_package/Burning_Image/$Upgradefixname -comp xz

echo "webfilename:"$webfilename
echo "Upgradefixname:"$Upgradefixname
echo "IEVersion="$NewIEVersion

else
rm -rf www
unzip $webfilename > /dev/null
chmod -R 755 www

sleep 1

if [ "$RSIPC_PRODUCT_CATEGORY" = "GP" ]; then
	rm -f www/js/RUS.*
fi

pushd www/img/LOGO; \
	ls | grep "LOG" | grep -v "c$1\." | xargs rm; \
popd;

pushd www/img/LOGO/VideoBackPic; \
	ls | grep "c" | grep -v "c$1\." | xargs rm; \
popd;

echo $NewIEVersion > www/version

if [ "$3" = "37" ]; then
rm -f www/SurveillancePluginV2.exe
chmod -R 755 335_file
cp -r 335_file/  www/
fi
rm -f sw_package/Burning_Image/www_V*
mksquashfs www sw_package/Burning_Image/$Upgradefixname -comp xz
rm -rf www

echo "webfilename:"$webfilename
echo "Upgradefixname:"$Upgradefixname
echo "IEVersion="$NewIEVersion

if [ "$2" = "true" ]; then
cp release/config ../../component/common/others/config

for i in `ls ../../component/images | grep "RS_IPC"`
do
pushd ../../component/images; \
	rm -rf $i/www_V*; \
popd;
	cp sw_package/Burning_Image/www_V* ../../component/images/$i
done
fi
fi
