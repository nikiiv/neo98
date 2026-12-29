# SPDX-License-Identifier: GPL-2.0-or-later
"""Run the same user-mode setup as the desktop assistant in a private working directory."""
from pathlib import Path
import os
import sys

ROOT = Path.cwd()
sys.path.insert(0, str(ROOT / 'tools'))
import setup_win98 as setup  # noqa: E402


class AndroidPreview(setup.SetupPreview):
    """Capture only when the foreground activity requests a new frame."""
    def __init__(self, monitor, work):
        super().__init__(monitor, work, ROOT / 'guest.png')
        self.request = ROOT.parent / 'guest.request'

    def update(self, boot_floppy, milestones):
        # The first hard disk boot can display the key before COM1 announces
        # the wizard. Wait until the helper confirms that Finish has closed.
        if not boot_floppy and 'NEO98_WIZARD_OK' not in milestones:
            return
        try:
            self.request.unlink()
        except OSError:
            return
        self.frame()


def main():
    os.environ['NEO98_TOOLKIT'] = str(ROOT)
    os.environ['HOME'] = str(ROOT)
    os.environ['TMPDIR'] = str(ROOT)
    # Keep private artifacts out of shared storage. All other user-mode
    # options and serial milestones come from the packaged desktop assistant.
    return setup.main([
        '--user', '--iso', str(ROOT / 'source.iso'), '--work', str(ROOT / 'vm'),
        '--target', str(ROOT / 'machine/C'), '--key-stdin'
    ], preview_factory=AndroidPreview)


if __name__ == '__main__':
    sys.exit(main())
