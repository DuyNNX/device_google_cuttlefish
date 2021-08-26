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

use std::fs;
use std::fs::File;
use std::fs::OpenOptions;
use std::io;
use std::io::prelude::*;
use std::io::SeekFrom;
use std::path::Path;

use clap::{App, Arg};

fn merge_fs(src: &Path, overlay: &Path, dest: &Path) -> io::Result<()> {
    fs::copy(src, dest)?;

    let mut dest = OpenOptions::new().read(true).write(true).open(dest)?;
    let mut overlay = File::open(overlay)?;
    let mut buffer = [0; 8];

    // https://dr-emann.github.io/squashfs/squashfs.html
    let bytes_used_field_pos = (32 * 5 + 16 * 6 + 64) / 8;
    dest.seek(SeekFrom::Start(bytes_used_field_pos))?;
    dest.read_exact(&mut buffer)?;

    // https://git.openwrt.org/?p=project/fstools.git;a=blob;f=libfstools/rootdisk.c;h=9f2317f14e8d8f12c71b30944138d7a6c877b406;hb=refs/heads/master#l125
    // use le and 64kb alignment.
    let num = u64::from_le_bytes(buffer);
    let rootdev_overlay_align = 64 * 1024;
    let aligned = (num + (rootdev_overlay_align - 1)) & !(rootdev_overlay_align - 1);

    dest.set_len(aligned)?;
    dest.seek(SeekFrom::Start(aligned))?;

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
