#!/usr/bin/python3

r"""Tool to make the user of gcloud tools easier.

usage:
  gcloud.py sub_commands [sub_commands_options] -- [options to pass to gcloud as is]

sub_commands are like:
  ssh, create, delete, upload, emacs(install emacs), etc

Each subcommand is translated into the corresponding gcloud CLI tool command.
For instance, gcloud ssh -instance M will be gcloud compute ssh --instance=M.

For those subcommands that gcloud.py is not implementing, they are simply
passed to gcloud as is.

For each subcommand that gcloud.py is aware of, gcloud.py offers a set of
default arguments (e.g. -instance), and allows the user to override. Besides,
the user can give additional arguments that are passed to gcloud as is. Try,
as an example, gcloud.py create -h.

Alternatively, the example shows how gcloud.py could be used:
 gcloud.py create -instance=MyGCE \
   -- --accelerator="type=nvidia-tesla-p100,count=1"

As create is implemented by gcloud.py, gcloud.py collects a bunch of default
options for gcloud. Following that, it replaces the value of --instance with
MyGCE. Then, it appends --accelerator="type=nvidia-tesla-p100,count=1".
Now, gcloud.py executes the gcloud command.
"""

import os
import sys


def main():
  # This is justification for importing a module here.
  # We wanted the following two:
  #  1. Each subtool could be invoked either directly or via API
  #  2. All subtools but gcloud.py are located in a subdirectory
  #  3. Each subtool may use another subtool's functions, etc
  #
  # For those, import gce_driver should follow the chdir.
  cwd = os.path.dirname(os.path.realpath(__file__))
  sys.path.append(cwd + "/gce_subtools")
  import gce_driver
  gce_driver.driver_main()


if __name__ == "__main__":
  main()
else:
  print("The script must be __main__", file=sys.stderr)
  sys.exit(1)
