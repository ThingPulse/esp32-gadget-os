#!/usr/bin/env python3
"""Portable Media Remote transport and exact installable-app logic tests."""
import pathlib, subprocess, tempfile
root=pathlib.Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    exe=str(pathlib.Path(tmp)/'media-test')
    subprocess.run(['c++','-std=c++17','-g','-fsanitize=address,undefined','-Iinclude','-Iexperiments/native-app/sdk','-I.pio/libdeps/native/ArduinoJson/src','test/native_app/media_remote.cpp','src/experimental/CompanionMedia.cpp','-o',exe],cwd=root,check=True)
    subprocess.run([exe],check=True)
