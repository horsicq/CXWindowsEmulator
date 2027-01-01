# SPDX-License-Identifier: MIT
"""Runs commands in the cmd.exe and other programs of this Windows, natively and in the emulator.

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
# Other programs of Windows with their ulib.dll; the command line goes in as it is.
TOOLS = [line.split(' <<< ') for line in r'''
find.exe "one" t.txt
find.exe /c "one" t.txt u.txt
find.exe /v /n "one" t.txt
find.exe /i "ONE" t.txt none.txt
find.exe "one" <<< a one|b|one|
find.exe one t.txt
fc.exe /n t.txt u.txt
fc.exe /b t.txt u.txt
comp.exe t.txt u.txt /m
more.com +1 t.txt
attrib.exe /s *.txt
xcopy.exe t.txt v.txt* /y
xcopy.exe sub out /s /i /y
replace.exe t.txt sub
findstr.exe /n "one two" t.txt
where.exe t.txt
where.exe /r . *.txt
choice.exe /c yn /m "Go" <<< y|
forfiles.exe /m t.txt
chcp.com 65001
chcp.com 99999
'''.strip().split('\n')]


def run(command, directory, text):
    process = subprocess.run(command, cwd=directory, input=text.encode(), stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                             timeout=120, creationflags=subprocess.CREATE_NO_WINDOW)
    output = process.stdout.decode('latin1').replace('\r', '')
    errors = process.stderr.decode('latin1').replace('\r', '')
    errors = re.sub(r'CXWindowsEmulator: \d+ instructions[^\n]*', '', errors)
    errors = '\n'.join(line for line in errors.split('\n') if 'API stub' not in line)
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


def compare_tool(emulator, root, folder, command, script):
    results = []
    program, _, tail = command.partition(' ')
    system = os.path.join(os.environ['SystemRoot'], folder)
    for native in (True, False):
        directory = tempfile.mkdtemp(dir=root)
        os.makedirs(os.path.join(directory, 'sub', 'deep'))
        os.mkdir(os.path.join(directory, 'en-US'))
        for name in (program, 'ulib.dll', 'cmd.exe'):
            shutil.copyfile(os.path.join(system, name), os.path.join(directory, name))
            # The 32-bit programs use these texts as well.
            language = os.path.join(os.environ['SystemRoot'], 'System32', 'en-US', name + '.mui')
            if os.path.exists(language):
                shutil.copyfile(language, os.path.join(directory, 'en-US', name + '.mui'))
        for name, text in (('t.txt', 'one|two|three one|four two one|'), ('u.txt', 'one|2|three one|end|'), ('sub/a.txt', 'one|'), ('sub/deep/b.txt', 'x|')):
            with open(os.path.join(directory, name), 'wb') as file:
                file.write(text.replace('|', '\r\n').encode())
        line = f'"{directory}\\{program}" {tail}' if native else \
            [emulator, '--max-steps', '0', '--workdir', '.', '--windows-command-line', tail, program]
        files = {}
        result = run(line, directory, script.replace('|', '\r\n'))
        for parent, _, names in os.walk(directory):
            for name in names:
                with open(os.path.join(parent, name), 'rb') as file:
                    files[os.path.relpath(os.path.join(parent, name), directory)] = file.read()
        results.append(result + [files])
    native, emulated = results
    # The name of the drive of the work directory.
    native[0] = re.sub(r'(?m)^[A-Z]:(?!\\)', 'C:', native[0])
    if native[3] == emulated[3]:
        native[3] = emulated[3] = 'same files'
    else:
        native[3], emulated[3] = sorted(native[3]), sorted(emulated[3])
    return results


def main():
    emulator, work = (os.path.abspath(argument) for argument in sys.argv[1:3])
    # Only these programs, so that no other sort or findstr is found.
    os.environ['PATH'] = os.path.join(os.environ['SystemRoot'], 'System32')
    os.makedirs(work, exist_ok=True)
    folders = ['System32'] + (['SysWOW64'] if os.path.isdir(os.path.join(os.environ['SystemRoot'], 'SysWOW64')) else [])
    jobs = [(folder, command, '') for folder in folders for command in COMMANDS]
    jobs += [(folder, '', script) for folder in folders for script in SCRIPTS]
    jobs += [(folder, command[0], command[1] if len(command) > 1 else '') for folder in folders for command in TOOLS]
    tools = {command[0] for command in TOOLS}
    failed = 0
    with tempfile.TemporaryDirectory(dir=work) as root, ThreadPoolExecutor(4) as pool:
        for job, (native, emulated) in zip(jobs, pool.map(lambda job: (compare_tool if job[1] in tools else compare)(emulator, root, *job), jobs)):
            if native != emulated:
                failed += 1
                print(f'{job}\n  Windows:  {native}\n  emulator: {emulated}')
    print(f'{len(jobs) - failed} of {len(jobs)} commands match Windows')
    return failed != 0


if __name__ == '__main__':
    sys.exit(main())
