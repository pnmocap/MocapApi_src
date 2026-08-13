#!/usr/bin/env python3
"""
Extract shared BVH fields from two log formats into one unified CSV.

Supported input formats:
1) bvh_replay_log.csv
   LocalTime,PacketTimestamp_us,Version,AvatarIndex,AvatarName,FrameIndex,TimecodeType,Timecode

2) rtcn_bvh_frame.log
   [BVH] localTime=... ver=... avatar=[...] frameIndex=... tc_type=... tc=...

Output columns (shared fields only):
    LocalTime,Version,AvatarIndex,FrameIndex,TimecodeType,Timecode

Usage:
    python tools/extract_bvh_common_fields.py <input> [-o <output.csv>] [--format auto|csv|rtcn]
"""

from __future__ import annotations

import argparse
import csv
import os
import re
from typing import Dict, Iterable, List


COMMON_FIELDS = [
    "LocalTime",
    "Version",
    "AvatarIndex",
    "FrameIndex",
    "TimecodeType",
    "Timecode",
]

RTCN_PATTERN = re.compile(
    r"^\[BVH\]\s+"
    r"localTime=(?P<LocalTime>\d{4}-\d{2}-\d{2}\s+\d{2}:\d{2}:\d{2}\.\d+)\s+"
    r"ver=(?P<Version>\S+)\s+"
    r"avatar=\[(?P<AvatarIndex>\d+)\]\s+"
    r".*?"
    r"frameIndex=(?P<FrameIndex>\d+)\s+"
    r"tc_type=(?P<TimecodeType>\S+)\s+"
    r"tc=(?P<Timecode>\S+)\s*$"
)


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Extract shared BVH fields from CSV/log to unified CSV"
    )
    parser.add_argument("input", help="Input file path (CSV or rtcn log)")
    parser.add_argument(
        "-o",
        "--output",
        default=None,
        help="Output CSV path (default: <input>_common.csv)",
    )
    parser.add_argument(
        "--format",
        choices=["auto", "csv", "rtcn"],
        default="auto",
        help="Input format (default: auto)",
    )
    return parser.parse_args()


def detect_format(path: str) -> str:
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for raw_line in f:
            line = raw_line.strip()
            if not line:
                continue
            if line.startswith("[BVH]"):
                return "rtcn"
            if line.startswith("LocalTime,"):
                return "csv"
            break

    _, ext = os.path.splitext(path.lower())
    if ext == ".csv":
        return "csv"
    return "rtcn"


def normalize_csv_row(row: Dict[str, str]) -> Dict[str, str]:
    return {
        "LocalTime": (row.get("LocalTime") or "").strip(),
        "Version": (row.get("Version") or "").strip(),
        "AvatarIndex": (row.get("AvatarIndex") or "").strip(),
        "FrameIndex": (row.get("FrameIndex") or "").strip(),
        "TimecodeType": (row.get("TimecodeType") or "").strip(),
        "Timecode": (row.get("Timecode") or "").strip(),
    }


def parse_csv(path: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    with open(path, "r", encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        missing = [k for k in COMMON_FIELDS if k not in (reader.fieldnames or [])]
        if missing:
            raise ValueError(f"CSV missing required fields: {', '.join(missing)}")
        for row in reader:
            rows.append(normalize_csv_row(row))
    return rows


def parse_rtcn(path: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for idx, raw_line in enumerate(f, start=1):
            line = raw_line.rstrip("\n")
            if not line.strip():
                continue
            m = RTCN_PATTERN.match(line)
            if not m:
                continue
            rows.append({k: v.strip() for k, v in m.groupdict().items()})

    if not rows:
        raise ValueError("No valid BVH rows were parsed from rtcn log")
    return rows


def write_csv(path: str, rows: Iterable[Dict[str, str]]) -> int:
    count = 0
    with open(path, "w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=COMMON_FIELDS)
        writer.writeheader()
        for row in rows:
            writer.writerow({k: row.get(k, "") for k in COMMON_FIELDS})
            count += 1
    return count


def default_output_path(input_path: str) -> str:
    base, _ = os.path.splitext(input_path)
    return base + "_common.csv"


def main() -> None:
    args = parse_args()
    if not os.path.isfile(args.input):
        raise FileNotFoundError(f"Input file not found: {args.input}")

    input_format = detect_format(args.input) if args.format == "auto" else args.format

    if input_format == "csv":
        rows = parse_csv(args.input)
    elif input_format == "rtcn":
        rows = parse_rtcn(args.input)
    else:
        raise ValueError(f"Unsupported format: {input_format}")

    output = args.output or default_output_path(args.input)
    count = write_csv(output, rows)
    print(f"Input format: {input_format}")
    print(f"Rows parsed: {count}")
    print(f"Output: {output}")


if __name__ == "__main__":
    main()
