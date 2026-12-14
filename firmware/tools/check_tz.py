#!/usr/bin/env python3
"""sim tz | check_tz.py : the clock's zone rules against the tz database on this computer (Python's zoneinfo).

For every zone it compares the offset from UTC at 00:00 UTC of every day of the twelve years from 2026, and a quarter
of an hour before and at each change the clock makes. Build the simulator first (see ../sim/sim.cpp).
"""
import sys
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo
UTC = timezone.utc
zones, name = {}, None
for line in sys.stdin:
    if line.startswith("  "):
        d, t, off = line.split()
        zones[name][1].append((datetime.strptime(d + " " + t, "%Y-%m-%d %H:%M").replace(tzinfo=UTC), int(off)))
    else:
        name, off = line.split()
        zones[name] = (int(off), [])
bad = 0
for name, (first, changes) in zones.items():
    z = ZoneInfo(name)
    real = lambda u: int(u.astimezone(z).utcoffset().total_seconds() // 60)
    wrong = []
    off, k, day = first, 0, datetime(2026, 1, 1, tzinfo=UTC)
    for _ in range(12 * 365):
        while k < len(changes) and changes[k][0] <= day: off = changes[k][1]; k += 1
        if real(day) != off: wrong.append("%s: clock %+d, tz database %+d" % (day.date(), off, real(day)))
        day += timedelta(days=1)
    before = first
    for at, to in changes:
        if real(at) != to or real(at - timedelta(minutes=15)) != before:
            wrong.append("change at %s UTC to %+d: tz database has %+d before and %+d after" % (at.strftime("%Y-%m-%d %H:%M"), to, real(at - timedelta(minutes=15)), real(at)))
        before = to
    if wrong:
        bad += 1
        print(name, len(wrong), "differences, the first:", wrong[0])
print("%d zones checked against %s, %d differ" % (len(zones), ZoneInfo.__module__, bad))
sys.exit(1 if bad else 0)
