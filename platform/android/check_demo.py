#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Check the Win32 Direct3D demo's Android screen captures and process logs."""
import argparse
from pathlib import Path
import re

from PIL import Image, ImageChops, ImageStat


def screenshot(folder, mode):
    with Image.open(folder / ('stage5-' + mode + '.png')) as source:
        frame = source.convert('RGB')
    # The activity centers a 4:3 image. Accept a full portrait AVD grab
    # or the picture alone, as captured on a private phone.
    w, h = frame.size
    height = w * 3 // 4
    if h < height:
        raise ValueError(f'Expected a portrait or 4:3 frame, got {w}x{h}')
    top = (h - height) // 2
    return frame.crop((0, top, w, top + height))


def check(folder, log):
    def still(args=''):
        mode = ('still ' + args).strip()
        match = re.search(r'^' + re.escape(mode.replace(' ', '-')) + r' (\d+) ', log, re.M)
        assert match, mode
        report = (folder / (match[1] + '.log')).read_text()
        assert 'cpu=FEX' in report and 'gpu=Vulkan:' in report and 'guest stop status=2' in report
        assert re.search(r'draws=[1-9]\d+ .*jit=[1-9]\d+', report), mode
        assert 'failed' not in report.lower(), mode
        return screenshot(folder, mode.replace(' ', '-')).resize((800, 600), Image.Resampling.NEAREST)

    # Use tools/test_d3d_demo_guest.py tolerances below the FPS overlay.
    reference = still()

    def delta(args):
        return ImageChops.difference(reference, still(args)).crop((0, 110, 800, 600))

    def pixels(args):
        return sum(max(rgb) > 24 for rgb in delta(args).get_flattened_data())

    def channels(args):
        return sum(sum(channel.histogram()[9:]) for channel in delta(args).split())

    def mean(image):
        return sum(ImageStat.Stat(image.crop((0, 150, 800, 600))).mean) / 3

    plain = pixels('plain')
    depth = pixels('wbuffer')
    state = channels('stateblock')
    hal = channels('hal')
    base = mean(reference)
    bright = mean(still('gamma=150'))
    print(f'plain={plain} wbuffer={depth} stateblock={state} hal={hal} gamma={base:.2f}->{bright:.2f}')
    assert plain > 20000 and depth < 3000 and state == 0 and hal < 100 and bright > base * 1.2

    # Window coordinates are in the staged machine's desktop mode.
    desktop = screenshot(folder, 'window').resize((1024, 768), Image.Resampling.NEAREST)
    teal = (0, 128, 128)
    assert desktop.getpixel((700, 550)) == teal
    inside = sum(desktop.getpixel((x, y)) != teal
                 for x in range(80, 500, 20) for y in range(200, 400, 20))
    assert inside > 150, inside
    print(f'window samples={inside}/210')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scenes', type=Path, help='Run index with one mode and PID per line, beside captures and PID logs')
    args = parser.parse_args()
    check(args.scenes.parent, args.scenes.read_text())
