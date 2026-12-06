"""Tiny MCP stdio client for konnect. usage: mcp.py calls.json  (list of [tool, args]) ; prints results"""
import json, subprocess, sys, os
p = subprocess.Popen(["/home/hermann/.local/bin/konnect"], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                     stderr=open(os.environ.get("MCPLOG","/dev/null"),"a"), text=True, bufsize=1,
                     cwd=os.environ.get("MCPCWD","/home/hermann/Documents/iv3-clock"))
nid = 0
def rpc(method, params=None, notify=False):
    global nid
    msg = {"jsonrpc":"2.0","method":method}
    if params is not None: msg["params"]=params
    if not notify:
        nid += 1; msg["id"]=nid
    p.stdin.write(json.dumps(msg)+"\n"); p.stdin.flush()
    if notify: return None
    while True:
        line = p.stdout.readline()
        if not line: raise SystemExit("server closed")
        r = json.loads(line)
        if r.get("id")==nid: return r
rpc("initialize",{"protocolVersion":"2025-03-26","capabilities":{},"clientInfo":{"name":"cli","version":"1"}})
rpc("notifications/initialized",notify=True)
calls = json.load(open(sys.argv[1])) if sys.argv[1] != "-" else json.load(sys.stdin)
for c in calls:
    if c[0]=="__schema":
        r = rpc("tools/list",{})
        for t in r["result"]["tools"]:
            if t["name"] in c[1]: print("##", t["name"], t.get("description","")); print(json.dumps(t["inputSchema"]))
        continue
    if c[0]=="__list":
        r = rpc("tools/list",{})
        for t in r["result"]["tools"]:
            if len(c)>1 and c[1]=="full": print(json.dumps(t))
            else: print(t["name"], "-", t.get("description","")[:150].replace("\n"," "))
        continue
    r = rpc("tools/call",{"name":c[0],"arguments":c[1] if len(c)>1 else {}})
    if "error" in r: print("ERROR", c[0], json.dumps(r["error"])[:2000]); continue
    out = "\n".join(x.get("text","") for x in r["result"].get("content",[]))
    lim = int(os.environ.get("MCPLIM","4000"))
    print(f"=== {c[0]} {'(isError)' if r['result'].get('isError') else ''}\n{out[:lim]}")
p.stdin.close()
