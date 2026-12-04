"""Dump backtraces of all threads of a running process with frida. usage: fr_stacks.py PID"""
import sys, frida

pid = int(sys.argv[1])
js = r"""
const out = [];
Process.enumerateThreads().forEach(t => {
  let bt = [];
  try {
    bt = Thread.backtrace(t.context, Backtracer.ACCURATE).slice(0, 14).map(a => {
      const m = Process.findModuleByAddress(a);
      return m ? (m.name + '+0x' + a.sub(m.base).toString(16)) : a.toString();
    });
  } catch (e) { bt = ['ERR ' + e]; }
  out.push({tid: t.id, state: t.state, bt: bt});
});
send(out);
"""
sess = frida.attach(pid)
script = sess.create_script(js)
res = []
script.on("message", lambda m, d: res.append(m))
script.load()
import time
for _ in range(50):
    if res:
        break
    time.sleep(0.2)
for m in res:
    if m["type"] == "send":
        for t in m["payload"]:
            bt = t["bt"]
            # skip pure idle workers
            if any("Game64.exe+0x5246f0" == b.lower() for b in bt) and len(bt) < 8:
                continue
            print("tid", t["tid"], t["state"])
            for b in bt:
                print("    ", b)
    else:
        print(m)
sess.detach()
