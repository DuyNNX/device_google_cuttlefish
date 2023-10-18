source ~/main/build/envsetup.sh
lunch aosp_cf_x86_64_minidroid-userdebug
m
launch_cvd --base_instance_num=2 -daemon 
sleep 60 
adb devices
adb -s 0.0.0.0:6521 root 
sleep 10
adb -s 0.0.0.0:6521 shell ifconfig eth1 192.168.98.3 
adb -s 0.0.0.0:6521 shell ifconfig 
adb -s 0.0.0.0:6520 shell client_sdv 192.168.98.2
