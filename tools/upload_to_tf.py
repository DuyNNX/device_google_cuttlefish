#!/usr/bin/python

"""Upload a local build to TradeFed and run it."""

import argparse
import glob
import os
import subprocess


def upload_artifacts(args):
  dir = os.getcwd()
  try:
    os.chdir(args.image_dir)
    images = glob.glob('*.img')
    if len(images) == 0:
      raise OSError('File not found: ' + args.image_dir + '/*.img')
    subprocess.check_call(
      'tar -c -f - --lzop -S ' + ' '.join(images) +
        ' | ssh -J %s@%s %s@%s -- tar -x -f - --lzop -S' % (
          args.tf_user,
          args.tf_host,
          args.user,
          args.ip),
      shell=True)
  finally:
    os.chdir(dir)

  host_package = os.path.join(args.host_dir, 'cvd-host_package.tar.gz')
  # host_package
  subprocess.check_call(
      'ssh -J %s@%s %s@%s -- tar -x -z -f - < %s' % (
          args.tf_user,
          args.tf_host,
          args.user,
          args.ip,
          host_package),
      shell=True)


def launch_cvd(args):
  subprocess.check_call(
      'ssh -J %s@%s %s@%s -- bin/launch_cvd %s' % (
          args.tf_user,
          args.tf_host,
          args.user,
          args.ip,
          ' '.join(args.runner_args)
      ),
      shell=True)


def stop_cvd(args):
  subprocess.call(
      'ssh -J %s@%s %s@%s -- bin/stop_cvd' % (
          args.tf_user,
          args.tf_host,
          args.user,
          args.ip),
      shell=True)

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

def main():
  parser = argparse.ArgumentParser(
      description='Upload a local build to TradeFed and run it')
  parser.add_argument(
      '-host_dir',
      type=str,
      default=os.environ.get('ANDROID_SOONG_HOST_OUT', '.'),
      help='path to soong host out directory')
  parser.add_argument(
      '-image_dir',
      type=str,
      default=os.environ.get('ANDROID_PRODUCT_OUT', '.'),
      help='path to the img files')
  parser.add_argument(
      '-tf_user', type=str, default='android-test-admin',
      help='user to update on the tf host')
  parser.add_argument(
      '-user', type=str, default='vsoc-01',
      help='user to update on the instance')
  parser.add_argument(
      '-launch', default=False,
      action='store_true',
      help='launch the device')
  parser.add_argument('runner_args', nargs='*', help='launch_cvd arguments')
  args = parser.parse_args()

  for tf_host in tf_hosts:
    list = get_ip_list(tf_host)
    args.tf_host = tf_host
    for ip in list:
      args.ip = ip
      stop_cvd(args)
      upload_artifacts(args)
      if args.launch:
        launch_cvd(args)

if __name__ == '__main__':
  main()
