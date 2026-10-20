"""Offline checks: complete schemas, catalog selection and command safety tags."""

import importlib.util
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
spec = importlib.util.spec_from_file_location("versioned", ROOT / "scripts" / "run_versioned.py")
versioned = importlib.util.module_from_spec(spec)
spec.loader.exec_module(versioned)

import jsonschema
from archicad_mcp.tapir import parser
from archicad_mcp.tools import classification


class VersionedCatalogTests(unittest.TestCase):
    def test_uses_matching_native_version(self):
        catalogs = versioned.available_catalogs()
        self.assertEqual(versioned.choose_catalog(catalogs, "1.7.0"), "1.7.0")
        self.assertEqual(versioned.choose_catalog(catalogs, "1.7.1"), "1.7.1")
        self.assertEqual(versioned.choose_catalog(catalogs, "1.7.10"), "1.7.2")
        self.assertEqual(versioned.choose_catalog(catalogs, None), "1.8.0")
        self.assertEqual(versioned.choose_catalog(catalogs, "1.7.0", "1.7.1"), "1.7.1")
        self.assertEqual(versioned.choose_catalog(catalogs, "1.7.2"), "1.7.2")
        with self.assertRaises(ValueError):
            versioned.choose_catalog(catalogs, "1.7.0", "9.9.9")
        with self.assertRaises(ValueError):
            versioned.choose_catalog(catalogs, "1.4.0")

    def test_every_command_schema_is_loadable_and_valid(self):
        original = parser.HERE
        expected = {"1.5.9": 250, "1.7.0": 259, "1.7.1": 268, "1.7.2": 297, "1.8.0": 316}
        try:
            for version, path in versioned.available_catalogs().items():
                with self.subTest(version=version):
                    parser.HERE = path
                    commands = parser.tapir_commands()
                    self.assertEqual(len(commands), expected[version])
                    self.assertEqual(len({c["name"] for c in commands}), expected[version])
                    for command in commands:
                        jsonschema.Draft7Validator.check_schema(command["schema"])
        finally:
            parser.HERE = original

    def test_new_shared_state_commands_are_not_readonly_or_safe(self):
        for name in ["UpdateGDLScripts", "ReserveHotlinkCacheManagement", "ReleaseHotlinkCacheManagement",
                     "ReserveLockableObjectSet", "ReleaseLockableObjectSet",
                     "ChangeHotlinkNodes", "UpdateHotlinks"]:
            with self.subTest(command=name):
                self.assertTrue(classification.is_dangerous(name))
                self.assertFalse(classification.is_read_only(name))
        self.assertTrue(classification.is_read_only("GetLockableObjectSetStatus"))


if __name__ == "__main__":
    unittest.main()
