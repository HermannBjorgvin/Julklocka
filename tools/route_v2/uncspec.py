"""DRC unconnected items -> maze.py specs NET:A:B. usage: uncspec.py drc.json"""
import sys, json, re
d = json.load(open(sys.argv[1]))
def ep(i):
    s = i["description"]; x, y = round(i["pos"]["x"], 4), round(i["pos"]["y"], 4)
    m = re.match(r"(?:PTH )?[Pp]ad (\S+) \[[^]]*\] of (\S+)", s)
    if m: return f"{m.group(2)}.{m.group(1)}"
    L = re.search(r" on (\S+\.Cu)", s).group(1)
    return f"{x},{y},{L}"
for u in d["unconnected_items"]:
    net = re.search(r"\[([^]]+)\]", u["items"][0]["description"]).group(1)
    print(f"{net}:{ep(u['items'][0])}:{ep(u['items'][1])}")
