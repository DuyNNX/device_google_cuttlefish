#!/usr/bin/python3

"""Upload a local build to Google Compute Engine and run it."""

import argparse
import glob
import os
import subprocess
import sys
import gce_launch
import gce_libs
import gce_ssh
import gce_stop


def gcloud_ssh(args):
  return gce_ssh.gcloud_ssh(user=args.user,
                            instance=args.instance,
                            zone=args.zone)


def upload_artifacts(*,
                     upload_img=True,
                     upload_boot=True,
                     upload_hostpkg=True,
                     args):
  """upload images, bootload, and/or host package to the GCE instance.

  Note that image re-build & upload takes long time. For debugging host
  package, we don't really need to re-build and/or re-upload everything.
  This function supports selective upload.

  Args:
      upload_img (bool): whether image files are uploaded or not
      upload_boot (bool): whether bootloader is uploaded or not
      upload_hostpkg (bool): whether host package is uploaded or not
      args (argparse.Namespace): the parsed option

  Raises:
      OSError: When image, host package, or bootloader aren't found
  """
  if upload_hostpkg:
    host_package_path = os.path.join(args.host_dir, 'cvd-host_package.tar.gz')
    if not os.path.exists(host_package_path):
      raise OSError('No host package cvd-host_package.tar.gz found in "%s"'
                    + args.host_dir)
    subprocess.check_call(
        gcloud_ssh(args) + '-- tar -x -z -f - < %s' % host_package_path,
        shell=True)

  if not upload_img and not upload_boot:
    return

  curr_working_dir = os.getcwd()
  try:
    os.chdir(args.image_dir)
    artifacts = []
    artifact_patterns = []
    if upload_img:
      artifact_patterns.append('*.img')
    for artifact_pattern in artifact_patterns:
      artifacts.extend(glob.glob(artifact_pattern))
    if not artifacts:
      raise OSError('No images found in: %s' + args.image_dir)
    if upload_boot:
      bootloader = glob.glob('bootloader')
      if not bootloader:
        raise OSError('No bootloader found in: %s' + args.image_dir)
      artifacts.extend(bootloader)
    subprocess.check_call(
        'tar -c -f - --lzop -S ' + ' '.join(artifacts) +
        ' | ' +
        gcloud_ssh(args) + '-- tar -x -f - --lzop -S',
        shell=True)
  finally:
    os.chdir(curr_working_dir)


def launch_cvd(args):
  launch_cvd_args = []
  if args.data_image:
    launch_cvd_args = ['--data-image', args.data_image,
                       '--data-policy', 'create_if_missing',
                       '--blank-data-image-mb', str(args.blank_data_image_mb)]
  if args.runner_args:
    launch_cvd_args += args.runner_args
  gce_launch.launch_cvd(user=args.user, instance=args.instance,
                        zone=args.zone, launch_cvd_args=launch_cvd_args)


def stop_cvd(args):
  gce_stop.stop_cvd(user=args.user, instance=args.instance, zone=args.zone)


def gce_upload_main(argv):
  r"""upload image, bootloader, and/or host pkg selectively."""
  parser = argparse.ArgumentParser(
      description='Upload a local build to Google Compute Engine and run it')
  parser.add_argument(
      '-host_dir',
      type=str,
      default=gce_ssh.get_default_host_dir(),
      help='path to the dist directory')
  parser.add_argument(
      '-image_dir',
      type=str,
      default=gce_ssh.get_default_image_dir(),
      help='path to the img files')
  parser.add_argument(
      '-instance', type=str,
      default=gce_libs.get_default_name(),
      help='instance to update')
  parser.add_argument(
      '-zone', type=str, default=None,
      help='zone containing the instance')
  parser.add_argument(
      '-user', type=str,
      default=gce_libs.get_default_user(),
      help='user to update on the instance')
  parser.add_argument(
      '-data-image', type=str, default=None,
      help='userdata image file name, ' + \
           'this file will be used instead of default one')
  parser.add_argument(
      '-blank-data-image-mb', type=int, default=4098,
      help='custom userdata image size in megabytes')
  parser.add_argument(
      '-launch', default=False,
      action='store_true',
      help='launch the device')
  parser.add_argument(
      '-what', type=str,
      default='img,boot,host',
      help='what to upload, separated by commas: e.g. img,boot,host')

  parser.add_argument('runner_args', nargs='*', help='launch_cvd arguments')
  args = parser.parse_args(argv)
  if not args.instance:
    print('instance name is required but cannot be guessed')
    sys.exit(1)

  what = {'img': False,
          'boot': False,
          'host': False}
  if args.what:
    upload_tasks = args.what.split(',')
    for t in upload_tasks:
      if t not in what:
        print('upload_to_gce_and_run.py',
              '-what allows zero or more of img, boot, or host')
        sys.exit(2)
      what[t] = True

  try:
    stop_cvd(args)
  except subprocess.CalledProcessError as e:
    print(e)
    print('continue to upload as stop_cvd is optional')
  upload_artifacts(args=args,
                   upload_hostpkg=what['host'],
                   upload_img=what['img'],
                   upload_boot=what['boot'])
  if args.launch:
    launch_cvd(args)


if __name__ == '__main__':
  gce_upload_main(sys.argv[1:])
