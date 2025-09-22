#!/bin/bash
MODEL_BUILD_LIST=("lunch rtos cfg_TEST_REALCHIP gcc-linaro-6.4.1-2018.05-x86_64_arm-eabi"
			"lunch rtos cfg_TEST_RTOS_RUN_CORE2 gcc-linaro-6.4.1-2018.05-x86_64_arm-eabi")

function make_98336_aarch32(){
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
  sed -i 's/^#define AARCH64_MODE[ \t].*/#define AARCH64_MODE                    DISABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB" -j66
  make release "MODEL=EMU_EVB" -j66
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output \;
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
}

function make_98336_aarch64(){
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
  sed -i 's/^#define AARCH64_MODE[ \t].*/#define AARCH64_MODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make release "MODEL=EMU_EVB" -j66
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output \;
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
}

function make_nvt_loader_direct_rtos_aarch64(){
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
  sed -i 's/^#define AARCH64_MODE[ \t].*/#define AARCH64_MODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  sed -i 's/^#define RUN_UITRON_FW[ \t].*/#define RUN_UITRON_FW                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  #sed -i 's/^#define UBOOT_CORE2[ \t].*/#define UBOOT_CORE2                     DISABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make release "MODEL=EMU_EVB" -j66
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output \;
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
}

function make_NT98528_loader_only(){
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     STAND_ALONE_LOADER_528/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make clean "MODEL=EMU_EVB_528"
  make release "MODEL=EMU_EVB_528"
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output \;
  #cp ../Project/Model/Loader528_Data/Release/LD98528A.bin ../output
}

function make_NT9852x_combo_loader(){
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     COMBINATION_52x/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make release "MODEL=EMU_EVB" "BIN_NAME=LDCOMBOA" "52x_528_COMBO=ON"
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output/LD9852XA.bin \;
  #cp ../Project/Model/Loader525_Data/Release/LDCOMBOA.bin ../output/LD98525A.bin
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     COMBINATION_528/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean
  make release "MODEL=EMU_EVB_528" "BIN_NAME=LDCOMBOA"
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output/LD98528A.bin \;
  #cp ../Project/Model/Loader528_Data/Release/LDCOMBOA.bin ../output/LD98528A.bin
  cat ../output/LD9852XA.bin ../output/LD98528A.bin > ../output/LDCOMBOA.bin
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     STAND_ALONE_LOADER_52x/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
}

function make_NT98525_eth_write_loader(){
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     STAND_ALONE_LOADER_52x/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make clean "MODEL=EMU_EVB_528"
  make release "MODEL=EMU_EVB"
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name loader.bin -exec cp {} ../output \;
  #cp ../Project/Model/Loader525_Data/Release/LD98525A.bin ../output
}

function make_NT98528_eth_write_loader(){
  sed -i 's/^#define LOADER_TYPE[ \t].*/#define LOADER_TYPE                     STAND_ALONE_LOADER_528/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make clean "MODEL=EMU_EVB_528"
  make release "MODEL=EMU_EVB_528"
  if [ -d "../output" ]; then
    rm -rf ../output
    mkdir -p ../output
  else
    mkdir -p ../output
  fi
  find ../Project/Model/ -name loader.bin -exec cp {} ../output/loader.bin \;
}

function make_98336_aarch64_scan(){
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
  sed -i 's/^#define AARCH64_MODE[ \t].*/#define AARCH64_MODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  make clean "MODEL=EMU_EVB"
  make release "MODEL=EMU_EVB" "USE_LZMA_ON=OFF" "ROM_PUBLIC_API=OFF"
  if [ -d "../output" ]; then
	rm -rf ../output
	mkdir -p ../output
  else
	mkdir -p ../output
  fi
  find ../Project/Model/ -name LD*.bin -exec cp {} ../output \;
  cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
  rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak.h
}

echo -e "Please select NMAKE environment:"
echo -e "1. make AArc32 loader(both available @linux & freeRTOS)"
echo -e "2. make AArc64 loader(both available @linux & freeRTOS)"
echo -e "-----------------------------------------------------------------------"
echo -e "3. make AArc64 (ATF) loader"
echo -e "-----------------------------------------------------------------------"
echo -e "7. Force JTAG ON + make AArc32 loader(for debug usage only)"
echo -e "8. Force JTAG ON + make AArc64 loader(for debug usage only)"
echo -e "-----------------------------------------------------------------------"
echo -e "a. make NAND-BCH(simulate flash programmer) - 2048 AArc32 loader"
echo -e "b. make NAND-BCH(simulate flash programmer) - 4096 AArc32 loader"
echo -e "======================================================================="
echo -e "e. make AArc64 loader(bypass u-boot:Loader -> ATF -> rtos)"
echo -e "-----------------------------------------------------------------------"
echo -e "x. make NT98560 Secure API test enable code"
echo -e "======================================================================="
echo -e "y. make NAND-BCH(simulate flash programmer+blk 0 uncorrected ECC)-2048"
echo -e "z. make NAND-BCH(simulate flash programmer+blk 0 uncorrected ECC)-4096"
echo -e "======================================================================="

read NMAKE_ENV
case ${NMAKE_ENV} in
  "1")
    make_98336_aarch32;
    ;;
  "2")
    make_98336_aarch64;
    ;;
  "3")
	sed -i 's/^#define SDRAM_Start_FW[ \t].*/#define SDRAM_Start_FW              0x08000000/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    make_98336_aarch64;
    ;;
  "4")
    make_NT98525_eth_write_loader;
    ;;
  "5")
    make_NT98528_eth_write_loader;
    ;;
  "6")
    sed -i 's/^#define SDRAM_Start_FW[ \t].*/#define SDRAM_Start_FW              0x08000000/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    make_NT9852x_combo_loader;
    sed -i 's/^#define SDRAM_Start_FW[ \t].*/#define SDRAM_Start_FW              0x02000000/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    ;;
  "7")
    sed -i 's/^#define FORCE_JTAG_ENABLE[ \t].*/#define FORCE_JTAG_ENABLE       (1)/g'  ../Lib/Lib_src/Reset/configDDR.c
	make_98336_aarch32;
	sed -i 's/^#define FORCE_JTAG_ENABLE[ \t].*/#define FORCE_JTAG_ENABLE       (0)/g'  ../Lib/Lib_src/Reset/configDDR.c
    ;;
  "8")
    sed -i 's/^#define FORCE_JTAG_ENABLE[ \t].*/#define FORCE_JTAG_ENABLE       (1)/g'  ../Lib/Lib_src/Reset/configDDR.c
	make_98336_aarch64;
	sed -i 's/^#define FORCE_JTAG_ENABLE[ \t].*/#define FORCE_JTAG_ENABLE       (0)/g'  ../Lib/Lib_src/Reset/configDDR.c
    ;;
  "9")
	cp ../Lib/Lib_src/Reset/normal/reset.S ../Lib/Lib_src/Reset/normal/reset_bak.S
    sed -i 's/^#define DRAM_TEST_METHOD[ \t].*/#define DRAM_TEST_METHOD       (TEST_METHOD_SCAN)/g'  ../Lib/Lib_src/Reset/normal/configDDR.h
	sed -i 's/^#define MACRO_LOADER_SIZE[ \t].*/#define MACRO_LOADER_SIZE    0x00015000/g'  ../Lib/Lib_src/Reset/normal/reset.S
    sed -i 's/^#define DDR_SCAN_REDUCE_CODE[ \t].*/#define DDR_SCAN_REDUCE_CODE              ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    sed -i 's/^#define DDR_SCAN[ \t].*/#define DDR_SCAN       1/g'  ../Lib/Lib_src/Remap/LZ538/doremapLZ538.S
	make_98336_aarch64_scan;
	sed -i 's/^#define DRAM_TEST_METHOD[ \t].*/#define DRAM_TEST_METHOD       (TEST_METHO_NONE)/g'  ../Lib/Lib_src/Reset/normal/configDDR.h
    sed -i 's/^#define DDR_SCAN_REDUCE_CODE[ \t].*/#define DDR_SCAN_REDUCE_CODE              DISABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    sed -i 's/^#define DDR_SCAN[ \t].*/#define DDR_SCAN       0/g'  ../Lib/Lib_src/Remap/LZ538/doremapLZ538.S
	cp ../Lib/Lib_src/Reset/normal/reset_bak.S ../Lib/Lib_src/Reset/normal/reset.S
	./../Tools/Bin/bin2byte_linux  ../output/LD98538A.bin ddr_scan 4 1 _RANGESCAN_LPDDR4_> ../output/lpddr4_scan_uboot.txt
    ;;
  "a")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98538A.bin --output ../outputsim/BCHLD538.bin --page-size 2048 --spare-align 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    ;;
  "b")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98538A.bin --output ../outputsim/BCHLD538.bin --page-size 4096 --spare-align 1
	./../Tools/Bin/bch_8bit  --input ../output/LD98538A.bin --output ../outputsim/BCHLD538GDSim.bin --page-size 4096 --spare-align 1 --debug-GDSim 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
    cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
	cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
	cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    ;;
  "c")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98538A.bin --output ../outputsim/BCHLD538.bin --page-size 2048 --spare-align 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
	./../Tools/Bin/bin2byte_linux ../outputsim/BCHLD538.bin ../outputsim/BCHER538.bin 10 0 2048 65535
    ;;
  "d")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98530A.bin --output ../outputsim/BCHLD530.bin --page-size 4096 --spare-align 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
    cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
	cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
	cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
	./../Tools/Bin/bin2byte_linux ../outputsim/BCHLD530.bin ../outputsim/BCHER530.bin 10 0 4096 65535
    ;;
  
  "e")
    make_nvt_loader_direct_rtos_aarch64;
    ;;

  "y")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98530A.bin --output ../outputsim/BCHLD530.bin --page-size 2048 --spare-align 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE_2ND[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE_2ND                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^#define NAND_BCH_SIM_SKIP_ERROR_RETURN[ \t].*/#define NAND_BCH_SIM_SKIP_ERROR_RETURN        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
	sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    ;;
  "z")
    if [ -d "../outputsim" ]; then
		rm -rf ../outputsim
		mkdir -p ../outputsim
	else
		mkdir -p ../outputsim
	fi
	make_98336_aarch32;
	./../Tools/Bin/bch_8bit  --input ../output/LD98530A.bin --output ../outputsim/BCHLD530.bin --page-size 4096 --spare-align 1
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
    cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
	cp ../Project/Model/ModelConfig_EMU_EVB.txt	 ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE                    ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define UPDATE_SIM_BURN_IMG_CODE_2ND[ \t].*/#define UPDATE_SIM_BURN_IMG_CODE_2ND        ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	sed -i 's/^#define NAND_BCH_SIM_PROGRAMMING[ \t].*/#define NAND_BCH_SIM_PROGRAMMING        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    sed -i 's/^#define NAND_BCH_SIM_SKIP_ERROR_RETURN[ \t].*/#define NAND_BCH_SIM_SKIP_ERROR_RETURN        ENABLE/g'  ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
	sed -i 's/^STORAGEINT[ \t].*/STORAGEINT = NandEccBCH/g'  ../Project/Model/ModelConfig_EMU_EVB.txt
    make_98336_aarch32;
	cp ../Project/Model/ModelConfig_EMU_EVB_bak.txt	 ../Project/Model/ModelConfig_EMU_EVB.txt
	cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	cp ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH.c
    rm ../Project/Model/ModelConfig_EMU_EVB_bak.txt
	rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
	rm ../Lib/Lib_src/StorageInt/NandEccBCH/nand_BCH_bak2.c
    ;;
  "x")
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
    sed -i 's/^#define CRYPTO_ENGINE_SAMPLE[ \t].*/#define CRYPTO_ENGINE_SAMPLE            ENABLE/g'  ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
    make_98336_aarch64;
    cp ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h ../LibExt/LIBExt_src/Ctrl_Flow/bl_func.h
	  rm ../LibExt/LIBExt_src/Ctrl_Flow/bl_func_bak2.h
    ;;
  *)
    echo -e "exit"
    ;;
esac



