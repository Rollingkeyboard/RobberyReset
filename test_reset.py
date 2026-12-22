import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import reset as r


class TestReset(unittest.TestCase):
    def setUp(self):
        self.ids = list(r.SITES.values()) + [444]
        self.rows = [dict(Id=n if n < 2**31 else n - 2**32, Status=574, Tasks=[42],
                          **dict.fromkeys(r.TIMERS, 123)) for n in self.ids]
        self.groups = {"Names": self.ids[::-1], "ExpireTimes": [21] * len(self.ids)}
        self.doc = {"Enterprises": {"Data": self.rows}, "Cooldowns": {"CooldownGroups": self.groups},
                    "Other": {"CooldownTimestamp": 123, "name": '12"34', "cash": 444}}

    def test_isolation(self):
        for scope in [*r.SITES, *r.GANGS]:
            with self.subTest(scope=scope):
                raw = json.dumps(self.doc, indent=2).encode()
                edits, report, paired = r.plan(raw, scope)
                wanted = r.GANGS[scope] if scope in r.GANGS else {scope:r.SITES[scope]}
                self.assertEqual(report, dict.fromkeys(wanted, 7))
                self.assertTrue(paired)
                result = r.render(raw, edits)
                expected = json.loads(raw)
                for ident in wanted.values():
                    row = expected["Enterprises"]["Data"][self.ids.index(ident)]
                    row.update(dict.fromkeys(r.TIMERS, 0))
                    expected["Cooldowns"]["CooldownGroups"]["ExpireTimes"][self.ids[::-1].index(ident)] = 0
                self.assertEqual(result, json.dumps(expected, indent=2).encode())
                self.assertFalse(r.plan(result, scope)[0])

    def test_hashes(self):
        raw = b'{"CodeSaveBlocks":[{"$0x7a47cb05":{"$0xdee848ca":{"$0xb411fa7e":[{"$0xe30a73b2":"0x0043448f","$0x975bce26": 47.23}]}}}]}'
        edits, _, paired = r.plan(raw, "manatee")
        self.assertFalse(paired)
        self.assertEqual(r.render(raw, edits), raw.replace(b"47.23", b"0.0"))

    def test_reject(self):
        self.rows.append(self.rows[0])
        for mutate in [lambda: None, lambda: self.rows.pop(1), lambda: self.rows.pop()]:
            mutate()
            with self.assertRaises(ValueError):
                r.plan(json.dumps(self.doc).encode(), "kolt")
        self.groups["Names"].pop()
        with self.assertRaises(ValueError):
            r.plan(json.dumps(self.doc).encode(), "kingfishers")
        with self.assertRaises(ValueError):
            r.plan(b'{"Id":2,"Id":3}', "june")

    def test_menu(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            folder = base / "darner/mods/Kerosene/addons/io.github.rollingkeyboard.robberyreset"
            folder.mkdir(parents=True)
            (folder / "reset-v3.txt").write_text("kingfishers\n")
            src = base / "src.json"
            out = base / "out.json"
            src.write_text(json.dumps(self.doc))
            cmd = [sys.executable, r.__file__, str(src), "--menu", "--output", str(out)]
            env = dict(os.environ, LOCALAPPDATA=tmp)
            subprocess.run(cmd, env=env, check=True)
            self.assertEqual(json.loads(src.read_bytes()), self.doc)
            self.assertFalse(r.plan(out.read_bytes(), "kingfishers")[0])
            self.assertEqual(len(r.plan(out.read_bytes(), "kolt")[0]), 35)
            self.assertNotEqual(subprocess.run(cmd, env=env, capture_output=True).returncode, 0)
