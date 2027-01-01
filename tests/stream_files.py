"""Buffers and positions of file streams: compares a guest with this Windows.

stream_files.py <emulator> <guest> <work directory>
"""
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

INPUT = b'0123456789\r\nabcdefgh\r\nxyz\r\n'
PARTS = [[], ['input'], ['streams']] + [['end', str(how)] for how in range(7)]


def machine(path):
    with open(path, 'rb') as file:
        data = file.read(4096)
    return struct.unpack_from('<H', data, struct.unpack_from('<I', data, 60)[0] + 4)[0]


def read(path):
    with open(path, 'rb') as file:
        return file.read()


def run(command, root, guest, arguments):
    directory = tempfile.mkdtemp(dir=root)
    shutil.copyfile(guest, os.path.join(directory, 'guest.exe'))
    # _popen starts the cmd.exe of the same architecture.
    folder = 'SysWOW64' if machine(guest) == 0x14c and os.path.isdir(os.path.join(os.environ['SystemRoot'], 'SysWOW64')) else 'System32'
    shutil.copyfile(os.path.join(os.environ['SystemRoot'], folder, 'cmd.exe'), os.path.join(directory, 'cmd.exe'))
    files = [os.path.join(directory, name) for name in ('in', 'out', 'err')]
    with open(files[0], 'wb') as file:
        file.write(INPUT)
    with open(files[0], 'rb') as stdin, open(files[1], 'wb') as stdout, open(files[2], 'wb') as stderr:
        code = subprocess.run(command + [os.path.join(directory, 'guest.exe') if not command else 'guest.exe'] + arguments, cwd=directory,
                              stdin=stdin, stdout=stdout, stderr=stderr, timeout=100, creationflags=subprocess.CREATE_NO_WINDOW).returncode
    errors = [line for line in read(files[2]).decode('latin1').replace('\r', '').split('\n')
              if not re.match(r'\[xxemul (API stub|unhandled)|CXWindowsEmulator: \d+ instructions', line)]
    if arguments == ['end', '2']:
        code = code != 0  # the emulator has its own code for an unhandled exception
    end = os.path.join(directory, 'stream_end.tmp')
    return code, read(files[1]), errors, read(end) if os.path.exists(end) else b''


def main():
    emulator, guest, work = (os.path.abspath(argument) for argument in sys.argv[1:4])
    os.makedirs(work, exist_ok=True)
    failed = 0
    with tempfile.TemporaryDirectory(dir=work) as root, ThreadPoolExecutor(4) as pool:
        native = [pool.submit(run, [], root, guest, part) for part in PARTS]
        emulated = [pool.submit(run, [emulator, '--workdir', '.'], root, guest, part) for part in PARTS]
        for part, expected, actual in zip(PARTS, native, emulated):
            if expected.result() != actual.result():
                failed += 1
                print(f'{part}\n  Windows:  {expected.result()}\n  emulator: {actual.result()}')
    print(f'{len(PARTS) - failed} of {len(PARTS)} parts match Windows')
    return failed != 0


if __name__ == '__main__':
    sys.exit(main())
