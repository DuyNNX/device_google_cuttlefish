#!/usr/bin/python3

"""Common functions shared by gcloud subtools."""

import os
import subprocess
import sys


def eprint(*msg):
  """print msg to stderr."""
  print(*msg, file=sys.stderr)


def error_exit(*msgs, err_code=10):
  """print error msgs, and sys.exit()."""
  for msg in msgs:
    eprint(msg)
  sys.exit(err_code)


def no_main_error():
  error_msg = os.path.basename(sys.argv[0]) + ' is not intended to be main'
  error_exit(error_msg, err_code=20)


def get_default_user():
  return os.environ.get('USER', 'vsoc-01')


def get_default_name():
  """return default instance name to skip -instance."""
  if 'DEFAULT_GCE_INSTANCE_NAME' in os.environ and \
     os.environ.get('DEFAULT_GCE_INSTANCE_NAME'):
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


def check_gcloud_sdk():
  """check if gcloud is installed."""
  try:
    # perhaps could do:
    # subprocess.check_output("gcloud help", shell=True).strip()
    subprocess.check_output(['which', 'gcloud'], shell=False).strip()
  except:
    error_exit('gcloud help should have been successful but failed.',
               'double-check if gcloud sdk has been installed',
               err_code=2)


if __name__ == '__main__':
  no_main_error()
