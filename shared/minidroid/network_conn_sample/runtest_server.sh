source ~/main/build/envsetup.sh
cvd reset -y
lunch aosp_cf_x86_64_minidroid-userdebug
m
launch_cvd --base_instance_num=1 -daemon 
sleep 60 
adb devices
adb -s 0.0.0.0:6520 root 
sleep 10
adb -s 0.0.0.0:6520 shell ifconfig eth1 192.168.98.2 
adb -s 0.0.0.0:6520 shell ifconfig 
adb -s 0.0.0.0:6520 shell server_sdv && sleep 30
