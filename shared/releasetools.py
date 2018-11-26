#
# Copyright 2019 The Android Open-Source Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

import os

from common import BlockDifference, UnzipTemp
from blockimgdiff import EmptyImage, FileData, DataImage

USERIMAGE_PARTITIONS = [
    "product",
]

def GetDynamicPartitionImages(zipfile):
  dp_dict = {partition: ("IMAGES/%s.img" % partition)
             for partition in USERIMAGE_PARTITIONS}
  input_tmp = UnzipTemp(zipfile.filename, dp_dict.values())
  return {partition: DataImage(FileData(os.path.join(input_tmp, path)))
          for (partition, path) in dp_dict.items()}

def FullOTA_GetBlockDifferences(info):
  images = GetDynamicPartitionImages(info.input_zip)
  return [BlockDifference(partition, image)
          for partition, image in images.items()]

def IncrementalOTA_GetBlockDifferences(info):
  source_images = GetDynamicPartitionImages(info.source_zip)
  target_images = GetDynamicPartitionImages(info.target_zip)
  for partition in source_images:
    # Use EmptyImage() as a placeholder for partition that will be deleted.
    target_images.setdefault(partition, EmptyImage())

  return [BlockDifference(partition, target_image, source_images.get(partition))
          for partition, target_image in target_images.items()]
