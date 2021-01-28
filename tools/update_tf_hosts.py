#!/usr/bin/python

"""Update a TradeFed arm64 rock pi with a new host image"""

import argparse
import glob
import os
import pwd
import grp
import sys
import subprocess

tf_hosts = [
    "at3-dd5.atc.google.com",
    "at1-ca4.atc.google.com",
    "at1-ca5.atc.google.com",
    "at4-ar4.atc.google.com",
    "at2-cb3.atc.google.com"
]

def get_ip_list(host):
    interface = subprocess.check_output(
      "ssh %s@%s -- ifconfig | grep enx | sed 's/\\(enx[^:]*\\):.*/\\1/'" % (
        "android-test-admin",
        host),
      shell=True).strip()
    list = subprocess.check_output(
      "ssh %s@%s -- sudo arp-scan --interface=%s --localnet | grep ..:..:..:..:..:.. | grep -v '.1\s' | sed 's/\s.*//'" % (
        "android-test-admin",
        host,
        interface),
      shell=True)
    return list.split()

def check_deps():
    deps = [
        "xinetd",
        "tftpd",
        "tftp"
    ]
    error = 0
    for dep in deps:
      try:
        subprocess.check_output("dpkg -l | grep -i ' %s '" % (dep), shell=True)
      except subprocess.CalledProcessError:
        print("error: %s not installed, please install %s..." % (dep, dep))
        error = 1
    return error

def tftp_setup():
    f = open("/etc/xinetd.d/tftp", "w")
    f.write("""service tftp
{
protocol        = udp
port            = 69
socket_type     = dgram
wait            = yes
user            = nobody
server          = /usr/sbin/in.tftpd
server_args     = /tmp/tftpboot
disable         = no
}""")
    f.close()

    path = os.path.join("/tmp", "tftpboot")
    if not os.path.exists(path):
        os.mkdir(path, 0o777)

    uid = pwd.getpwnam("nobody").pw_uid
    gid = grp.getgrnam("nobody").gr_gid
    os.chown(path, uid, gid)

    subprocess.check_call('sudo service xinetd restart', shell=True)
    subprocess.check_call('sudo /etc/init.d/xinetd restart', shell=True)

def update_image(args):
    subprocess.check_call(
        'dd if=%s skip=4064 bs=1K count=32 of=/tmp/tftpboot/img-env' % (
            args.image),
        shell=True)
    subprocess.check_call(
        'dd if=%s skip=32 bs=1K count=4032 | gzip -9 | dd of=/tmp/tftpboot/img-loader1.gz' % (
            args.image),
        shell=True)
    subprocess.check_call('dd if=%s skip=8 bs=1M count=4 | gzip -9 | dd of=/tmp/tftpboot/img-loader2.gz' % (
            args.image),
        shell=True)
    subprocess.check_call('dd if=%s skip=16 bs=1M | gzip -9 | dd of=/tmp/tftpboot/img-rootfs.gz bs=1M' % (
            args.image),
        shell=True)
    host_ip = subprocess.check_output("hostname -I | awk '{print $1}'", shell=True)
    subprocess.check_call("""./make_manifest.sh --tftp=%s --tftpdir=/tmp/tftpboot
      --env=/tmp/tftpboot/img-env --loader1=/tmp/tftpboot/img-loader1.gz
      --loader2=/tmp/tftpboot/img-loader2.gz --rootfs=/tmp/tftpboot/img-rootfs.gz""" % (
        host_ip),
      shell=True)
    subprocess.check_call('chmod -R 777 /tmp/tftpboot', shell=True)
    subprocess.check_call('chown -R nobody /tmp/tftpboot', shell=True)

def main():
  if os.geteuid() != 0:
    print("We're not root, escalating...")
    subprocess.call(['sudo', 'python3'] + sys.argv)
    sys.exit()

  parser = argparse.ArgumentParser(
      description='Update a TradeFed arm64 rock pi with a new host image')
  parser.add_argument(
      '-image',
      type=str,
      help='image file (uncompressed)')
  parser.add_argument(
      '-tf_user', type=str, default='android-test-admin',
      help='user to update on the tf host')
  parser.add_argument(
      '-user', type=str, default='vsoc-01',
      help='user to update on the instance')
  args = parser.parse_args()

  if check_deps() > 0:
      return
  tftp_setup()

  for tf_host in tf_hosts:
    list = get_ip_list(tf_host)
    args.tf_host = tf_host
    for ip in list:
      args.ip = ip
      update_image(args)

if __name__ == '__main__':
  main()
