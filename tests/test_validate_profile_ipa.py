import importlib.util
import plistlib
import tempfile
import unittest
import zipfile
from pathlib import Path


spec = importlib.util.spec_from_file_location("profile_ipa", Path(__file__).with_name("validate-profile-ipa.py"))
validator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(validator)


class ProfileIPATests(unittest.TestCase):
    def write_ipa(self, directory, *, bundle="com.kdt.livecontainer", bridge=True, extension=True):
        path = Path(directory) / "test.ipa"
        prefix = "Payload/LiveContainer.app/"
        info = {
            "CFBundleIdentifier": bundle,
            "CFBundleShortVersionString": "1",
            "CFBundleExecutable": "LiveContainer",
            "CFBundleURLTypes": [{"CFBundleURLSchemes": ["sidestore"]}],
        }
        with zipfile.ZipFile(path, "w") as ipa:
            ipa.writestr(prefix + "Info.plist", plistlib.dumps(info))
            ipa.writestr(prefix + "LiveContainer", b"main")
            ipa.writestr(prefix + "Frameworks/SideStoreSupport.framework/SideStoreSupport", b"LCSideStoreProfileProbe")
            ipa.writestr(prefix + "Frameworks/SideStoreApp.framework/SideStore",
                         b"LCHostProfileEvidenceBridge" if bridge else b"old SideStore")
            if extension:
                ext = {"CFBundleIdentifier": "com.kdt.livecontainer.LiveProcess",
                       "CFBundleExecutable": "LiveProcess"}
                ipa.writestr(prefix + "PlugIns/LiveProcess.appex/Info.plist", plistlib.dumps(ext))
                ipa.writestr(prefix + "PlugIns/LiveProcess.appex/LiveProcess", b"extension")
        return path

    def test_accepts_integrated_bundle(self):
        with tempfile.TemporaryDirectory() as directory:
            validator.inspect(self.write_ipa(directory))

    def test_rejects_changed_identity(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "bundle identifier"):
                validator.inspect(self.write_ipa(directory, bundle="different.bundle"))

    def test_rejects_missing_bridge(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "evidence bridge"):
                validator.inspect(self.write_ipa(directory, bridge=False))

    def test_rejects_missing_liveprocess(self):
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaisesRegex(ValueError, "LiveProcess extension"):
                validator.inspect(self.write_ipa(directory, extension=False))


if __name__ == "__main__":
    unittest.main()
