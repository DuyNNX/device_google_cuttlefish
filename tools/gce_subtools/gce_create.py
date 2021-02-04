#!/usr/bin/python3

"""wrapper for gcloud compute instances create and delete."""

import argparse
import subprocess
import sys

import gce_libs


def gce_create_parse(argv):
  """returns a argparse.ArgumentParser object."""
  parser = argparse.ArgumentParser(
      description='create a GCE instance to test cuttlefish.')
  parser.add_argument(
      '-instance', '--instance', '-i', type=str,
      default=gce_libs.get_default_name(),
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


def gce_create_main(argv):
  """wrapper for gcloud create."""
  args = gce_create_parse(argv)
  instance_name = args.instance
  if not instance_name:
    print('instance name is required but cannott be guessed')
    sys.exit(1)
  delattr(args, 'instance')
  positional_args = args.gcloud_create_args
  delattr(args, 'gcloud_create_args')
  subcmds = ['compute', 'instances', 'create']
  subcmd_args_from_parser = gce_libs.arg_namespace_to_strs(args, '--')
  full_commands = ['gcloud'] + subcmds + \
    subcmd_args_from_parser + positional_args + [instance_name]
  subprocess.check_call(' '.join(full_commands), shell=True)


if __name__ == '__main__':
  gce_create_main(sys.argv[1:])

