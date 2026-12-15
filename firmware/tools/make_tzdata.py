#!/usr/bin/env python3
"""make_tzdata.py [-v] [ZONEINFO_DIR]: writes ../src/tzdata.h, the clock's list of time zones.

The list is LIST below: a world-time watch's ring, one place for each hour round the world, west to east, with the
half hours a traveller meets, the zones of North America and of Europe by their own names, UTC and Iceland. Each
entry is a zone of the IANA tz database; its rule is the POSIX TZ string at the end of the zone's compiled file (the
rule the database says holds from now on), turned into numbers here so that the clock only has to compare dates. Run
it again after the operating system's tzdata package has been updated; the default ZONEINFO_DIR is /usr/share/zoneinfo.

Where the database knows better than a zone's rule, the difference goes into the header as well, as spans of time
with their own offset: a law that takes effect on a date, a year in which a country does not follow its own rule.
These are worked out from the first day of the database's year for SPAN_YEARS years; after that such a zone follows
its rule alone until the header is made again.

Every other zone of the database (zone.tab's list, what a phone offers) is in the header too, as a hash of its name
and the entry of the list whose time comes closest to it over ALIAS_YEARS years: that is how a clock that was set to
"Europe/Stockholm" finds PArIS.
"""
import calendar, os, re, sys
from datetime import datetime, timedelta, timezone
from zoneinfo import ZoneInfo

SPAN_YEARS = 12
ALIAS_YEARS = 2

# What the tubes show (in the clock's own spelling: see TUNING.md), the zone, and whether the date is written month
# first there. In the order of the ring: by offset from UTC in winter, west to east.
LIST = [
    ("PAGOPAGO", "Pacific/Pago_Pago", 1),
    ("HOnOLULU", "Pacific/Honolulu", 1),
    ("ALASKA", "America/Anchorage", 1),
    ("PACIFIC", "America/Los_Angeles", 1),
    ("MOUntAIn", "America/Denver", 1),
    ("CEntrAL", "America/Chicago", 1),
    ("EAStErn", "America/New_York", 1),
    ("AtLAntIC", "America/Halifax", 0),
    ("CArACAS", "America/Caracas", 0),
    ("St JOHnS", "America/St_Johns", 0),
    ("rIO", "America/Sao_Paulo", 0),
    ("GrEEnLAnd", "America/Nuuk", 0),
    ("AZOrES", "Atlantic/Azores", 0),
    ("UtC", "UTC", 0),
    ("ICELAnd", "Atlantic/Reykjavik", 0),
    ("LOndOn", "Europe/London", 0),
    ("PArIS", "Europe/Paris", 0),
    ("AtHEnS", "Europe/Athens", 0),
    ("IStAnbUL", "Europe/Istanbul", 0),
    ("dUbAI", "Asia/Dubai", 0),
    ("KArACHI", "Asia/Karachi", 0),
    ("dELHI", "Asia/Kolkata", 0),
    ("dHAKA", "Asia/Dhaka", 0),
    ("bAnGKOK", "Asia/Bangkok", 0),
    ("bEIJInG", "Asia/Shanghai", 0),
    ("tOKYO", "Asia/Tokyo", 0),
    ("AdELAIdE", "Australia/Adelaide", 0),
    ("SYdnEY", "Australia/Sydney", 0),
    ("nOUMEA", "Pacific/Noumea", 0),
    ("AUCKLAnd", "Pacific/Auckland", 0),
]

HERE = os.path.dirname(os.path.abspath(__file__))
ZI = next((a for a in sys.argv[1:] if not a.startswith("-")), "/usr/share/zoneinfo")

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

def name_hash(name):
    """FNV-1a over the name in small letters, as tz::find() works it out"""
    h = 2166136261
    for c in name.lower().encode(): h = ((h ^ c) * 16777619) & 0xFFFFFFFF
    return h

first_year = int(re.match(r"\d{4}", version()).group(0))
rules, rule_text, rows, tables = [], [], [], []
for label, full, month_first in LIST:
    text = footer(full)
    rule = parse(text)
    if rule not in rules: rules.append(rule); rule_text.append(text)
    for a, b, o in spans(full, rule, first_year): tables.append((len(rows), a, b, o, full))
    rows.append((label, full, rules.index(rule), month_first, text))
assert len(rules) < 256 and len(rows) < 128
assert [parse(r[4])[0] for r in rows] == sorted(parse(r[4])[0] for r in rows), "LIST is not in the order of the offsets"
assert len({r[0].upper() for r in rows}) == len(rows) == len({r[1] for r in rows})

# every other zone: the entry of the list that is closest to it, a sample every six hours
start = datetime(first_year, 1, 1, tzinfo=timezone.utc)
samples = [start + timedelta(hours=6 * k) for k in range(ALIAS_YEARS * 366 * 4)]
offsets = lambda name: [int(u.astimezone(ZoneInfo(name)).utcoffset().total_seconds() // 60) for u in samples]
ours = [offsets(r[1]) for r in rows]
aliases = []  # (hash, entry, whether its time differs at all, name)
for line in open(os.path.join(ZI, "zone.tab")):
    if line.startswith("#") or not line.strip(): continue
    name = line.rstrip("\n").split("\t")[2]
    if name in {r[1] for r in rows}: continue
    theirs = offsets(name)
    # the least time off, summed; of two alike, the one that is right more of the year
    miss = [(sum(abs(a - b) for a, b in zip(o, theirs)), sum(a != b for a, b in zip(o, theirs))) for o in ours]
    aliases.append((name_hash(name), miss.index(min(miss)), min(miss)[0] != 0, name))
aliases.sort()
assert len({a[0] for a in aliases} | {name_hash(r[1]) for r in rows}) == len(aliases) + len(rows), "two names with one hash"

out = []
out.append("// The clock's time zones: generated by tools/make_tzdata.py from the IANA tz database %s. Do not edit by hand." % version())
out.append("// %d zones, %d different rules; %d more names that lead to one of them." % (len(rows), len(rules), len(aliases)))
out.append("#pragma once")
out.append("#include <stdint.h>")
out.append("namespace tz {")
out.append('constexpr char VERSION[] = "%s";' % version())
out.append("// Offsets are minutes east of UTC; dst == std means no summer time. Summer time begins on the from day at fromAt")
out.append("// minutes after 00:00 by standard time and ends on the to day at toAt minutes after 00:00 by summer time. A day is")
out.append("// a month, a week (1..4, 5 = the last) and a weekday (0 = Sunday): the POSIX TZ form Mm.w.d.")
out.append("struct Rule { int16_t std, dst; uint8_t fromMonth, fromWeek, fromDay; int16_t fromAt; uint8_t toMonth, toWeek, toDay; int16_t toAt; };")
out.append("// label: what the tubes show; name: the zone in the tz database; flags bit 0: the month comes first in the date")
out.append("struct Zone { const char *label, *name; uint8_t rule, flags; };")
out.append("constexpr int ZONES = %d;" % len(rows))
out.append("const Rule RULE[] = {")
for (std, dst, a, b), text in zip(rules, rule_text):
    out.append("  {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d},  // %s" % (std, dst, *a, *b, text))
out.append("};")
out.append("// in the order the clock offers them: by offset from UTC in winter, west to east")
out.append("const Zone ZONE[ZONES] = {")
hhmm = lambda m: "%s%02d:%02d" % ("-" if m < 0 else "+", abs(m) // 60, abs(m) % 60)
for label, full, rule, flags, text in rows:
    std, dst = rules[rule][:2]
    out.append('  {"%s", "%s", %d, %d},  // UTC%s%s' % (label, full, rule, flags, hhmm(std), "" if dst == std else ", in summer " + hhmm(dst)))
out.append("};")
out.append("// Where the tz database knows better than a zone's rule (a law taking effect on a date, a year off the rule): from")
out.append("// and to are minutes since 2000-01-01 00:00 UTC, offset is minutes east of UTC. Worked out for %d to %d;" % (first_year, first_year + SPAN_YEARS - 1))
out.append("// after that such a zone follows its rule alone until this file is made again.")
out.append("struct Span { uint16_t zone; uint32_t from, to; int16_t offset; };")
out.append("constexpr int SPANS = %d;" % len(tables))
out.append("const Span SPAN[SPANS + 1] = {")
stamp = lambda m: (datetime(2000, 1, 1) + timedelta(minutes=m)).strftime("%Y-%m-%d %H:%M")
for z, a, b, o, full in tables:
    out.append("  {%d, %d, %d, %d},  // %s: %s to %s" % (z, a, b, o, full, stamp(a), stamp(b)))
out.append("  {0xFFFF, 0, 0, 0},  // the end")
out.append("};")
out.append("// The other zones of the tz database (zone.tab), by the FNV-1a hash of their names in small letters, sorted: each")
out.append("// leads to the zone of the list whose time is closest to its own over %d to %d (ALIAS_ZONE, with 0x80 added" % (first_year, first_year + ALIAS_YEARS - 1))
out.append("// where the two differ at some time in those years).")
out.append("constexpr int ALIASES = %d;" % len(aliases))
out.append("const uint32_t ALIAS_HASH[ALIASES] = {")
for k in range(0, len(aliases), 8): out.append("  " + " ".join("0x%08X," % a[0] for a in aliases[k:k + 8]))
out.append("};")
out.append("const uint8_t ALIAS_ZONE[ALIASES] = {")
for k in range(0, len(aliases), 16): out.append("  " + " ".join("0x%02X," % (a[1] | (0x80 if a[2] else 0)) for a in aliases[k:k + 16]))
out.append("};")
out.append("}  // namespace tz")
open(os.path.join(HERE, "..", "src", "tzdata.h"), "w").write("\n".join(out) + "\n")
print("tzdata.h: tz database %s, %d zones, %d rules, %d spans where a table overrides the rule, %d other names (%d of them with the very same time)"
      % (version(), len(rows), len(rules), len(tables), len(aliases), sum(not a[2] for a in aliases)))
if "-v" in sys.argv:
    for h, z, differs, name in sorted(aliases, key=lambda a: (a[1], a[3])): print("%-10s %s %s" % (rows[z][0], "~" if differs else "=", name))
