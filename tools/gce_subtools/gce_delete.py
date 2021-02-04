#!/usr/bin/python3

r"""gce delete."""

import argparse
import subprocess
import sys

import gce_libs


def gce_delete_parse(argv):
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '-instance', '--instance', '-i', type=str,
      default=gce_libs.get_default_name(),
      help='instance to update')
  return parser.parse_args(argv)


def gce_delete_main(argv):
  args = gce_delete_parse(argv)
  if not args.instance:
    print('instance name is required but cannott be guessed')
    sys.exit(1)
  subprocess.check_call('gcloud compute instances delete ' + args.instance,
                        shell=True)


if __name__ == '__main__':
  gce_delete_main(sys.argv[1:])
