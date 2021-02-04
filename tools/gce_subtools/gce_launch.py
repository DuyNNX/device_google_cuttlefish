#!/usr/bin/python3

"""run launch_cvd commands remotely via ssh to GCE."""
import sys
import gce_ssh


def launch_cvd(*, user, instance, zone='', launch_cvd_args):
  gcloud_ssh_args = ['./bin/launch_cvd'] + launch_cvd_args
  gce_ssh.run_via_gcloud_ssh(user=user, instance=instance, zone=zone,
                             gcloud_ssh_args=gcloud_ssh_args)


def gce_launch_cvd_main(argv):
  args = gce_ssh.gce_ssh_parse(argv)
  launch_cvd(user=args.user, zone=args.zone,
             instance=args.instance,
             launch_cvd_args=args.runner_args)

if __name__ == '__main__':
  gce_launch_cvd_main(sys.argv[1:])
