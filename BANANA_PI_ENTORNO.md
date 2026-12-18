## Inventario de la Banana Pi (2026-12-01)

```text

--- Placa, SoC y CPU ---
model:
spacemit k1-x deb1 board

compatible:
spacemit,k1-x

Linux 6.6.63 riscv64
Architecture:        riscv64
Byte Order:          Little Endian
CPU(s):              8
On-line CPU(s) list: 0-7
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
Model name:          Spacemit(R) X60
Thread(s) per core:  0
Core(s) per socket:  0
Socket(s):           0
Model name:          spacemit,x60
CPU family:          0x8000000058000001
Model:               0x1000000049772200
Thread(s) per core:  1
Core(s) per socket:  1
Socket(s):           1
CPU(s) scaling MHz:  100%
CPU max MHz:         1600.0000
CPU min MHz:         614.4000
L1d cache:           256 KiB (8 instances)
L1i cache:           256 KiB (8 instances)
L2 cache:            1 MiB (2 instances)
processor       : 0
hart            : 0
model name      : Spacemit(R) X60
isa             : rv64imafdcv_zicbom_zicboz_zicntr_zicond_zicsr_zifencei_zihintpause_zihpm_zfh_zfhmin_zca_zcd_zba_zbb_zbc_zbs_zkt_zve32f_zve32x_zve64d_zve64f_zve64x_zvfh_zvfhmin_zvkt_sscofpmf_sstc_svinval_svnapot_svpbmt_ime
mmu             : sv39
uarch           : spacemit,x60
mvendorid       : 0x710
marchid         : 0x8000000058000001
mimpid          : 0x1000000049772200

--- Sistema, RAM y almacenamiento ---
PRETTY_NAME="Bianbu 3.0.1"
NAME="Bianbu"
VERSION_ID="3.0.1"
VERSION="3.0.1 (Plucky Puffin)"
VERSION_CODENAME=plucky
ID=bianbu
ID_LIKE=debian
HOME_URL="https://bianbu.spacemit.com"
SUPPORT_URL="https://bianbu.spacemit.com"
BUG_REPORT_URL="https://ticket.spacemit.com"
PRIVACY_POLICY_URL="https://www.spacemit.com/privacy-policy"
UBUNTU_CODENAME=plucky
LOGO=bianbu-logo
64
glibc 2.41
               total        used        free      shared  buff/cache   available
Mem:            15Gi       453Mi       4.5Gi       1.1Mi        10Gi        15Gi
Swap:             0B          0B          0B
NAME         TYPE   SIZE TRAN MODEL FSTYPE MOUNTPOINT
mmcblk2      disk 116.5G mmc
|-mmcblk2p1  part   256K mmc
|-mmcblk2p2  part    64K mmc
|-mmcblk2p3  part     1M mmc
|-mmcblk2p4  part     2M mmc
|-mmcblk2p5  part   256M mmc        ext4   /boot
`-mmcblk2p6  part 116.2G mmc        ext4   /
mmcblk2boot0 disk     4M mmc
mmcblk2boot1 disk     4M mmc
Filesystem                                          Size  Used Avail Use% Mounted on
/dev/mmcblk2p6                                      109G  2.8G  101G   3% /
fileserver.laboratorios.ac.uma.es:/users/acastilla  1.3T  1.1T  146G  89% /users/acastilla

--- Frecuencia y temperatura ---
/sys/devices/system/cpu/cpufreq/policy0/scaling_governor = performance
/sys/devices/system/cpu/cpufreq/policy0/cpuinfo_max_freq = 1600000
/sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq = 1600000
/sys/class/thermal/thermal_zone0/type = top_thermal
/sys/class/thermal/thermal_zone1/type = gpu_thermal
/sys/class/thermal/thermal_zone2/type = cluster0_thermal
/sys/class/thermal/thermal_zone3/type = cluster1_thermal
/sys/class/thermal/thermal_zone0/temp = 26000
/sys/class/thermal/thermal_zone1/temp = 27000
/sys/class/thermal/thermal_zone2/temp = 26000
/sys/class/thermal/thermal_zone3/temp = 27000

--- Periféricos ---
/dev/i2c-0
/dev/i2c-2
/dev/i2c-8
/dev/i2c-9
/dev/gpiochip0
/dev/gpiochip1

--- Compilación y perfilado ---
c++ (Bianbu 14.2.0-19ubuntu2bb3) 14.2.0
cmake version 3.31.6
GNU Make 4.4.1
ninja: no encontrado
perf version 6.14.0
perf_event_paranoid = -1

build/CMakeCache.txt
BUILD_CHRONO_SIM:BOOL=ON
CHRONO_DATA_PATH:PATH=/users/acastilla/chrono/build/data
CHRONO_VEHICLE_DATA_PATH:PATH=/users/acastilla/chrono/build/data/vehicle
CMAKE_BUILD_TYPE:STRING=RelWithDebInfo
CMAKE_CXX_COMPILER:FILEPATH=/usr/bin/c++
Chrono_DIR:UNINITIALIZED=/users/acastilla/chrono/build/cmake
PROFILE_FRAME_POINTERS:BOOL=ON

build-banana/CMakeCache.txt
BUILD_CHRONO_SIM:BOOL=ON
CMAKE_BUILD_TYPE:STRING=Release
CMAKE_CXX_COMPILER:FILEPATH=/usr/bin/c++
Chrono_DIR:PATH=Chrono_DIR-NOTFOUND
PROFILE_FRAME_POINTERS:BOOL=OFF