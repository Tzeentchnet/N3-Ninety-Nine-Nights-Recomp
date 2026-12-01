import importlib.util
import os
from pathlib import Path
import sys
import unittest
from unittest import mock


TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
SPEC = importlib.util.spec_from_file_location(
    "n3_package_release", TOOLS / "package-release.py"
)
package_release = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(package_release)


class PackageReleaseTests(unittest.TestCase):
    def test_package_uses_modular_v011_renderers(self):
        binaries = set(package_release.PACKAGE_BINARIES)
        self.assertIn("n3_launcher.exe", binaries)
        self.assertIn("rexgpu-xenos-d3d12.dll", binaries)
        self.assertIn("rexgpu-xenos-vulkan.dll", binaries)
        self.assertIn("rexgpu-xenos-null.dll", binaries)
        self.assertIn("rexbase.dll", binaries)
        self.assertIn("TracyClient.dll", binaries)
        self.assertNotIn("rexruntime.dll", binaries)
        self.assertNotIn("rexgpu-xenos.dll", binaries)

    def test_package_includes_project_license(self):
        license_path = package_release.PACKAGE_DOCUMENTS["LICENSE.txt"]
        self.assertEqual(license_path, package_release.ROOT / "LICENSE")
        self.assertIn(
            "BSD 3-Clause License",
            license_path.read_text(encoding="ascii"),
        )

    def test_package_includes_gamepad_mappings_and_license(self):
        mappings = package_release.PACKAGE_DOCUMENTS["gamecontrollerdb.txt"]
        self.assertEqual(mappings, package_release.ROOT / "resources/gamecontrollerdb.txt")
        self.assertIn(b"platform:Windows,", mappings.read_bytes())
        license_path = package_release.PACKAGE_DOCUMENTS[
            "licenses/SDL_GameControllerDB.txt"
        ]
        self.assertIn(
            "Sam Lantinga",
            license_path.read_text(encoding="utf-8"),
        )

    def test_package_includes_fsr1_license(self):
        license_path = package_release.PACKAGE_DOCUMENTS[
            "licenses/AMD-FidelityFX-FSR1.txt"
        ]
        self.assertEqual(
            license_path,
            package_release.ROOT / "LICENSES/AMD-FidelityFX-FSR1.txt",
        )
        self.assertIn(
            "Advanced Micro Devices, Inc.",
            license_path.read_text(encoding="ascii"),
        )

    def test_package_records_patched_source_inputs(self):
        patches = sorted((package_release.ROOT / "tools/rexglue/patches").glob("*.patch"))
        self.assertEqual(
            [path.name for path in patches],
            [
                "0001-fix-renderer-synchronization.patch",
                "0002-defer-settings-edits.patch",
                "0003-repeat-capped-presents.patch",
                "0004-restore-fsr1-presentation.patch",
                "0005-keep-vulkan-vsync-tear-free.patch",
            ],
        )

    def test_username_substring_inside_symbol_is_allowed(self):
        with mock.patch.dict(os.environ, {"USERNAME": "KENP"}):
            package_release.check_binary(
                "runtime.dll",
                b"AdjustTokenPrivileges\x00LookupPrivilegeValueW",
            )

    def test_standalone_username_is_rejected(self):
        with mock.patch.dict(os.environ, {"USERNAME": "KENP"}):
            with self.assertRaisesRegex(ValueError, "Build-machine identifier"):
                package_release.check_binary("runtime.dll", b"owner=KENP;")

    def test_wide_username_path_component_is_rejected(self):
        with mock.patch.dict(os.environ, {"USERNAME": "KENP"}):
            with self.assertRaisesRegex(ValueError, "Build-machine identifier"):
                package_release.check_binary(
                    "runtime.dll",
                    "C:\\Users\\KENP\\build".encode("utf-16le"),
                )


if __name__ == "__main__":
    unittest.main()
