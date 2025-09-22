CHIP=NT98539

case $CHIP in
    SC339G_128M | SC338G_128M | SC338Q_64M | SC30KQ_128M | SC30KD_64M)
	    CROSS_COMPILE=arm-linux-gnueabihf-9.1.0;;
    SC369G_128M)
	    CROSS_COMPILE=aarch64-linux-gnu-sigmastar-10.2.1;;
    SC327DE_128M)
	    CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf;;
    SC335X_128M | SC335X_16M)
	    CROSS_COMPILE=arm-buildroot-linux-uclibcgnueabihf-uclibc1.0.31;;
    NT98528 | NT98529 | NT98525 | NT98525_DOME | NT98528_DOME | NT98528_THERMAL | NT98529_M512M | NT98529_M512M_DOME| NT98529_DSENSOR | NT98529_DOME)
	    CROSS_COMPILE=arm-ca9-linux-gnueabihf;;
    AX620)
	    CROSS_COMPILE=arm-linux-gnueabihf-7.5.0;;
    NT98566 | NT98566_F16M)
	    CROSS_COMPILE=arm-ca9-linux-uclibcgnueabihf-8.4.0;;
    SC379G_128M_DOME | SC379G_THERMAL)
	    CROSS_COMPILE=arm-linux-gnueabihf-sigmastar-11.1.0;;
    NT98539)
	    CROSS_COMPILE=aarch64-ca53-linux-gnu-10.4.0;;
    *)
	    echo "CHIP = $CHIP not match";;
esac

CXX=$CROSS_COMPILE-g++
STRIP=$CROSS_COMPILE-strip

$CXX serialRedirect.cpp -o serialRedirect -O2
$STRIP serialRedirect
