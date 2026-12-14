#!/usr/bin/env python3
"""make_tzdata.py [ZONEINFO_DIR]: writes ../src/tzdata.h, the clock's list of time zones.

The zones are the ones in the IANA tz database's zone.tab (every country's zones, the list a phone or a computer
offers), plus UTC. Each zone's rule is the POSIX TZ string at the end of its compiled file (the rule the database says
holds from now on), turned into numbers here so that the clock only has to compare dates. Run it again after the
operating system's tzdata package has been updated; the default ZONEINFO_DIR is /usr/share/zoneinfo.

Where the database knows better than a zone's rule, the difference goes into the header as well, as spans of time
with their own offset: a law that takes effect on a date, a year in which a country does not follow its own rule.
These are worked out from the first day of the database's year for SPAN_YEARS years; after that such a zone follows
its rule alone until the header is made again.
"""
import calendar, os, re, sys
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo

SPAN_YEARS = 12

HERE = os.path.dirname(os.path.abspath(__file__))
ZI = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/zoneinfo"
MONTH_FIRST = {"US", "PR", "GU", "VI", "AS", "MP", "UM"}  # the date as 12-24-26, and Christmas on Christmas Day

def version():
    try:
        return re.match(r"# version (\S+)", open(os.path.join(ZI, "tzdata.zi")).readline()).group(1)
    except Exception:
        return "unknown"

def footer(name):
    data = open(os.path.join(ZI, name), "rb").read()
    assert data[:4] == b"TZif" and data[4:5] >= b"2", name
    return data.rstrip(b"\n").rsplit(b"\n", 1)[1].decode()

ABBR = r"(?:<[^>]+>|[A-Za-z]{3,})"
OFF = r"[+-]?\d+(?::\d+(?::\d+)?)?"
def minutes(s, default=None):
    if s is None: return default
    sign = -1 if s.startswith("-") else 1
    p = [int(x) for x in s.lstrip("+-").split(":")]
    assert len(p) < 3 or p[2] == 0, s
    return sign * (p[0] * 60 + (p[1] if len(p) > 1 else 0))

def parse(tz):
    """POSIX TZ -> (std, dst, (m, w, d, t), (m, w, d, t)): offsets in minutes east of UTC, t minutes after 00:00 local"""
    m = re.fullmatch(rf"({ABBR})({OFF})(?:({ABBR})({OFF})?,M(\d+)\.(\d)\.(\d)(?:/({OFF}))?,M(\d+)\.(\d)\.(\d)(?:/({OFF}))?)?", tz)
    assert m, "not a rule this script knows: " + tz
    std = -minutes(m.group(2))
    if not m.group(3): return (std, std, (0, 0, 0, 0), (0, 0, 0, 0))
    dst = -minutes(m.group(4)) if m.group(4) else std + 60
    a = (int(m.group(5)), int(m.group(6)), int(m.group(7)), minutes(m.group(8), 120))
    b = (int(m.group(9)), int(m.group(10)), int(m.group(11)), minutes(m.group(12), 120))
    return (std, dst, a, b)

def rule_changes(rule, year):
    """the moments (UTC) at which a rule changes the offset in a year, as the clock works them out"""
    std, dst, a, b = rule
    if std == dst: return []
    def day(m, w, wd):
        first = (calendar.weekday(year, m, 1) + 1) % 7  # 0 = Sunday
        d = 1 + (wd - first) % 7 + 7 * (w - 1)
        while d > calendar.monthrange(year, m)[1]: d -= 7
        return datetime(year, m, d, tzinfo=timezone.utc)
    return [day(*a[:3]) + timedelta(minutes=a[3] - std), day(*b[:3]) + timedelta(minutes=b[3] - dst)]

def rule_offset(rule, u):
    """minutes east of UTC at the UTC time u, by the rule alone"""
    std, dst, a, b = rule
    if std == dst: return std
    s = u + timedelta(minutes=std)  # standard time; the rule is applied to its year, as the clock does
    on, off = rule_changes(rule, s.year)
    return dst if (on <= u < off if on < off else u >= on or u < off) else std

def spans(name, rule, first_year):
    """[(from, to, offset)]: where the tz database's own answer differs from the rule, in minutes since 2000-01-01 UTC"""
    zone = ZoneInfo(name)
    real = lambda u: int(u.astimezone(zone).utcoffset().total_seconds() // 60)
    start, end = datetime(first_year, 1, 1, tzinfo=timezone.utc), datetime(first_year + SPAN_YEARS, 1, 1, tzinfo=timezone.utc)
    marks = {start, end}
    for y in range(first_year - 1, first_year + SPAN_YEARS + 1): marks.update(rule_changes(rule, y))
    day, off = start, real(start)
    while day < end:  # the database's own changes: found a day at a time, then to the minute
        nxt = day + timedelta(days=1)
        if real(nxt) != off:
            lo, hi = day, nxt
            while hi - lo > timedelta(minutes=1):
                mid = lo + (hi - lo) / 2
                mid -= timedelta(seconds=mid.second, microseconds=mid.microsecond)
                lo, hi = (mid, hi) if real(mid) == off else (lo, mid)
            marks.add(hi)
            off = real(nxt)
        day = nxt
    marks = sorted(m for m in marks if start <= m <= end)
    epoch, out = datetime(2000, 1, 1, tzinfo=timezone.utc), []
    for lo, hi in zip(marks, marks[1:]):
        mid = lo + (hi - lo) / 2
        if real(mid) == rule_offset(rule, mid): continue
        a, b, o = int((lo - epoch).total_seconds() // 60), int((hi - epoch).total_seconds() // 60), real(mid)
        if out and out[-1][1] == a and out[-1][2] == o: out[-1] = (out[-1][0], b, o)
        else: out.append((a, b, o))
    return out

zones = []  # (region, rest of the name, country)
for line in open(os.path.join(ZI, "zone.tab")):
    if line.startswith("#") or not line.strip(): continue
    cc, _, name = line.rstrip("\n").split("\t")[:3]
    region, rest = name.split("/", 1)
    zones.append((region, rest, cc))
zones.append(("UTC", "UTC", ""))
shown = lambda rest: rest.rsplit("/", 1)[-1].replace("_", " ").upper()
zones.sort(key=lambda z: (z[0], shown(z[1])))
regions = sorted({z[0] for z in zones})
seen = set()
for region, rest, _ in zones:
    assert (region, shown(rest)) not in seen, "two zones would show the same name: " + rest
    seen.add((region, shown(rest)))

first_year = int(re.match(r"\d{4}", version()).group(0))
rules, rule_text, rows, tables = [], [], [], []
for region, rest, cc in zones:
    full = "UTC" if region == "UTC" else region + "/" + rest
    text = footer(full)
    rule = parse(text)
    if rule not in rules: rules.append(rule); rule_text.append(text)
    for a, b, o in spans(full, rule, first_year): tables.append((len(rows), a, b, o, full))
    rows.append((rest, regions.index(region), rules.index(rule), int(cc in MONTH_FIRST), text))
assert len(rules) < 256 and len(regions) < 256

out = []
out.append("// The clock's time zones: generated by tools/make_tzdata.py from the IANA tz database %s. Do not edit by hand." % version())
out.append("// %d zones in %d regions (zone.tab's list and UTC), %d different rules." % (len(rows), len(regions), len(rules)))
out.append("#pragma once")
out.append("#include <stdint.h>")
out.append("namespace tz {")
out.append('constexpr char VERSION[] = "%s";' % version())
out.append("// Offsets are minutes east of UTC; dst == std means no summer time. Summer time begins on the from day at fromAt")
out.append("// minutes after 00:00 by standard time and ends on the to day at toAt minutes after 00:00 by summer time. A day is")
out.append("// a month, a week (1..4, 5 = the last) and a weekday (0 = Sunday): the POSIX TZ form Mm.w.d.")
out.append("struct Rule { int16_t std, dst; uint8_t fromMonth, fromWeek, fromDay; int16_t fromAt; uint8_t toMonth, toWeek, toDay; int16_t toAt; };")
out.append("// name: the zone's IANA name without its region; flags bit 0: the month comes first in the date")
out.append("struct Zone { const char *name; uint8_t region, rule, flags; };")
out.append("constexpr int REGIONS = %d, ZONES = %d;" % (len(regions), len(rows)))
out.append("const char *const REGION[REGIONS] = {%s};" % ", ".join('"%s"' % r for r in regions))
first = [next(i for i, r in enumerate(rows) if r[1] == k) for k in range(len(regions))] + [len(rows)]
out.append("const uint16_t REGION_FIRST[REGIONS + 1] = {%s};  // where each region's zones begin in ZONE" % ", ".join(map(str, first)))
out.append("const Rule RULE[] = {")
for (std, dst, a, b), text in zip(rules, rule_text):
    out.append("  {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d},  // %s" % (std, dst, *a, *b, text))
out.append("};")
out.append("// sorted by region, then by the name as the tubes show it (the last part, capitals)")
out.append("const Zone ZONE[ZONES] = {")
for rest, region, rule, flags, text in rows:
    out.append('  {"%s", %d, %d, %d},' % (rest, region, rule, flags))
out.append("};")
out.append("// Where the tz database knows better than a zone's rule (a law taking effect on a date, a year off the rule): from")
out.append("// and to are minutes since 2000-01-01 00:00 UTC, offset is minutes east of UTC. Worked out for %d to %d;" % (first_year, first_year + SPAN_YEARS - 1))
out.append("// after that such a zone follows its rule alone until this file is made again.")
out.append("struct Span { uint16_t zone; uint32_t from, to; int16_t offset; };")
out.append("const Span SPAN[] = {")
stamp = lambda m: (datetime(2000, 1, 1) + timedelta(minutes=m)).strftime("%Y-%m-%d %H:%M")
for z, a, b, o, full in tables:
    out.append("  {%d, %d, %d, %d},  // %s: %s to %s" % (z, a, b, o, full, stamp(a), stamp(b)))
out.append("};")
out.append("}  // namespace tz")
open(os.path.join(HERE, "..", "src", "tzdata.h"), "w").write("\n".join(out) + "\n")
print("tzdata.h: tz database %s, %d zones, %d regions, %d rules, %d spans in %d zones where a table overrides the rule" % (version(), len(rows), len(regions), len(rules), len(tables), len({t[0] for t in tables})))
