#!/usr/bin/python3

"""launch, stop, ssh remotely on GCE."""

import argparse
import os
import subprocess
import sys

import create_delete_gce


def get_default_name():
  """return default instance name to skip -instance."""
  return create_delete_gce.get_default_name()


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
  return create_delete_gce.get_default_user()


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
  subprocess.check_call(gcloud_ssh_cmd, shell=True)


def launch_cvd(*, user, instance, zone='', launch_cvd_args):
  gcloud_ssh_args = ['./bin/launch_cvd'] + launch_cvd_args
  run_via_gcloud_ssh(user=user, instance=instance, zone=zone,
                     gcloud_ssh_args=gcloud_ssh_args)


def stop_cvd(*, user, instance, zone=''):
  gcloud_ssh_args = ['./bin/stop_cvd']
  run_via_gcloud_ssh(user=user, instance=instance, zone=zone,
                     gcloud_ssh_args=gcloud_ssh_args)


def parse(argv):
  """parse argument."""
  parser = argparse.ArgumentParser(
      description='launch, stop, ssh remotely on GCE')
  parser.add_argument(
      '-instance', type=str,
      default=get_default_name(),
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
  print('use_gce.py {launch,stop,ssh} -instance INSTANCE',
        '[-user USER]', '[-zone ZONE]',
        '[{LAUNCH_CVD,GCLOUD_SSH}_OPTIONS...]')


def main():
  supported_commands = ['stop', 'stop_cvd',
                        'launch', 'launch_cvd',
                        'ssh']
  help_command = ['help', '-h', '--help']
  if not sys.argv[1]:
    print_help_msg()
    sys.exit(1)
  cmd = sys.argv[1]
  if cmd not in supported_commands + help_command:
    print_help_msg()
    sys.exit(2)
  if cmd in help_command:
    print_help_msg()
    sys.exit(1)

  args = parse(sys.argv[2:])
  if not args.instance:
    print('instance name is required but cannott be guessed')
    sys.exit(1)

  if cmd in ['stop', 'stop_cvd']:
    stop_cvd(user=args.user, zone=args.zone,
             instance=args.instance)
    return True

  if cmd in ['launch_cvd', 'launch']:
    launch_cvd(user=args.user, zone=args.zone,
               instance=args.instance,
               launch_cvd_args=args.runner_args)
    return True

  # error checking for the developers, not for the users
  # cmd should now be 'ssh'
  assert cmd == 'ssh', \
    f'the {cmd} command is added to supported_commands but not covered'

  run_via_gcloud_ssh(user=args.user, zone=args.zone,
                     instance=args.instance,
                     gcloud_ssh_args=args.runner_args)
  return True

if __name__ == '__main__':
  main()
