#!/usr/bin/python3

"""run stop_cvd commands remotely via ssh to GCE."""

import sys
import gce_ssh


def stop_cvd(*, user, instance, zone=''):
  gcloud_ssh_args = ['./bin/stop_cvd']
  gce_ssh.run_via_gcloud_ssh(user=user, instance=instance, zone=zone,
                             gcloud_ssh_args=gcloud_ssh_args)


def gce_stop_cvd_main(argv):
  args = gce_ssh.gce_ssh_parse(argv)
  stop_cvd(user=args.user, zone=args.zone,
           instance=args.instance)


if __name__ == '__main__':
  gce_stop_cvd_main(sys.argv[1:])
