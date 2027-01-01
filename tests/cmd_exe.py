# SPDX-License-Identifier: MIT
"""Runs commands in the cmd.exe of this Windows, natively and in the emulator.

cmd_exe.py <emulator> <work directory>
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

COMMANDS = [
    'echo a>f.txt& echo b>>f.txt& type f.txt',
    'echo a|findstr a',
    'echo b|findstr a||echo none',
    'echo x 1>&2',
    '(echo b& echo a)|sort',
    '(for /l %i in (1,1,400) do @echo line %i)|findstr 3',
    'md d & cd d & cd .. & rd d & if not exist d echo gone',
    'echo q>h.txt & copy h.txt i.txt & ren i.txt j.txt & del h.txt & dir /b',
    'echo t>k.txt& move k.txt l.txt& type l.txt',
    'md a\\b\\c & dir /s /b a & rd /s /q a & dir /b',
    "for /f %i in ('echo inner') do @echo %i",
    'cmd /c exit 4 & call echo %^errorlevel%',
    'start /b cmd /c echo started',
    'nosuchprogram',
    'type nosuch.txt',
    'ren nosuch x',
    'set /a 3*7',
]
# These lines go to an interactive cmd.exe.
SCRIPTS = [
    'echo one\r\nexit 3\r\n',
    'set X=5\r\necho %X%\r\nfor /f "tokens=2 delims=," %i in ("a,b") do @echo %i\r\ncmd /c "exit 3"||echo failed\r\nexit /b 2\r\n',
]


def run(command, directory, text):
    process = subprocess.run(command, cwd=directory, input=text.encode(), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                             timeout=120, creationflags=subprocess.CREATE_NO_WINDOW)
    output = process.stdout.decode('latin1').replace('\r', '')
    errors = process.stderr.decode('latin1').replace('\r', '')
    errors = '\n'.join(line for line in errors.split('\n')
                       if 'API stub' not in line and not re.match(r'CXWindowsEmulator: \d+ instructions', line))
    # Without a console Windows cannot set the title of an interactive shell.
    errors = errors.replace('Not enough memory resources are available to process this command.', '').strip()
    # Windows takes the first lines of the banner from a library of its edition.
    output = re.sub(r'\n(Copyright )?\(c\) Microsoft[^\n]*', '', output)
    return [text.replace(directory + '\\', 'C:\\').replace(directory, 'C:\\') for text in (output, errors)] + [process.returncode]


def compare(emulator, root, folder, command, script):
    results = []
    for native in (True, False):
        directory = tempfile.mkdtemp(dir=root)
        for name in ('cmd', 'findstr', 'sort'):
            shutil.copyfile(os.path.join(os.environ['SystemRoot'], folder, name + '.exe'), os.path.join(directory, name + '.exe'))
        tail = f' /c "{command}"' if command else ''
        line = (f'"{directory}\\cmd.exe"' if native else f'"{emulator}" --max-steps 0 --workdir . cmd.exe') + tail
        results.append(run(line, directory, script))
    return results


def main():
    emulator, work = (os.path.abspath(argument) for argument in sys.argv[1:3])
    # Only these programs, so that no other sort or findstr is found.
    os.environ['PATH'] = os.path.join(os.environ['SystemRoot'], 'System32')
    os.makedirs(work, exist_ok=True)
    folders = ['System32'] + (['SysWOW64'] if os.path.isdir(os.path.join(os.environ['SystemRoot'], 'SysWOW64')) else [])
    jobs = [(folder, command, '') for folder in folders for command in COMMANDS]
    jobs += [(folder, '', script) for folder in folders for script in SCRIPTS]
    failed = 0
    with tempfile.TemporaryDirectory(dir=work) as root, ThreadPoolExecutor(4) as pool:
        for job, (native, emulated) in zip(jobs, pool.map(lambda job: compare(emulator, root, *job), jobs)):
            if native != emulated:
                failed += 1
                print(f'{job}\n  Windows:  {native}\n  emulator: {emulated}')
    print(f'{len(jobs) - failed} of {len(jobs)} commands match Windows')
    return failed != 0


if __name__ == '__main__':
    sys.exit(main())
