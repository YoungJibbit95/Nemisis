"""Join Vulkan first-pixel-out reports to the host-tick window of a real match."""
import argparse
import csv
import json
from collections import Counter
from pathlib import Path

from report_match_series import timing


def analyze(run):
    summary = json.loads((run / "summary.json").read_text(encoding="utf-8"))
    if summary["status"] != "complete":
        raise ValueError("The host and the graphical client must complete the measured workload")
    with (run / "cpu.csv").open(encoding="utf-8", newline="") as stream:
        submissions = [int(row["submitted"]) for row in csv.DictReader(stream)]
    if not submissions or submissions != list(range(submissions[0], submissions[-1] + 1)):
        raise ValueError("The measured window must contain consecutive submission IDs")

    with (run / "client.log").open(encoding="utf-8", errors="replace") as log:
        records = csv.DictReader(line.removeprefix("present_timing,") for line in log
                                 if line.startswith("present_timing,"))
        by_submission = {}
        for row in records:
            key = int(row["submitted"])
            if submissions[0] <= key <= submissions[-1]:
                if key in by_submission:
                    raise ValueError(f"Duplicate presentation record for submission {key}")
                by_submission[key] = row
    if not by_submission:
        raise ValueError("No native presentation capture overlaps this match window")

    status = Counter()
    intervals = []
    known_intervals = []
    large_gaps = []
    previous = None
    unknown_since_previous = False
    discontinuities = repeated_timestamps = 0
    for key in submissions:
        row = by_submission.get(key)
        outcome = row["status"] if row else "unreported"
        status[outcome] += 1
        if outcome != "first_pixel_out":
            # A positive interval across an unknown row is only spacing between
            # observed reports. Another frame might also have reached the display.
            if outcome != "dropped":
                unknown_since_previous = True
            continue
        if row["stage"] not in ("first_pixel_out", "4"):
            raise ValueError(f"Unexpected stage for first-pixel-out submission {key}")
        domain = tuple(row[name] for name in ("swapchain_epoch", "time_domain", "time_domain_id", "domain_epoch"))
        timestamp = int(row["time_ns"])
        if timestamp <= 0:
            raise ValueError(f"Zero first-pixel-out timestamp for submission {key}")
        if previous:
            old_domain, old_time, old_submission = previous
            if domain != old_domain or timestamp < old_time:
                discontinuities += 1
            elif timestamp == old_time:
                repeated_timestamps += 1
                continue
            else:
                delta_ms = (timestamp - old_time) / 1e6
                intervals.append(delta_ms)
                if delta_ms > 1500 / 165:
                    large_gaps.append({"from_submission": old_submission, "to_submission": key,
                                       "ms": delta_ms, "unknown_between": unknown_since_previous})
                if not unknown_since_previous:
                    known_intervals.append(delta_ms)
        previous = (domain, timestamp, key)
        unknown_since_previous = False
    return {
        "run": summary["run"], "present_mode": summary["present_mode_actual"],
        "first_submission": submissions[0], "last_submission": submissions[-1],
        "submissions": len(submissions), "status": dict(status), "domain_or_time_discontinuities": discontinuities,
        "repeated_timestamps_in_domain": repeated_timestamps,
        "observed_first_pixel_out_interval_ms": timing(intervals),
        "interval_ms_with_no_unknown_intervening_submission": timing(known_intervals),
        "observed_intervals_longer_than_1_5_refreshes_at_165_hz": len(large_gaps),
        "large_gaps": large_gaps,
        "scope": "Spacing between distinct first-pixel-out timestamps in one stable Vulkan time domain. "
                 "Gaps across unknown reports may include other displayed frames. Panel response is unmeasured.",
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path, help="One completed profile_match.py run directory")
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.write_text(json.dumps(analyze(args.run), indent=2) + "\n", encoding="utf-8")
