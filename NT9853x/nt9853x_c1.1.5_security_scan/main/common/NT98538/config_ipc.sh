#!/bin/sh
/mnt/cmd-executor &
sleep 1

/mnt/readproducttype
sensortype=$?
echo "ssensortype = $sensortype"

if [ "$sensortype" = "45" ]; then
	echo "insmod /mnt/sensor_configs/sc500ai/nvt_sen_sc500ai.ko"
	insmod /mnt/sensor_configs/sc500ai/nvt_sen_sc500ai.ko sen_cfg_path=/mnt/sensor_configs/sc500ai/sen_sc500ai_538.cfg
elif [ "$sensortype" = "48" ]; then
	echo "insmod /mnt/sensor_configs/sc200ai/nvt_sen_sc200ai.ko"
    insmod /mnt/sensor_configs/sc200ai/nvt_sen_sc200ai.ko sen_cfg_path=/mnt/sensor_configs/sc200ai/sen_sc200ai_538.cfg
fi

cp /mnt/sensor_configs/libsns_nt9853x.so /mnt/sensorlib/libsensor.so

mkdir -p /root/.ssh
mkdir -p /etc/ssh
chmod 0700 /root/.ssh
chmod 0700 /root
chown -R root:root /root
cp /mnt/authorized_keys /root/.ssh/authorized_keys
chmod 0600 /root/.ssh/authorized_keys

chown -R root:root /root
mkdir -p /var/run/sshd/empty
echo "sshd:x:109:65534::/var/run/sshd:/usr/sbin/nologin" >> /etc/passwd
rm /root/passwd*