#!/usr/bin/python3

r"""Tool to make the user of gcloud tools easier.

usage:
  gce_utils.py sub_commands [sub_commands_options] -- [options to pass to gcloud as is]

sub_commands are like:
  ssh, create, delete, upload, emacs(install emacs), etc

Each subcommand is translated into gcloud X Y Z... command. For example,
gce_utils.py create will be gcloud compute instances create.

For each subcommand, there are pre-defined default arguments to be given to
gcloud. That would save our typing. The pre-defined arguments could be overriden.
Try, as an example, gce_utils.py create -h.

As the pre-defined arguments do not cover all possible present/future arguments
for the corresponding gcloud subcommand (e.g. gcloud compute instances create),
the user is allowed to pass a set of options directly to the gcloud subcommand.

All options after the first '--' will be directly passed to gcloud subcommand.
For example, gce_utils.py create does not implement --accelerator. So, you could do:
 gce_utils.py -- --accelerator="type=nvidia-tesla-p100,count=1"

Also, only a few typical gcloud subcommands/operations are implemented. So, if
the subcommand is not implemented, the entire commandline arguments are passed
to gcloud as is.

"""

import os
import sys


def main():
  # as we want to be able to directly run the subtools under the
  # gcloud_user_subtools directory, too. Each subtool offers an API
  # to invoke the subtool. So, the subtool can be invoked via the API
  # or by directly running the subtool from the shell.
  cwd = os.path.dirname(os.path.realpath(__file__))
  sys.path.append(cwd + "/gce_subtools")
  import gce_driver
  gce_driver.driver_main()


if __name__ == "__main__":
  main()
else:
  print("The script must be __main__", file=sys.stderr)
  sys.exit(1)
