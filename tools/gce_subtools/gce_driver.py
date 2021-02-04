#!/usr/bin/python3

r"""Tool to make the user of gcloud tools easier.

usage:
  gce_driver.py sub_commands [sub_commands_options] -- [options to pass to gcloud as is]
"""

import os
import subprocess
import sys

import gce_create
import gce_delete
import gce_launch
import gce_libs
import gce_ssh
import gce_stop
import gce_upload


def help_and_exit(prog_name, allowed_commands, code=0):
  """print help message, and exit."""
  cmd_lists = '{' + ','.join(allowed_commands) + '}'
  help_msg = ['usage:']
  help_msg += ['   ' + prog_name + ' ' + cmd_lists
               + ' [flags to subtools]'
               + ' -- ' + '[additional options for gcloud passed as is]']
  help_msg += ['']
  help_msg += ['For more details, ' + prog_name + ' ' + cmd_lists + ' -h']
  help_msg += ['']
  help_msg += ['If the command is not in the command list, all arguments'
               + ' will be passed to gcloud']
  for msg in help_msg:
    gce_libs.eprint(msg)
  sys.exit(code)


def driver_main():
  """The driver code to call subcommands."""
  gce_libs.check_gcloud_sdk()
  cmd = 'help'
  help_exit_code = 0
  if len(sys.argv) > 1:
    cmd = sys.argv[1]
  else:
    help_exit_code = 1
  allowed_subcmds = \
    {'create': gce_create.gce_create_main,
     'new': gce_create.gce_create_main,
     'delete': gce_delete.gce_delete_main,
     'upload': gce_upload.gce_upload_main,
     'launch_cvd': gce_launch.gce_launch_cvd_main,
     'launch': gce_launch.gce_launch_cvd_main,
     'stop_cvd': gce_stop.gce_stop_cvd_main,
     'stop': gce_stop.gce_stop_cvd_main,
     'ssh': gce_ssh.gce_ssh_main,
     'emacs': gce_ssh.gce_install_emacs,
     'help': None}

  if cmd in ['help', '-h', '--help']:
    help_and_exit(os.path.basename(sys.argv[0]),
                  list(allowed_subcmds.keys()), help_exit_code)
    # no return here
  if cmd not in allowed_subcmds:
    print('Running: gcloud ' + ' '.join(sys.argv[1:]))
    subprocess.check_call('gcloud ' + ' '.join(sys.argv[1:]),
                          shell=True)
    return
  allowed_subcmds[cmd](sys.argv[2:])


if __name__ == '__main__':
  driver_main()
