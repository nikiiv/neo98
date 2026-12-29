#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Verify demand-driven capture and the private wizard interval without media."""
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / 'tools'))
import install


class PreviewTest(unittest.TestCase):
    def test_requests_across_reboots(self):
        with tempfile.TemporaryDirectory() as work, patch.object(install, 'ROOT', Path(work) / 'setup'):
            live = install.AndroidPreview(None, install.ROOT)
            floppy = install.ROOT / 'answer.img'
            with patch.object(live, 'frame') as grab:
                live.update(floppy, set())
                grab.assert_not_called()
                live.request.touch()
                live.update(floppy, {'NEO98_SETUP_START'})
                live.update(floppy, {'NEO98_SETUP_START'})
                grab.assert_called_once()
                grab.reset_mock()
                live.request.touch()
                for event in ('', 'NEO98_WIZARD_STARTED', 'NEO98_LICENSE_OK', 'NEO98_KEY_OK'):
                    live.update(None, {event})
                grab.assert_not_called()
                live.update(None, {'NEO98_WIZARD_OK'})
                grab.assert_called_once()
                self.assertFalse(live.request.exists())


if __name__ == '__main__':
    unittest.main()
