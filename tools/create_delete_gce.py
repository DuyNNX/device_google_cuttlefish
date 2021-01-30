#!/usr/bin/python3

"""wrapper for gcloud compute instances create and delete."""

import argparse
import os
import subprocess
import sys


def get_default_user():
  return os.environ.get('USER', 'vsoc-01')


def get_default_name():
  """return default instance name to skip -instance."""
  if 'SINGLETON_GCE' in os.environ and os.environ.get('SINGLETON_GCE'):
    return os.environ.get('SINGLETON_GCE')
  return ''


def arg_namespace_to_strs(args_in_dic, prefix='--'):
  r"""Converts argparse namespace in dict to list of strings.

  Given a dictionary that is vars(argparse's namespace),
  returns the list of string such as:
  ["--instance=myname", "--verbose", "--ncpu=5"]

  Args:
    args_in_dic (dict): mostly, vars(args that is argparse's Namespace)
    prefix(str): argparse removes -- or - from each option. So, we need this

  Returns:
    list: something like ["--instance=name", "--zone=myzone", "--verbose"]
  """
  handlers = \
    {str: lambda pre, val: pre + '=' + val,
     bool: lambda pre, val: pre if val else ''}

  opt_strs = []
  for k in args_in_dic.keys():
    # Each field in Namespace is a python identifier, so can't have '-'.
    # That's why --boot-disk-size becomes boot_disk_size in Namespace
    # We needs --boot-disk-size
    gcloud_opt = str(k).replace('_', '-')
    value = args_in_dic[k]
    if value is not None:
      opt_str = handlers[type(value)](prefix + gcloud_opt, value)
    if opt_str:
      opt_strs.append(opt_str)
  return opt_strs


def gcloud_create_parser():
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '--instance', '-i', type=str,
      default=get_default_name(),
      help='instance to update')
  parser.add_argument(
      '--image-project', type=str,
      default='cloud-android-releases',
      help='--image-project for gcloud compute instances create')
  parser.add_argument(
      '--image', type=str,
      default='cuttlefish-google-vsoc-0-9-13',
      help='--image for gcloud compute instances create')
  parser.add_argument(
      '--machine-type', type=str,
      default='n1-standard-4',
      help='--machine-type for gcloud compute instances create')
  parser.add_argument(
      '--scopes', type=str,
      default='storage-ro',
      help='--scopes for gcloud compute instances create')
  parser.add_argument(
      '--boot-disk-size', type=str,
      default='200GB',
      help='--boot-disk-size for gcloud compute instances create')
  parser.add_argument(
      '--zone', type=str,
      default=None,
      help='--zone for gcloud compute instances create')
  parser.add_argument(
      '--maintenance-policy', type=str,
      default='TERMINATE',
      help='--maintenance-policy for gcloud compute instances create')
  parser.add_argument('gcloud_create_args', nargs='*',
                      help='passed as is to gcloud compute instances create')
  return parser


def gcloud_create(argv):
  """wrapper for gcloud create."""
  parser = gcloud_create_parser()
  args = parser.parse_args(argv)
  instance_name = args.instance
  if not instance_name:
    print('instance name is required but cannott be guessed')
    sys.exit(1)
  delattr(args, 'instance')
  positional_args = args.gcloud_create_args
  delattr(args, 'gcloud_create_args')
  subcmds = ['compute', 'instances', 'create']
  subcmd_args_from_parser = arg_namespace_to_strs(vars(args), '--')
  full_commands = ['gcloud'] + subcmds + \
    subcmd_args_from_parser + positional_args + [instance_name]
  subprocess.check_call(' '.join(full_commands), shell=True)


def gcloud_delete_parser():
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '--instance', '-i', type=str,
      default=get_default_name(),
      help='instance to update')
  return parser


def gcloud_delete(argv):
  parser = gcloud_delete_parser()
  args = parser.parse_args(argv)
  if not args.instance:
    print('instance name is required but cannott be guessed')
    sys.exit(1)
  subprocess.check_call('gcloud compute instances delete ' + args.instance,
                        shell=True)


def print_help_msg():
  print('try create_delete_gce.py {create,delete} -h')


def main():
  supported_commands = ['create', 'delete']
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

  if cmd == 'create':
    gcloud_create(sys.argv[2:])
    return True
  if cmd == 'delete':
    gcloud_delete(sys.argv[2:])


if __name__ == '__main__':
  main()
