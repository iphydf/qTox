#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright © 2026 The TokTok team.

"""Run qmllint with the qTox QML module metadata and custom lint plugin."""

import argparse
import os
import subprocess
import sys
import tempfile


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--qmllint", required=True)
    parser.add_argument("--qt-qml", required=True)
    parser.add_argument("--plugin", required=True)
    parser.add_argument("--uri", required=True)
    parser.add_argument("--module-files", nargs="+", required=True)
    parser.add_argument("--qml-files", nargs="+", required=True)
    args = parser.parse_args()

    uri_path = args.uri.replace(".", "/")
    prefix = "/qt/qml/" + uri_path

    with tempfile.TemporaryDirectory() as tmpdir:
        # Stage qmldir, *.qmltypes, and *.qml together so qmllint resolves
        # relative filenames in qmldir against one directory.
        mod_dir = os.path.join(tmpdir, uri_path)
        os.makedirs(mod_dir, exist_ok=True)
        entries = []
        staged_qml = []
        for path in args.module_files:
            dst = os.path.join(mod_dir, os.path.basename(path))
            os.symlink(os.path.abspath(path), dst)
            entries.append(f'    <file alias="{os.path.basename(dst)}">{dst}</file>')
        for path in args.qml_files:
            dst = os.path.join(mod_dir, os.path.basename(path))
            os.symlink(os.path.abspath(path), dst)
            entries.append(f'    <file alias="{os.path.basename(dst)}">{dst}</file>')
            staged_qml.append(dst)

        qrc_path = os.path.join(tmpdir, "module.qrc")
        with open(qrc_path, "w", encoding="utf-8") as f:
            f.write("<RCC>\n")
            f.write(f'  <qresource prefix="{prefix}">\n')
            f.write("\n".join(entries) + "\n")
            f.write("  </qresource>\n")
            f.write("</RCC>\n")

        cmd = [
            os.path.abspath(args.qmllint),
            "-I",
            os.path.abspath(args.qt_qml),
            "--resource",
            qrc_path,
            "--plugin-paths",
            os.path.dirname(os.path.abspath(args.plugin)),
            "--max-warnings",
            "0",
            *staged_qml,
        ]
        result = subprocess.run(cmd, check=False)
        return result.returncode


if __name__ == "__main__":
    sys.exit(main())
