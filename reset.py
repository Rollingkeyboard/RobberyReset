"""Selective enterprise timer reset for plaintext JSON exports. Python 3.10+."""
import argparse
import json
import os
import re
from pathlib import Path

GANGS = {
    "kolt": {"june": 0x3953cce8, "brooks": 0x56e1500e, "stash": 0x4a01380e,
             "kingpin": 0xab25ee93, "cascara": 0xd07a0139},
    "kingfishers": {"fishing": 0x2e7a0f25, "sunrise": 0x96c8a5c5, "manatee": 0x0043448f},
}
SITES = {k: v for group in GANGS.values() for k, v in group.items()}
TIMERS = {"AttackedTimestamp": "a515c4cc", "RobbedTimestamp": "e3dfd9a4",
          "CooldownTimestamp": "975bce26", "RecoveryTimestamp": "61616409",
          "RecoveryType": "b66a6d72", "RestockTimestamp": "7145cc56"}
KEYS = dict(TIMERS, Enterprises="dee848ca", Data="b411fa7e", Id="e30a73b2",
            Cooldowns="749dffa7", CooldownGroups="c7328abf", Names="98874c72",
            ExpireTimes="3fe7456c", CodeSaveBlock="7a47cb05")
TOKEN = re.compile(rb'"(?:[^"\\]|\\.)*"|-?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?')


class Number:
    def __init__(self, match):
        self.start, self.end = match.span()
        self.raw = match.group()


def parse(raw):
    # Keep original byte offsets, including whitespace and non-ASCII text.
    tokens = (m for m in TOKEN.finditer(raw) if not m.group().startswith(b'"'))

    def numeric(value):
        match = next(tokens, None)
        if not match or match.group() != value.encode():
            raise ValueError("JSON token mismatch")
        return Number(match)

    def unique(items):
        result = dict(items)
        if len(result) != len(items):
            raise ValueError("Duplicate JSON key")
        return result

    return json.loads(raw.decode("utf-8-sig"), parse_int=numeric, parse_float=numeric,
                      parse_constant=numeric, object_pairs_hook=unique)


def field(obj, key, optional=False):
    if not isinstance(obj, dict):
        raise ValueError("Expected object containing " + key)
    found = [v for k, v in obj.items() if k == key or k.lower() == "$0x" + KEYS[key]]
    if not found and optional:
        return None
    if len(found) != 1 or found[0] is None:
        raise ValueError("Missing or ambiguous " + key)
    return found[0]


def section(doc, name, optional=False):
    if not isinstance(doc, dict):
        raise ValueError("Expected exported object")
    blocks = doc.get("CodeSaveBlocks", [doc])
    if not isinstance(blocks, list):
        raise ValueError("Invalid CodeSaveBlocks")
    matches = []
    for block in blocks:
        wrapper = field(block, "CodeSaveBlock", True)
        value = field(block if wrapper is None else wrapper, name, True)
        if value is not None:
            matches.append(value)
    if not matches and optional:
        return None
    if len(matches) != 1:
        raise ValueError("Missing or ambiguous section " + name)
    return matches[0]


def owner(value):
    if isinstance(value, Number):
        n = int(value.raw)
    elif isinstance(value, str) and re.fullmatch(r"\$?0[xX][0-9a-fA-F]{1,8}", value):
        n = int(value.lstrip("$"), 16)
    else:
        raise ValueError("Unexpected owner ID")
    if not -(1 << 31) <= n < (1 << 32):
        raise ValueError("Out-of-range ID")
    return n & 0xffffffff


def array(value):
    if isinstance(value, dict) and set(value) <= {"$content", "$data"} and "$content" in value:
        value = value.get("$data", [])
    if not isinstance(value, list):
        raise ValueError("Expected array")
    return value


def plan(raw, scope):
    targets = GANGS[scope] if scope in GANGS else {scope: SITES[scope]}
    doc = parse(raw)
    records = array(field(section(doc, "Enterprises"), "Data"))
    edits = []
    report = {}

    def zero(value):
        if not isinstance(value, Number) or not re.fullmatch(rb'-?\d+(?:\.\d+)?', value.raw):
            raise ValueError("Unsupported timer type")
        if value.raw.strip(b'-0.'):
            edits.append((value.start, value.end, b'0.0' if b'.' in value.raw else b'0'))

    for alias, ident in targets.items():
        rows = [r for r in records if owner(field(r, "Id")) == ident]
        if len(rows) != 1:
            raise ValueError(f"{alias} has {len(rows)} matching records. No output.")
        before = len(edits)
        seen = False
        for key in TIMERS:
            value = field(rows[0], key, True)
            if value is not None:
                zero(value)
                seen |= key.endswith("Timestamp")
        if not seen:
            raise ValueError("No supported timestamps for " + alias)
        report[alias] = len(edits) - before

    # Only paired expiry entries with a matching location ID qualify.
    cooldowns = section(doc, "Cooldowns", True)
    groups = field(cooldowns, "CooldownGroups", True) if cooldowns is not None else None
    if groups is not None:
        names = array(field(groups, "Names"))
        expires = array(field(groups, "ExpireTimes"))
        if len(names) != len(expires):
            raise ValueError("Unpaired cooldown arrays")
        reverse = {ident: alias for alias, ident in targets.items()}
        for name, expiry in zip(names, expires):
            alias = reverse.get(owner(name))
            if alias:
                before = len(edits)
                zero(expiry)
                report[alias] += len(edits) - before
    return sorted(edits), report, groups is not None


def render(raw, edits):
    pieces, pos = [], 0
    for start, end, replacement in edits:
        pieces.extend((raw[pos:start], replacement))
        pos = end
    return b''.join(pieces + [raw[pos:]])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("export", type=Path)
    parser.add_argument("--output", type=Path, help="New JSON path. Default is preview only.")
    choice = parser.add_mutually_exclusive_group(required=True)
    choice.add_argument("--target", choices=[*GANGS, *SITES])
    choice.add_argument("--menu", action="store_true", help="Use last Kerosene selection")
    args = parser.parse_args()
    try:
        scope = args.target
        if args.menu:
            path = Path(os.environ["LOCALAPPDATA"]) / "darner/mods/Kerosene/addons/io.github.rollingkeyboard.robberyreset/reset-v3.txt"
            scope = path.read_text(encoding="ascii").strip()
            if scope not in GANGS and scope not in SITES:
                raise ValueError("Invalid menu selection")
        raw = args.export.read_bytes()
        edits, report, paired = plan(raw, scope)
        print("Changed field counts", report)
        if not paired:
            print("No shared cooldown groups in export. Only enterprise timers checked.")
        if args.output and edits:
            if args.output.suffix.lower() != ".json":
                raise ValueError("Expected new .json output")
            result = render(raw, edits)
            if plan(result, scope)[0]:
                raise ValueError("Verification failed")
            with args.output.open("xb") as out:
                out.write(result)
            print("Created", args.output)
        else:
            print("No file written.")
    except (ValueError, OSError, KeyError) as exc:
        parser.error(str(exc))


if __name__ == "__main__":
    main()
