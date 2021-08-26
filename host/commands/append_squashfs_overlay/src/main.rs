/*
 * Copyright (C) 2021 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

//! `append_squashfs_overlay` generates a squashfs image(dest) which contains an overlay image(overlay) on existing squashfs image(src).

use std::fs::File;
use std::io::{self, Read, Seek, SeekFrom};
use std::path::Path;

use clap::{App, Arg};

// https://dr-emann.github.io/squashfs/squashfs.html
const BYTES_USED_FIELD_POS: u64 = (32 * 5 + 16 * 6 + 64) / 8;
const SQUASHFS_MAGIC: u32 = 0x73717368;

// https://git.openwrt.org/?p=project/fstools.git;a=blob;f=libfstools/rootdisk.c;h=9f2317f14e8d8f12c71b30944138d7a6c877b406;hb=refs/heads/master#l125
// 64kb alignment
const ROOTDEV_OVERLAY_ALIGN: u64 = 64 * 1024;

fn align_size(size: u64, align: u64) -> u64 {
    (size + (align - 1)) & !(align - 1)
}

fn merge_fs(src: &Path, overlay: &Path, dest: &Path) -> io::Result<()> {
    let mut buffer = [0; 4];

    let mut src = File::open(src)?;

    src.read_exact(&mut buffer)?;
    let magic = u32::from_le_bytes(buffer);
    if magic != SQUASHFS_MAGIC {
        panic!("The source image isn't a squashfs image.");
    }

    src.seek(SeekFrom::Start(BYTES_USED_FIELD_POS))?;
    let mut buffer = [0; 8];
    src.read_exact(&mut buffer)?;

    // https://git.openwrt.org/?p=project/fstools.git;a=blob;f=libfstools/rootdisk.c;h=9f2317f14e8d8f12c71b30944138d7a6c877b406;hb=refs/heads/master#l125
    // use little endian
    let bytes_used = u64::from_le_bytes(buffer);
    let mut dest = File::create(dest)?;
    let mut overlay = File::open(overlay)?;

    src.seek(SeekFrom::Start(0))?;
    let mut src_handle = src.take(align_size(bytes_used, ROOTDEV_OVERLAY_ALIGN));
    io::copy(&mut src_handle, &mut dest)?;
    io::copy(&mut overlay, &mut dest)?;
    Ok(())
}

fn main() -> io::Result<()> {
    let matches = App::new("append_squashfs_overlay")
        .arg(Arg::with_name("src").required(true))
        .arg(Arg::with_name("overlay").required(true))
        .arg(Arg::with_name("dest").required(true))
        .get_matches();

    let src = matches.value_of("src").unwrap().as_ref();
    let overlay = matches.value_of("overlay").unwrap().as_ref();
    let dest = matches.value_of("dest").unwrap().as_ref();

    merge_fs(src, overlay, dest)?;
    Ok(())
}
