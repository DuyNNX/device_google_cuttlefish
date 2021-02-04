#!/usr/bin/python3

r"""run commands remotely via ssh to GCE.


gce_ssh.py [options for gce_ssh.py] -- \
   [options for ssh on the GCE instance: e.g. commands]

E.g. gce_ssh.py --zone=myzone -- ./bin/launch_cvd
"""

import argparse
import os
import subprocess
import sys

import gce_libs


def get_default_name():
  """return default instance name to skip -instance."""
  return gce_libs.get_default_name()


def get_default_host_dir():
  soong_host_out = os.environ.get('ANDROID_SOONG_HOST_OUT')
  if soong_host_out:
    return soong_host_out
  host_out = os.environ.get('ANDROID_HOST_OUT')
  if host_out:
    return host_out
  return '.'


def get_default_image_dir():
  return os.environ.get('ANDROID_PRODUCT_OUT', '.')


def get_default_user():
  return gce_libs.get_default_user()


def gcloud_ssh(*, user, instance, zone=''):
  if not user or not instance:
    print('user and instance must be specified', file=sys.stderr)
    sys.exit(2)
  command = 'gcloud compute ssh %s@%s ' % (user, instance)
  if zone:
    command += '--zone=%s ' % zone
  return command


def run_via_gcloud_ssh(*, user, instance, zone='', gcloud_ssh_args):
  gcloud_ssh_cmd = gcloud_ssh(user=user, instance=instance, zone=zone)
  if gcloud_ssh_args:
    gcloud_ssh_cmd = gcloud_ssh_cmd + ' -- ' + ' '.join(gcloud_ssh_args)
  subprocess.check_call(gcloud_ssh_cmd, stderr=subprocess.STDOUT,
                        shell=True)


def gce_ssh_parse(argv):
  """parse argument."""
  parser = argparse.ArgumentParser(
      description='launch, stop, ssh remotely on GCE')
  parser.add_argument(
      '-instance', type=str,
      default=gce_libs.get_default_name(),
      help='instance to update')
  parser.add_argument(
      '-zone', type=str, default=None,
      help='zone containing the instance')
  parser.add_argument(
      '-user', type=str, default=get_default_user(),
      help='user to update on the instance')
  parser.add_argument('runner_args', nargs='*', help='launch_cvd/ssh arguments')
  args = parser.parse_args(argv)
  return args


def print_help_msg():
  print('Try use_gce.py {launch,stop,ssh} -h')


def gce_install_emacs(argv):
  r"""install Emacs and VIM on the GCE instance."""
  args = gce_ssh_parse(argv)
  if not args.instance:
    msg = 'instance name is required but cannott be guessed'
    raise ValueError(msg)
  new_args = 'sudo apt update -y'.split()
  run_via_gcloud_ssh(user=args.user, zone=args.zone,
                     instance=args.instance,
                     gcloud_ssh_args='sudo apt update -y'.split())
  install_cmd = 'sudo apt install -y emacs-nox vim'
  run_via_gcloud_ssh(user=args.user, zone=args.zone,
                     instance=args.instance,
                     gcloud_ssh_args=install_cmd.split())


def gce_ssh_main(argv):
  args = gce_ssh_parse(argv)
  if not args.instance:
    msg = 'instance name is required but cannott be guessed'
    raise ValueError(msg)
  run_via_gcloud_ssh(user=args.user, zone=args.zone,
                     instance=args.instance,
                     gcloud_ssh_args=args.runner_args)


if __name__ == '__main__':
  gce_ssh_main(sys.argv[1:])
