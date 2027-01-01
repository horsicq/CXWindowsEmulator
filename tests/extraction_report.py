# SPDX-License-Identifier: MIT
"""Check that an extraction report describes the folder and registry as the guest left them."""
import ctypes
import hashlib
import json
import os
import shutil
import subprocess
import sys

EMULATOR, GUEST, WORK = (os.path.abspath(path) for path in sys.argv[1:4])
SCRIPT = """
function getScriptInfo() { return {name: 'report', version: '1'}; }
function getDefaultOptions() { return 'REPORT=""; OUT=""; REQ="[]"; MEM=true;'; }
function init() {
    if (DEBUGGER.getOption('MEM')) WINDOWS.useMemoryRegistry();
    WINDOWS.extractionManifest(DEBUGGER.getOption('REPORT'), DEBUGGER.getOption('OUT'), 'C:/Payload',
                               JSON.parse(DEBUGGER.getOption('REQ')));
    WINDOWS.run(function (objects, exitCode) {
        if (typeof exitCode === 'undefined') return undefined;
        WINDOWS.extractionSelection('C:/payload', []);
        return true;
    }, 0, 60000);
}
"""
KEY = "HKEY_CURRENT_USER\\Software\\Probe \u4e2d"
failures = []


def check(name, condition, detail=""):
    if not condition:
        failures.append(f"{name}: {detail}")


def tree(root):
    return {os.path.relpath(os.path.join(folder, name), root): open(os.path.join(folder, name), "rb").read()
            for folder, _, names in os.walk(root) for name in names}


def run(name, mode, required=(), memory=True, report=None, output=None, before=None, registry=None):
    root = os.path.join(WORK, name)
    guest = os.path.join(root, "guest")
    os.makedirs(guest)
    shutil.copy(GUEST, os.path.join(guest, "guest.exe"))
    for path, data in (before or {}).items():
        os.makedirs(os.path.dirname(os.path.join(guest, path)), exist_ok=True)
        with open(os.path.join(guest, path), "wb") as file:
            file.write(data)
    if registry:
        shutil.copy(registry, os.path.join(guest, "Registry.ini"))
    with open(os.path.join(root, "report.ds"), "w") as file:
        file.write(SCRIPT)
    report = report or os.path.join(root, "report.json")
    output = output or os.path.join(root, "out")
    old = tree(guest)
    options = f"REPORT={json.dumps(report, ensure_ascii=False)}; OUT={json.dumps(output, ensure_ascii=False)}; " \
              f"REQ={json.dumps(json.dumps(list(required), ensure_ascii=False), ensure_ascii=False)}; MEM={'true' if memory else 'false'}"
    process = subprocess.run([EMULATOR, "--workdir", guest, "--ui-script", os.path.join(root, "report.ds"),
                              "--script-options", options.replace("\\\\", "/"), os.path.join(guest, "guest.exe"), mode],
                             capture_output=True, timeout=60, cwd=root)
    # The emulator keeps an empty lock file beside a registry file.
    new = {path: data for path, data in tree(guest).items() if path in old or data}
    check(name, new == old, f"the input folder changed: {sorted(set(new) ^ set(old))}")
    message = process.stderr.decode("utf-8", "replace") + process.stdout.decode("utf-8", "replace")
    if not os.path.isfile(report):
        check(name, process.returncode != 0, "exit code 0 without a report")
        return None, message
    check(name, process.returncode == 0, message)
    with open(report, encoding="utf-8") as file:
        text = file.read()
    result = json.loads(text)
    payload = os.path.join(output, "C", "payload")
    real = {path.replace("\\", "/"): (len(data), hashlib.sha256(data).hexdigest()) for path, data in tree(payload).items()}
    listed = {file["path"]: (file["size"], file["sha256"]) for file in result["files"]}
    check(name, listed == real, f"listed {listed}, real {real}")
    return result, text


def main():
    ctypes.windll.kernel32.SetErrorMode(0x8007)
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)

    report, text = run("old-name", "rename", ["tmpdir/app.exe"])
    check("old-name", report is None and "Required payload 'tmpdir/app.exe' is missing" in text, text)
    report, text = run("rename", "rename", ["final/app.exe", "final/sub/\u0424.txt"])
    check("rename", report and {file["path"]: file["movedFrom"] for file in report["files"]} == {
        "final/app.exe": "C:/payload/tmpdir/app.tmp", "final/sub/\u0424.txt": "C:/payload/tmpdir/sub/\u0424.txt"}, text)
    check("rename", text == run("rename-again", "rename", ["final/app.exe", "final/sub/\u0424.txt"])[1], "reports differ")

    one, first = run("move-one", "movein", ["moved/data.txt"], before={"before/data.txt": b"one"})
    two, second = run("move-two", "movein", ["moved/data.txt"], before={"before/data.txt": b"two"})
    check("move", one and two and one["files"] != two["files"], "different content, equal reports")
    check("move", one and one["files"][0]["movedFrom"] == "C:/before/data.txt", first)

    changes = {}
    for mode in ("value1", "value2"):
        report, text = run(mode, mode)
        changes[mode] = report and report["registryChanges"]
        check(mode, {"key": KEY, "name": "Choice", "change": "created", "original": None,
                     "new": {"type": 4, "data": f"0{mode[-1]}000000"}} in (changes[mode] or []), text)
        check(mode, {"key": KEY, "name": None, "change": "created", "original": None, "new": None} in (changes[mode] or []), text)
    check("values", changes["value1"] != changes["value2"], "different values, equal reports")
    report, text = run("children", "children")
    check("children", report and [item["name"] for item in report["registryChanges"] if item["key"] == KEY] == [None, "Child"], text)

    # A saved registry: make the file with a plain run, then change it.
    report, text = run("save", "value1", memory=False)
    saved = os.path.join(WORK, "save", "out", "C", "Registry.ini")
    check("save", report and os.path.isfile(saved) and "Choice" in open(saved, encoding="utf-8", errors="replace").read(), text)
    if os.path.isfile(saved):
        report, text = run("same", "value1", memory=False, registry=saved)
        check("same", report and report["registryChanges"] == [], text)
        report, text = run("changed", "value2", memory=False, registry=saved)
        check("changed", report and report["registryChanges"] == [
            {"key": KEY, "name": "Choice", "change": "changed", "original": {"type": 4, "data": "01000000"},
             "new": {"type": 4, "data": "02000000"}}], text)
        report, text = run("seed", "seed", memory=False, registry=saved)
        report, text = run("saved", "saved", memory=False, registry=os.path.join(WORK, "seed", "out", "C", "Registry.ini"))
        names = {item["name"]: (item["change"], item["new"]) for item in (report or {"registryChanges": []})["registryChanges"]}
        check("saved", names == {"": ("created", {"type": 3, "data": "00ff"}), "Gone": ("deleted", None),
                                 "Old": ("changed", {"type": 1, "data": "new\0".encode("utf-16-le").hex()})}, text)

    name = os.path.join(WORK, "\u043e\u0442\u0447\u0451\u0442-\u4e2d")
    report, text = run("unicode", "rename", report=name + ".json", output=name)
    check("unicode", report is not None, text)

    # Another spelling of the input folder must not get around the check.
    drive, rest = os.path.splitdrive(WORK)
    share = f"//localhost/{drive[0]}$" + rest.replace("\\", "/")
    for case, prefix in (("inside", WORK.replace("\\", "/")), ("share", share)):
        if not os.path.isdir(prefix):
            print("SKIP: no access to", prefix)
            continue
        for key in ("report", "output"):
            report, text = run(f"{case}-{key}", "rename", **{key: f"{prefix}/{case}-{key}/guest/new"})
            check(f"{case}-{key}", report is None and "Cannot prepare safe extraction reporting" in text, text)
        if case == "share":
            report, text = run("share-outside", "rename", report=f"{prefix}/outside.json")
            check("share-outside", report is not None, text)

    for failure in failures:
        print("FAILED", failure[:1500])
    print("failures:", len(failures))
    return bool(failures)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.exit(main())
