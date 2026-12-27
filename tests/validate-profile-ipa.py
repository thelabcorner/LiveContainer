#!/usr/bin/env python3
"""Validate the integrated IPA's identity and required bridge components."""
import plistlib
import sys
import zipfile
from pathlib import Path


def require(condition, message):
    if not condition:
        raise ValueError(message)


def inspect(path):
    with zipfile.ZipFile(path) as ipa:
        names = set(ipa.namelist())
        roots = [name for name in names if name.startswith("Payload/") and
                 name.endswith(".app/Info.plist") and name.count("/") == 2]
        require(len(roots) == 1, "Expected exactly one top-level application")
        root_info = roots[0]
        prefix = root_info.removesuffix("Info.plist")
        info = plistlib.loads(ipa.read(root_info))
        require(info.get("CFBundleIdentifier") == "com.kdt.livecontainer",
                "Unexpected LiveContainer bundle identifier")
        require(bool(info.get("CFBundleShortVersionString")), "Missing app version")
        executable = info.get("CFBundleExecutable")
        require(isinstance(executable, str) and prefix + executable in names,
                "Missing LiveContainer executable")
        process_info = prefix + "PlugIns/LiveProcess.appex/Info.plist"
        require(process_info in names, "Missing LiveProcess extension")
        process = plistlib.loads(ipa.read(process_info))
        require(process.get("CFBundleIdentifier") == "com.kdt.livecontainer.LiveProcess",
                "Unexpected LiveProcess bundle identifier")
        require(prefix + "PlugIns/LiveProcess.appex/" + process.get("CFBundleExecutable", "") in names,
                "Missing LiveProcess executable")
        support = prefix + "Frameworks/SideStoreSupport.framework/SideStoreSupport"
        sidestore = prefix + "Frameworks/SideStoreApp.framework/SideStore"
        require(support in names and sidestore in names, "Missing integrated SideStore framework")
        require(b"LCSideStoreProfileProbe" in ipa.read(support),
                "SideStoreSupport is missing the profile probe")
        require(b"LCHostProfileEvidenceBridge" in ipa.read(sidestore),
                "Embedded SideStore is missing the profile evidence bridge")
        schemes = [scheme for item in info.get("CFBundleURLTypes", [])
                   for scheme in item.get("CFBundleURLSchemes", [])]
        require("sidestore" in schemes, "Missing SideStore URL scheme")
        require(ipa.testzip() is None, "IPA contains corrupt zip entries")
    print(f"Validated {path.name}: bundle identity, LiveProcess, SideStore bridge and ZIP integrity")


if __name__ == "__main__":
    try:
        require(len(sys.argv) == 2, "Usage: validate-profile-ipa.py path/to/ipa")
        inspect(Path(sys.argv[1]))
    except (OSError, ValueError, zipfile.BadZipFile, plistlib.InvalidFileException) as error:
        print(f"IPA validation failed: {error}", file=sys.stderr)
        raise SystemExit(1)
