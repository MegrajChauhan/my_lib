import csv, json, os, random, threading, time, urllib.parse, urllib.request
from concurrent.futures import ThreadPoolExecutor
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

os.chdir(os.path.dirname(os.path.abspath(__file__)))
CFG = json.load(open("config.json"))
L, URLS = CFG["limits"], CFG["stations"]
NET = urllib.request.build_opener(urllib.request.ProxyHandler({}))
lock = threading.Lock()
sim, scenario = False, "normal"

def reset():
    global S, level, reason, calm_since, history, events
    S = {n: {"misses": 0, "seen": None, "rssi": None, "ok": None, "data": {}, "hz": 0} for n in URLS}
    level, reason, calm_since, history, events = 0, "Waiting for stations", None, [], []

def log(msg):
    row = [time.strftime("%Y-%m-%d %H:%M:%S"), "SIM" if sim else "LIVE", msg]
    events.append(row)
    with open("events.csv", "a", newline="") as f:
        csv.writer(f).writerow(row)

def fake(name):
    j = random.uniform(-1, 1)
    if scenario == "lost" and name == "flood":
        return None
    water, slide, rain = scenario == "water", scenario == "slide", scenario == "rain"
    data = {
        "landslide": {"peak_g": 0.4 if slide else 0.01, "tilt_deg": 8 if slide else 0.3,
                      "s_since_shake": 3 if slide else None, "soil_pct": 85 if slide else 40 + j},
        "flood": {"level_cm": 100 + j if water else 30 + j, "rise_cm_per_min": 8 if water else 0},
        "rain": {"wetness_pct": 85 if rain else 10 + j},
        "alert": {"siren": False, "sms": "idle", "level": level},
    }[name]
    return {"id": name, "rssi": -55, "ok": True, "data": data}

def ping(name):
    if sim:
        return fake(name)
    try:
        with NET.open(URLS[name] + "/ping", timeout=CFG["timeout_s"]) as r:
            d = json.load(r)
        return d if d["id"] == name and isinstance(d["data"], dict) else None
    except Exception:
        return None

def hazard(name, d):
    """Level and reason from one station's readings. Missing values raise nothing here."""
    def over(key, limit):
        return isinstance(d.get(key), (int, float)) and d[key] > L[limit]
    if name == "flood":
        if over("level_cm", "level_danger_cm"): return 2, "River above danger height"
        if over("level_cm", "level_watch_cm"): return 1, "River above warning height"
        if over("rise_cm_per_min", "rise_cm_per_min"): return 1, "River rising quickly"
    if name == "landslide":
        t = d.get("s_since_shake")
        moving = (t is not None and t < L["shake_recent_s"]) or over("tilt_deg", "tilt_deg")
        if moving and over("soil_pct", "soil_pct"): return 2, "Ground movement on wet soil"
        if over("soil_pct", "soil_pct"): return 1, "Soil very wet"
    if name == "rain" and over("wetness_pct", "wetness_pct"): return 1, "Heavy rain"
    return 0, ""

def decide():
    found = []
    for n, s in S.items():
        if n != "alert" and s["misses"] == 0:
            found.append(hazard(n, s["data"]))
    danger_elsewhere = any(h[0] >= 1 for h in found)
    for n, s in S.items():
        if s["misses"] >= 3:
            bad = n != "alert" and (s["hz"] >= 1 or danger_elsewhere)
            found.append((2 if bad else 1, n.title() + " station LOST"))
        elif s["misses"] == 0 and (s["ok"] is not True or
                (n == "flood" and s["data"].get("level_cm") is None)):
            found.append((1, n.title() + " sensor fault"))
        elif s["misses"] and s["hz"]:
            found.append((s["hz"], n.title() + " not answering after a warning"))
    return max(found, default=(0, "All readings normal"), key=lambda x: x[0])

def cycle(pool):
    global level, reason, calm_since
    mode = sim
    replies = dict(zip(URLS, pool.map(ping, URLS)))
    with lock:
        if mode != sim:
            return
        now = time.time()
        for n, d in replies.items():
            s = S[n]
            if d is None:
                s["misses"] += 1
                if s["misses"] == 3: log(n + " station lost")
                continue
            if s["misses"] >= 3: log(n + " station restored")
            s.update(misses=0, seen=now, rssi=d.get("rssi"), ok=d.get("ok"), data=d["data"])
            s["hz"] = hazard(n, d["data"])[0]
        if any(s["seen"] is None and s["misses"] < 3 for s in S.values()):
            return  # do not report "normal" before every station is accounted for
        new, why = decide()
        if new >= level:
            if new != level: log("Level %d: %s" % (new, why))
            level, reason, calm_since = new, why, None
        else:
            calm_since = calm_since or now
            if now - calm_since >= 60:
                log("Level lowered to %d: %s" % (new, why))
                level, reason, calm_since = new, why, None
        def val(n, k):
            return S[n]["data"].get(k) if S[n]["misses"] == 0 else None
        history.append([val("flood", "level_cm"), val("flood", "rise_cm_per_min"),
                        val("landslide", "soil_pct"), val("rain", "wetness_pct"),
                        val("landslide", "peak_g")])
        del history[:-int(1800 / CFG["interval_s"])]
        query = urllib.parse.urlencode({"level": level, "reason": reason[:80]})
    if not mode and not sim:
        try:
            NET.open(URLS["alert"] + "/advice?" + query, timeout=CFG["timeout_s"]).close()
        except Exception:
            pass  # a dead alert station shows up as LOST through ping

def loop():
    with ThreadPoolExecutor(len(URLS)) as pool:
        while True:
            start = time.time()
            try:
                cycle(pool)
            except Exception as e:
                print("cycle failed:", e)
            time.sleep(max(0, CFG["interval_s"] - (time.time() - start)))

class Web(BaseHTTPRequestHandler):
    def log_message(self, *a): pass

    def send(self, body, kind="application/json"):
        self.send_response(200)
        self.send_header("Content-Type", kind)
        self.end_headers()
        self.wfile.write(body if isinstance(body, bytes) else body.encode())

    def do_GET(self):
        if self.path == "/":
            self.send(open("index.html", "rb").read(), "text/html; charset=utf-8")
        elif self.path == "/api/state":
            with lock:
                self.send(json.dumps({"level": level, "reason": reason, "sim": sim,
                    "now": time.time(), "stations": S, "history": history,
                    "events": events[-50:], "alert_url": URLS["alert"]}))
        elif self.path == "/events.csv" and os.path.exists("events.csv"):
            self.send(open("events.csv", "rb").read(), "text/csv")
        else:
            self.send_error(404)

    def do_POST(self):
        global sim, scenario
        u = urllib.parse.urlparse(self.path)
        q = dict(urllib.parse.parse_qsl(u.query))
        if u.path != "/api/sim" or self.headers.get("X-Panel") != "1":
            return self.send_error(403)
        with lock:
            on = q.get("on") == "1"
            if on != sim:
                sim = on
                reset()
            scenario = q.get("scenario", "normal")
        self.send("{}")

reset()
threading.Thread(target=loop, daemon=True).start()
print("Control panel: http://localhost:%d" % CFG["port"])
ThreadingHTTPServer((CFG["host"], CFG["port"]), Web).serve_forever()
