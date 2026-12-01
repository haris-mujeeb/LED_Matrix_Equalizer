# PlatformIO pre-build hook: converts the display image into include/image_data.h
# before every esp32c3 build (firmware and embedded tests). The firmware shows
# it in the image / image-wave / image-ripple animations.
#
#   pio run -e esp32c3 -t upload                                   # resource/square-crop.jpg
#   LEDEQ_IMAGE=~/pics/logo.png pio run -e esp32c3 -t upload       # any other image
#   LEDEQ_IMAGE_FIT=cover        ...  # contain (default) | cover | stretch
#   LEDEQ_IMAGE_PALETTE=ff0000,ffffff ...  # snap to pure colours; "none" keeps the image colours
#
# The default image uses the palette 00ff00,ffffff (pure green + pure white);
# a custom image keeps its own colours unless LEDEQ_IMAGE_PALETTE is set.
#
# The conversion runs with the system python3 (needs Pillow), because
# PlatformIO's own Python environment usually doesn't have it. If that fails
# and a header already exists, the build continues with the old image. The
# header is only rewritten when it changes, so it doesn't force rebuilds.
import os
import shutil
import subprocess

Import("env")  # noqa: F821  (provided by SCons)

DEFAULT_IMAGE = os.path.join("resource", "square-crop.jpg")
DEFAULT_PALETTE = "00ff00,ffffff"

root = env.subst("$PROJECT_DIR")  # noqa: F821
custom = os.environ.get("LEDEQ_IMAGE")
image = os.path.expanduser(custom or DEFAULT_IMAGE)
if not os.path.isabs(image):
    image = os.path.join(root, image)
palette = os.environ.get("LEDEQ_IMAGE_PALETTE", "none" if custom else DEFAULT_PALETTE)
header = os.path.join(root, "include", "image_data.h")
python = shutil.which("python3") or shutil.which("python")
cmd = [python or "python3", os.path.join(root, "tools", "image_to_header.py"), image, "-o", header,
       "--fit", os.environ.get("LEDEQ_IMAGE_FIT", "contain"), "--palette", palette]

ok = False
if not os.path.isfile(image):
    print(f"[image] not found: {image}")
elif python:
    ok = subprocess.call(cmd, cwd=root) == 0
if not ok:
    if os.path.isfile(header):
        print("[image] WARNING: conversion failed, using the existing include/image_data.h")
    else:
        env.Exit(1)  # noqa: F821
