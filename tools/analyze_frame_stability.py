"""
Frame stability analyzer for BVH logs.
Supports:
1) CSV: bvh_replay_log.csv
2) Text log: rtcn_bvh_frame.log

Analyzes inter-frame intervals of LocalTime, FrameIndex gaps, and Timecode.
Usage: python analyze_frame_stability.py [input_file]
"""
import sys
import csv
import datetime
import statistics
import re
import os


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

def parse_localtime(s):
    return datetime.datetime.strptime(s, "%Y-%m-%d %H:%M:%S.%f")

def parse_timecode(s):
    """
    Parse supported timecode strings into total milliseconds.
    Supported:
    - SYS style: HH:MM:SS.mmm
    - SMPTE style: HH:MM:SS:FF [@sub]
    """
    s = s.strip()

    # SYS style
    if "." in s:
        h, m, rest = s.split(":")
        sec, ms = rest.split(".")
        return int(h) * 3600000 + int(m) * 60000 + int(sec) * 1000 + int(ms)

    # SMPTE style, ignore frame/subframe parts for coarse stability comparison
    # e.g. "04:00:36:42 @3" -> use 04:00:36
    main_part = s.split("@")[0].strip()
    h, m, sec, _ff = main_part.split(":")
    return int(h) * 3600000 + int(m) * 60000 + int(sec) * 1000

def load_csv(path):
    rows = []
    with open(path, newline="", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row_index, row in enumerate(reader, start=2):
            row["__line_num"] = row_index
            rows.append(row)
    return rows


def load_rtcn_log(path):
    rows = []
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for line_num, line in enumerate(f, start=1):
            line = line.strip()
            if not line:
                continue
            m = RTCN_PATTERN.match(line)
            if not m:
                continue
            row = m.groupdict()
            row["__line_num"] = line_num
            rows.append(row)
    return rows


def detect_format(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            if line.startswith("[BVH]"):
                return "rtcn"
            if line.startswith("LocalTime,"):
                return "csv"
            break

    if path.lower().endswith(".csv"):
        return "csv"
    return "rtcn"


def load_input(path):
    fmt = detect_format(path)
    if fmt == "csv":
        return load_csv(path), fmt
    return load_rtcn_log(path), fmt

def compute_diffs(rows):
    local_time_diffs_ms = []   # LocalTime delta between consecutive frames (ms)
    frame_index_gaps = []      # FrameIndex[i+1] - FrameIndex[i]  (should be 1)
    timecode_diffs_ms = []     # Timecode delta (ms)

    for i in range(1, len(rows)):
        prev, cur = rows[i - 1], rows[i]

        # LocalTime
        try:
            t0 = parse_localtime(prev["LocalTime"])
            t1 = parse_localtime(cur["LocalTime"])
            dt_ms = (t1 - t0).total_seconds() * 1000
            local_time_diffs_ms.append(dt_ms)
        except Exception:
            local_time_diffs_ms.append(None)

        # FrameIndex
        try:
            gap = int(cur["FrameIndex"]) - int(prev["FrameIndex"])
            frame_index_gaps.append(gap)
        except Exception:
            frame_index_gaps.append(None)

        # Timecode (only when both rows have same TimecodeType)
        try:
            if prev["TimecodeType"] == cur["TimecodeType"]:
                tc0 = parse_timecode(prev["Timecode"])
                tc1 = parse_timecode(cur["Timecode"])
                diff = tc1 - tc0
                # handle hour wrap
                if diff < -1800000:
                    diff += 3600000
                timecode_diffs_ms.append(diff)
            else:
                timecode_diffs_ms.append(None)
        except Exception:
            timecode_diffs_ms.append(None)

    return local_time_diffs_ms, frame_index_gaps, timecode_diffs_ms

def print_stats(label, values):
    valid = [v for v in values if v is not None]
    if not valid:
        print(f"  {label}: no data")
        return
    mean = statistics.mean(valid)
    stdev = statistics.stdev(valid) if len(valid) > 1 else 0
    mn, mx = min(valid), max(valid)
    print(f"  {label}: mean={mean:.3f}  stdev={stdev:.3f}  min={mn:.3f}  max={mx:.3f}  count={len(valid)}")


def format_row_for_output(row, fmt):
    if fmt == "csv":
        fields = [
            "LocalTime",
            "PacketTimestamp_us",
            "Version",
            "AvatarIndex",
            "AvatarName",
            "FrameIndex",
            "TimecodeType",
            "Timecode",
        ]
        return ",".join(str(row.get(field, "")) for field in fields)

    fields = [
        "LocalTime",
        "Version",
        "AvatarIndex",
        "FrameIndex",
        "TimecodeType",
        "Timecode",
    ]
    return ",".join(str(row.get(field, "")) for field in fields)


def get_frame_index_anomalies(rows, frame_index_gaps):
    anomalies = []
    for i, gap in enumerate(frame_index_gaps, start=1):
        if gap is None or gap == 1:
            continue
        try:
            prev_frame = int(rows[i - 1]["FrameIndex"])
            cur_frame = int(rows[i]["FrameIndex"])
        except Exception:
            prev_frame = rows[i - 1].get("FrameIndex")
            cur_frame = rows[i].get("FrameIndex")
        anomalies.append(
            {
                "seq_idx": i + 1,
                "prev_frame": prev_frame,
                "cur_frame": cur_frame,
                "gap": gap,
                "prev_row": rows[i - 1],
                "cur_row": rows[i],
            }
        )
    return anomalies


def prepare_matplotlib_backend():
    import matplotlib

    requested_backend = os.environ.get("MPLBACKEND", "").strip()
    if requested_backend:
        matplotlib.use(requested_backend, force=True)
        return matplotlib, ("agg" not in requested_backend.lower())

    candidates = [
        ("TkAgg", "tkinter"),
        ("QtAgg", "PySide6"),
        ("Qt5Agg", "PyQt5"),
        ("WXAgg", "wx"),
    ]
    for backend, module_name in candidates:
        try:
            __import__(module_name)
            matplotlib.use(backend, force=True)
            return matplotlib, True
        except Exception:
            continue

    matplotlib.use("Agg", force=True)
    return matplotlib, False

def plot(local_time_diffs, frame_index_gaps, timecode_diffs, rows, csv_path):
    try:
        matplotlib, interactive = prepare_matplotlib_backend()
        import matplotlib.pyplot as plt
    except ImportError:
        print("\nmatplotlib not found — skipping plot. Install with: pip install matplotlib")
        return

    # x-axis: FrameIndex of the minuend row (rows[i], i=1..N-1)
    frame_nums = []
    for i in range(1, len(rows)):
        try:
            frame_nums.append(int(rows[i]["FrameIndex"]))
        except Exception:
            frame_nums.append(i)
    valid_mask = lambda lst: [(i, v) for i, v in zip(frame_nums, lst) if v is not None]

    from matplotlib.ticker import MaxNLocator, FuncFormatter

    fig, axes = plt.subplots(3, 1, figsize=(14, 10), sharex=True)
    fig.suptitle("Frame Stability Analysis", fontsize=14)

    # --- LocalTime delta ---
    ax = axes[0]
    pairs = valid_mask(local_time_diffs)
    if pairs:
        xs, ys = zip(*pairs)
        valid = [v for v in local_time_diffs if v is not None]
        mean = statistics.mean(valid)
        ax.scatter(xs, ys, s=4, color="steelblue", label="LocalTime delta (ms)")
        ax.axhline(mean, color="red", linestyle="--", linewidth=1, label=f"mean={mean:.2f} ms")
        ax.set_ylabel("ms")
        ax.set_title("LocalTime Inter-frame Interval")
        ax.legend(fontsize=8)
        ax.grid(True, alpha=0.3)

    # --- FrameIndex gap ---
    ax = axes[1]
    pairs = valid_mask(frame_index_gaps)
    if pairs:
        xs, ys = zip(*pairs)
        ax.scatter(xs, ys, s=4, color="darkorange", label="FrameIndex gap")
        ax.axhline(1, color="red", linestyle="--", linewidth=1, label="expected=1")
        ax.set_ylabel("frames")
        ax.set_title("FrameIndex Gap (should be 1)")
        ax.legend(fontsize=8)
        ax.grid(True, alpha=0.3)

    # --- Timecode delta ---
    ax = axes[2]
    pairs = valid_mask(timecode_diffs)
    if pairs:
        xs, ys = zip(*pairs)
        valid = [v for v in timecode_diffs if v is not None]
        mean = statistics.mean(valid)
        ax.scatter(xs, ys, s=4, color="seagreen", label="Timecode delta (ms)")
        ax.axhline(mean, color="red", linestyle="--", linewidth=1, label=f"mean={mean:.2f} ms")
        ax.set_ylabel("ms")
        ax.set_title("Timecode Inter-frame Interval")
        ax.legend(fontsize=8)
        ax.grid(True, alpha=0.3)

    ax.set_xlabel("FrameIndex")
    ax.xaxis.set_major_locator(MaxNLocator(integer=True))
    ax.xaxis.set_major_formatter(FuncFormatter(lambda x, _: f"{int(x)}"))

    plt.tight_layout()

    import os
    out_path = os.path.splitext(os.path.abspath(csv_path))[0] + "_stability.png"
    plt.savefig(out_path, dpi=150)
    print(f"\nPlot saved: {out_path}")

    if interactive:
        plt.show()

def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "bvh_replay_log.csv"
    print(f"Loading: {path}")
    rows, fmt = load_input(path)
    print(f"Detected format: {fmt}")
    print(f"Total rows: {len(rows)}")
    if len(rows) < 2:
        print("Not enough data.")
        return

    local_time_diffs, frame_index_gaps, timecode_diffs = compute_diffs(rows)

    print("\n=== Statistics ===")
    print_stats("LocalTime delta (ms)", local_time_diffs)
    print_stats("FrameIndex gap", frame_index_gaps)
    print_stats("Timecode delta (ms)", timecode_diffs)

    # Report anomalies
    anomalies = get_frame_index_anomalies(rows, frame_index_gaps)
    if anomalies:
        print(f"\n  WARNING: {len(anomalies)} frame(s) with FrameIndex gap != 1")
        if len(anomalies) > 200:
            displayed_anomalies = anomalies[:20]
            print("    showing first 20 anomalies only")
        else:
            displayed_anomalies = anomalies

        for anomaly in displayed_anomalies:
            seq_idx = anomaly["seq_idx"]
            prev_frame = anomaly["prev_frame"]
            cur_frame = anomaly["cur_frame"]
            gap = anomaly["gap"]
            prev_row = anomaly["prev_row"]
            cur_row = anomaly["cur_row"]
            print(f"    seq={seq_idx}  prev={prev_frame}  cur={cur_frame}  gap={gap}")
            print(f"      line={prev_row.get('__line_num', '?')}  {format_row_for_output(prev_row, fmt)}")
            print(f"      line={cur_row.get('__line_num', '?')}  {format_row_for_output(cur_row, fmt)}")
    else:
        print("\n  FrameIndex: all consecutive gaps = 1 (no missing frames)")

    plot(local_time_diffs, frame_index_gaps, timecode_diffs, rows, path)

if __name__ == "__main__":
    main()
