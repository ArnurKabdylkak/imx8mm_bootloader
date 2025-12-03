#!/bin/sh

rm screenlog.0
# Клонируем исходные коды Arm Trusted Firmware, U-Boot и imx-mkimage от NXP
git clone https://github.com/nxp-imx/imx-atf.git
git clone https://github.com/nxp-imx/uboot-imx.git
git clone https://github.com/nxp-imx/imx-mkimage.git

git -C imx-atf checkout lf_v2.6
git -C uboot-imx checkout lf_v2022.04

# Удаляем старый образ flash.bin, если он существует
rm -f ./flash.bin
# cp new_drivers/clk-imx8mm.c uboot-imx/drivers/clk/imx/clk-imx8mm.c || exit 1
# --------------------------
# Сборка Arm Trusted Firmware (ATF)
# --------------------------
cd imx-atf
make CROSS_COMPILE=aarch64-linux-gnu- PLAT=imx8mm -j8
cd ..


# --------------------------
# Подготовка исходников U-Boot
# --------------------------

# Копируем файл дерева устройств (DTS) для нашей платы в U-Boot
#cp src/tsk8mm1.dts uboot-imx/arch/arm/dts/tsk8mm1.dts || exit 1

# Копируем конфигурационный файл дефолтной сборки U-Boot
cp src/imx8mm_tsk8mm1_defconfig uboot-imx/configs/imx8mm_tsk8mm1_defconfig || exit 1

 # if ! grep -q "tsk8mm1.dtb" uboot-imx/arch/arm/dts/Makefile; then
 #     sed -i '/imx8mm-ddr4-evk.dtb/a \  tsk8mm1.dtb \\' uboot-imx/arch/arm/dts/Makefile
  #fi



# --------------------------
# Сборка U-Boot
# --------------------------
cd uboot-imx
make clean
make imx8mm_tsk8mm1_defconfig
make CROSS_COMPILE=aarch64-linux-gnu- -j8
cd ..

# --------------------------
# Подготовка файлов для imx-mkimage
# --------------------------

# Копируем собранный бинарник ATF (bl31.bin) для интеграции с U-Boot
cp imx-atf/build/imx8mm/release/bl31.bin ./imx-mkimage/iMX8M/

# Копируем обрезанный U-Boot бинарник (без DTB)
cp uboot-imx/u-boot-nodtb.bin ./imx-mkimage/iMX8M/

# Копируем SPL (второй этап загрузчика)
cp uboot-imx/spl/u-boot-spl.bin ./imx-mkimage/iMX8M/

# Копируем утилиту mkimage из собранного U-Boot
cp uboot-imx/tools/mkimage ./imx-mkimage/iMX8M/mkimage_uboot

# Копируем DTB-файл нашей платформы
cp uboot-imx/arch/arm/dts/imx8mm-ddr4-evk.dtb ./imx-mkimage/iMX8M/
# Для старой версии imx-mkimage нужно переименовать DTB в evkddr4.dtb
cp uboot-imx/arch/arm/dts/imx8mm-ddr4-evk.dtb ./imx-mkimage/iMX8M/evkddr4.dtb

# Копируем DDR прошивки в папку для упаковки
cp ddr_fw/*.bin ./imx-mkimage/iMX8M/

# ---------------------------------------
# Сборка итогового flash.bin через imx-mkimage
# ---------------------------------------
cd imx-mkimage

# Команда ниже собирает загрузочный образ flash.bin для SoC i.MX8MM.
# Для старой версии u-boot (2019.04) используем упрощенную команду
# - SOC=iMX8MM          : целевой процессор
# - параметр dtbs= не поддерживается, используется evkddr4.dtb по умолчанию
make -j8 SOC=iMX8MM flash_ddr4_evk
cd ..

# Копируем итоговый flash.bin в корень проекта
cp imx-mkimage/iMX8M/flash.bin ./flash.bin
