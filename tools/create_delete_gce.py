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
  if 'DEFAULT_GCE_INSTANCE_NAME' in os.environ and os.environ.get('DEFAULT_GCE_INSTANCE_NAME'):
    return os.environ.get('DEFAULT_GCE_INSTANCE_NAME')
  return ''


def arg_namespace_to_strs(args, prefix='--'):
  r"""Converts argparse namespace in dict to list of gcloud CLI options.

  Given a dictionary that is argparse's namespace,
  returns the list of string to be given to gcloud cli tools.

  An option, --image-project as an example, became a field of
  the argparse.Namespace object, args, and the name of the field
  is image_project: no -- and _ in place of -.

  We can't give gcloud cli image_project. We should give it
  --image-project. This applies to all options in args.

  Eventually, we need something like this:
   ["--instance=myname", "--image-project=something", ...]

  Args:
    args (argparse.Namespace): args
    prefix (str): prefix(-- or -) argparse removed from each option

  Returns:
    list: something like ["--instance=name", "--image-project=cloud-android"]
  """
  args_in_dic = vars(args)

  # pre is --options
  # if the option is str or int type, return --options=val
  # if the option is bool, returns --options only if val is True
  handlers = \
    {str: lambda pre, val: pre + '=' + val,
     int: lambda pre, val: pre + '=' + val,
     bool: lambda pre, val: pre if val else ''}

  opt_strs = []
  for k in args_in_dic:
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


def gcloud_create_parse(argv):
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '-instance', '--instance', '-i', type=str,
      default=get_default_name(),
      help='instance to update')
  parser.add_argument(
      '-image-project', '--image-project', type=str,
      default='cloud-android-releases',
      help='--image-project for gcloud compute instances create')
  parser.add_argument(
      '-image', '--image', type=str,
      default='cuttlefish-google-vsoc-0-9-13',
      help='--image for gcloud compute instances create')
  parser.add_argument(
      '-machine-type', '--machine-type', type=str,
      default='n1-standard-4',
      help='--machine-type for gcloud compute instances create')
  parser.add_argument(
      '-scopes', '--scopes', type=str,
      default='storage-ro',
      help='--scopes for gcloud compute instances create')
  parser.add_argument(
      '-boot-disk-size', '--boot-disk-size', type=str,
      default='200GB',
      help='--boot-disk-size for gcloud compute instances create')
  parser.add_argument(
      '-zone', '--zone', type=str,
      default=None,
      help='--zone for gcloud compute instances create')
  parser.add_argument(
      '-maintenance-policy', '--maintenance-policy', type=str,
      default='TERMINATE',
      help='--maintenance-policy for gcloud compute instances create')
  parser.add_argument('gcloud_create_args', nargs='*',
                      help='passed as is to gcloud compute instances create')
  return parser.parse_args(argv)


def gcloud_create(argv):
  """wrapper for gcloud create."""
  args = gcloud_create_parse(argv)
  instance_name = args.instance
  if not instance_name:
    print('instance name is required but cannott be guessed')
    sys.exit(1)
  delattr(args, 'instance')
  positional_args = args.gcloud_create_args
  delattr(args, 'gcloud_create_args')
  subcmds = ['compute', 'instances', 'create']
  subcmd_args_from_parser = arg_namespace_to_strs(args, '--')
  full_commands = ['gcloud'] + subcmds + \
    subcmd_args_from_parser + positional_args + [instance_name]
  subprocess.check_call(' '.join(full_commands), shell=True)


def gcloud_delete_parse(argv):
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '-instance', '--instance', '-i', type=str,
      default=get_default_name(),
      help='instance to update')
  return parser.parse_args(argv)


def gcloud_delete(argv):
  args = gcloud_delete_parse(argv)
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
