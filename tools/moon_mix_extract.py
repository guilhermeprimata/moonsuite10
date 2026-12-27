#!/usr/bin/env python3
"""
MOONSUITE 10 — USB MIDI Mix Log & Hardware Telemetry Extractor + Style Analyzer
Zero external pip dependencies on Windows (uses native winmm.dll via ctypes)!

Usage:
  python moon_mix_extract.py              # Dump full log from FM-1 -> JSON + CSV + Markdown Report
  python moon_mix_extract.py --ping       # Read live CPU / Peak / XRUN / SRAM / Event count
  python moon_mix_extract.py --clear      # Clear the 32 KiB Flash log on FM-1 after backup
  python moon_mix_extract.py --list       # List available Windows MIDI ports
"""
import argparse
import ctypes
import csv
import datetime
import json
import os
import struct
import sys
import time
from collections import Counter, defaultdict

SLOTS = [
    "MoonTechno", "MoonHouse", "MoonDnB", "MoonAmbient", "MoonAcid",
    "MoonHop", "MoonTrap", "MoonDub", "MoonWave", "MoonChip"
]
EVT_TYPES = {
    0x01: "SLOT_ENTER", 0x02: "MUTE_TOGGLE", 0x03: "VOL_CHANGE",
    0x04: "FX_CHANGE",  0x05: "CHOP_KEY",    0x06: "VARIATION",
    0x07: "AUTOMIX",    0x08: "PLAY_TOGGLE", 0x09: "PERF_SNAP",
    0x0A: "SYS_HEALTH", 0x0B: "BPM_SWING"
}
FX_NAMES = ["flt_mix", "flt_cutoff", "sat_mix", "sat_drive", "dly_mix", "dly_fb", "rev_mix", "rev_decay"]
TRK_NAMES = ["T1:DRUMS", "T2:BASS", "T3:MID", "T4:HI"]

def unpack_7bit(data: bytes) -> bytes:
    out = bytearray()
    i = 0
    n = len(data)
    while i < n:
        msb = data[i]; i += 1
        for j in range(7):
            if i >= n: break
            b = data[i] | (0x80 if (msb & (1 << j)) else 0)
            out.append(b)
            i += 1
    return bytes(out)

# ---------------- Native Windows WinMM MIDI I/O (zero dependencies!) ----------------
if os.name != "nt":
    raise SystemExit("This zero-dependency WinMM script runs on Windows. On Linux/macOS open moon_log_extractor.html in Chrome/Edge!")

winmm = ctypes.windll.winmm
CALLBACK_FUNCTION = 0x00030000
MIM_LONGDATA = 0x3C4
MHDR_DONE = 0x00000001

class MIDIINCAPS(ctypes.Structure):
    _fields_ = [("wMid", ctypes.c_uint16), ("wPid", ctypes.c_uint16),
                ("vDriverVersion", ctypes.c_uint32), ("szPname", ctypes.c_wchar * 32),
                ("dwSupport", ctypes.c_uint32)]

class MIDIOUTCAPS(ctypes.Structure):
    _fields_ = [("wMid", ctypes.c_uint16), ("wPid", ctypes.c_uint16),
                ("vDriverVersion", ctypes.c_uint32), ("szPname", ctypes.c_wchar * 32),
                ("wTechnology", ctypes.c_uint16), ("wVoices", ctypes.c_uint16),
                ("wNotes", ctypes.c_uint16), ("wChannelMask", ctypes.c_uint16),
                ("dwSupport", ctypes.c_uint32)]

class MIDIHDR(ctypes.Structure):
    _fields_ = [("lpData", ctypes.c_char_p), ("dwBufferLength", ctypes.c_uint32),
                ("dwBytesRecorded", ctypes.c_uint32), ("dwUser", ctypes.c_void_p),
                ("dwFlags", ctypes.c_uint32), ("lpNext", ctypes.c_void_p),
                ("reserved", ctypes.c_void_p), ("dwOffset", ctypes.c_uint32),
                ("dwReserved", ctypes.c_void_p * 8)]

def list_ports():
    ins, outs = [], []
    for i in range(winmm.midiInGetNumDevs()):
        c = MIDIINCAPS()
        if winmm.midiInGetDevCapsW(i, ctypes.byref(c), ctypes.sizeof(c)) == 0:
            ins.append((i, c.szPname))
    for i in range(winmm.midiOutGetNumDevs()):
        c = MIDIOUTCAPS()
        if winmm.midiOutGetDevCapsW(i, ctypes.byref(c), ctypes.sizeof(c)) == 0:
            outs.append((i, c.szPname))
    return ins, outs

def find_fm1_ports(match="MOON"):
    ins, outs = list_ports()
    in_id = next((i for i, n in ins if match.lower() in n.lower() or "fm-1" in n.lower() or "primata" in n.lower()), None)
    out_id = next((i for i, n in outs if match.lower() in n.lower() or "fm-1" in n.lower() or "primata" in n.lower()), None)
    return in_id, out_id, ins, outs

def exchange_sysex(in_id, out_id, cmd_bytes: bytes, wait_end_tag: bytes, timeout_s=8.0):
    received = []
    done_flag = [False]
    h_in = ctypes.c_void_p()
    h_out = ctypes.c_void_p()

    MIDIINPROC = ctypes.WINFUNCTYPE(None, ctypes.c_void_p, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p)
    bufs = [ctypes.create_string_buffer(256) for _ in range(16)]
    hdrs = []

    def cb(hmidi, wmsg, dwinst, dwparam1, dwparam2):
        if wmsg == MIM_LONGDATA and dwparam1:
            hdr = ctypes.cast(dwparam1, ctypes.POINTER(MIDIHDR)).contents
            if hdr.dwBytesRecorded > 0:
                pkt = ctypes.string_at(hdr.lpData, hdr.dwBytesRecorded)
                if pkt.startswith(b"\xF0\x7DML") and pkt.endswith(b"\xF7"):
                    received.append(pkt)
                    if pkt[4:5] == wait_end_tag:
                        done_flag[0] = True
            hdr.dwBytesRecorded = 0
            winmm.midiInAddBuffer(h_in, dwparam1, ctypes.sizeof(MIDIHDR))

    cb_ref = MIDIINPROC(cb)
    assert winmm.midiInOpen(ctypes.byref(h_in), in_id, cb_ref, 0, CALLBACK_FUNCTION) == 0, "Failed to open MIDI In"
    assert winmm.midiOutOpen(ctypes.byref(h_out), out_id, 0, 0, 0) == 0, "Failed to open MIDI Out"

    try:
        for b in bufs:
            h = MIDIHDR()
            h.lpData = ctypes.cast(b, ctypes.c_char_p)
            h.dwBufferLength = len(b)
            winmm.midiInPrepareHeader(h_in, ctypes.byref(h), ctypes.sizeof(h))
            winmm.midiInAddBuffer(h_in, ctypes.byref(h), ctypes.sizeof(h))
            hdrs.append(h)
        winmm.midiInStart(h_in)

        out_buf = ctypes.create_string_buffer(cmd_bytes, len(cmd_bytes))
        oh = MIDIHDR()
        oh.lpData = ctypes.cast(out_buf, ctypes.c_char_p)
        oh.dwBufferLength = len(cmd_bytes)
        winmm.midiOutPrepareHeader(h_out, ctypes.byref(oh), ctypes.sizeof(oh))
        winmm.midiOutLongMsg(h_out, ctypes.byref(oh), ctypes.sizeof(oh))

        t0 = time.time()
        while not done_flag[0] and (time.time() - t0) < timeout_s:
            time.sleep(0.02)

        winmm.midiOutUnprepareHeader(h_out, ctypes.byref(oh), ctypes.sizeof(oh))
    finally:
        winmm.midiInStop(h_in)
        winmm.midiInReset(h_in)
        for h in hdrs:
            winmm.midiInUnprepareHeader(h_in, ctypes.byref(h), ctypes.sizeof(h))
        winmm.midiInClose(h_in)
        winmm.midiOutClose(h_out)
    return received

def decode_dump(pkts):
    header = {}
    events = []
    for p in pkts:
        tag = chr(p[4])
        if tag == 'H' and len(p) >= 16:
            header = {
                "proto_ver": p[5],
                "total_events_reported": (p[6] << 7) | p[7],
                "sram_used_kb": p[8] | (p[9] << 7),
                "cpu_cur_pct": p[10],
                "cpu_peak_pct": p[11],
                "audio_xruns": p[12],
                "midi_drops": p[13],
                "write_sector": p[14],
            }
        elif tag == 'D' and len(p) >= 9:
            cnt = p[6]
            raw = unpack_7bit(p[7:-1])
            for k in range(cnt):
                off = k * 8
                if off + 8 > len(raw): break
                bar, slot_step, etype, a, b, c, flags = struct.unpack("<HBBBBBB", raw[off:off+8])
                slot = (slot_step >> 4) & 0x0F
                step = slot_step & 0x0F
                events.append({
                    "bar": bar,
                    "bar_in_16": (bar % 16) + 1,
                    "step": step,
                    "slot_id": slot,
                    "engine": SLOTS[slot] if slot < len(SLOTS) else f"slot_{slot}",
                    "type": EVT_TYPES.get(etype, f"0x{etype:02x}"),
                    "a": a, "b": b, "c": c,
                    "auto_mode": bool(flags & 1),
                    "playing": bool(flags & 2),
                    "fx_active_mask": (flags >> 2) & 0x0F,
                })
    return header, events

def build_report(header, events):
    lines = ["# MOONSUITE 10 — Mix Style & Hardware Telemetry Report", ""]
    lines.append("## 1. Hardware Telemetry Snapshot")
    lines.append(f"- **SRAM Used:** {header.get('sram_used_kb', '?')} KiB / 432 KiB")
    lines.append(f"- **CPU Current / Peak:** {header.get('cpu_cur_pct', '?')}% / {header.get('cpu_peak_pct', '?')}%")
    lines.append(f"- **Audio XRUNs:** {header.get('audio_xruns', '?')} | **MIDI Drops:** {header.get('midi_drops', '?')}")
    lines.append(f"- **Total Extracted Events:** {len(events)} (reported: {header.get('total_events_reported', '?')})")
    lines.append("")

    # Per-engine hardware CPU & XRUN telemetry
    perf_by_eng = defaultdict(list)
    for e in events:
        if e["type"] == "PERF_SNAP":
            perf_by_eng[e["engine"]].append((e["a"], e["b"], e["c"]))
    if perf_by_eng:
        lines.append("## 2. Per-Engine Real FM-1 CPU & XRUN Telemetry")
        lines.append("| Engine | Samples | Avg CPU% | Max CPU% | Total XRUN Delta |")
        lines.append("| :--- | :---: | :---: | :---: | :---: |")
        for eng, rows in sorted(perf_by_eng.items()):
            avg_c = sum(r[0] for r in rows) / len(rows)
            max_c = max(r[1] for r in rows)
            xruns = sum(r[2] for r in rows)
            lines.append(f"| {eng} | {len(rows)} | {avg_c:.1f}% | {max_c}% | {xruns} |")
        lines.append("")

    # Manual mixing actions only (auto_mode == False)
    manual = [e for e in events if not e["auto_mode"] and e["type"] in ("MUTE_TOGGLE", "VOL_CHANGE", "FX_CHANGE", "CHOP_KEY", "VARIATION")]
    lines.append(f"## 3. Global Manual Mixing Profile ({len(manual)} manual gestures)")
    bar_hist = Counter(e["bar_in_16"] for e in manual)
    if bar_hist:
        top_bars = ", ".join(f"Bar {b} ({n}x)" for b, n in bar_hist.most_common(6))
        lines.append(f"- **Most active bars in 16-bar phrase:** {top_bars}")
    mute_trks = Counter((TRK_NAMES[e["a"] % 4], "MUTE" if e["b"] else "UNMUTE") for e in manual if e["type"] == "MUTE_TOGGLE")
    if mute_trks:
        lines.append("- **Mute/Unmute frequency:** " + ", ".join(f"{t} {act}={n}" for (t, act), n in mute_trks.most_common(8)))
    fx_used = Counter(FX_NAMES[e["a"] % 8] for e in manual if e["type"] == "FX_CHANGE")
    if fx_used:
        lines.append("- **Most tweaked FX:** " + ", ".join(f"{k}={v}" for k, v in fx_used.most_common(6)))
    chops = Counter(e["a"] for e in manual if e["type"] == "CHOP_KEY" and e["b"] == 1)
    if chops:
        lines.append("- **Top CHOP keys pressed:** " + ", ".join(f"Key#{k} ({v}x)" for k, v in chops.most_common(8)))
    lines.append("")

    lines.append("## 4. Per-Style Breakdown (Manual Mixing)")
    by_eng = defaultdict(list)
    for e in manual:
        by_eng[e["engine"]].append(e)
    for eng, evs in sorted(by_eng.items()):
        c_types = Counter(e["type"] for e in evs)
        summary = ", ".join(f"{k}:{v}" for k, v in c_types.most_common())
        lines.append(f"- **{eng}** ({len(evs)} actions): {summary}")
    return "\n".join(lines) + "\n"

def main():
    ap = argparse.ArgumentParser(description="Extract Mix Log & Hardware Telemetry from M-VAVE FM-1 MOONSUITE 10")
    ap.add_argument("--list", action="store_true", help="List Windows MIDI ports")
    ap.add_argument("--ping", action="store_true", help="Live hardware telemetry ping")
    ap.add_argument("--clear", action="store_true", help="Erase Mix Log Flash sectors on FM-1")
    ap.add_argument("--out", default=".", help="Output directory for JSON/CSV/Markdown report")
    args = ap.parse_args()

    if args.list:
        ins, outs = list_ports()
        print("MIDI IN:", ins)
        print("MIDI OUT:", outs)
        return

    in_id, out_id, ins, outs = find_fm1_ports()
    if in_id is None or out_id is None:
        print("FM-1 MOONSUITE10 USB MIDI port not found!")
        print("Available IN :", ins)
        print("Available OUT:", outs)
        sys.exit(1)

    print(f"Connected to FM-1 MIDI IN #{in_id} / OUT #{out_id}")

    if args.ping:
        pkts = exchange_sysex(in_id, out_id, b"\xF0\x7DMLP\x01\xF7", b"H", timeout_s=3.0)
        hdr, _ = decode_dump(pkts)
        print(json.dumps(hdr, indent=2))
        return

    if args.clear:
        pkts = exchange_sysex(in_id, out_id, b"\xF0\x7DMLC\x01\xF7", b"K", timeout_s=4.0)
        print("Clear ACK:", [list(p) for p in pkts])
        return

    print("Requesting full Mix Log & Telemetry dump from FM-1...")
    pkts = exchange_sysex(in_id, out_id, b"\xF0\x7DMLR\x01\xF7", b"E", timeout_s=12.0)
    header, events = decode_dump(pkts)
    ts = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    os.makedirs(args.out, exist_ok=True)
    jpath = os.path.join(args.out, f"moon_mixlog_{ts}.json")
    cpath = os.path.join(args.out, f"moon_mixlog_{ts}.csv")
    mpath = os.path.join(args.out, f"moon_mixreport_{ts}.md")

    with open(jpath, "w", encoding="utf-8") as f:
        json.dump({"header": header, "events": events}, f, indent=2)
    with open(cpath, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=["bar","bar_in_16","step","slot_id","engine","type","a","b","c","auto_mode","playing","fx_active_mask"])
        w.writeheader()
        w.writerows(events)
    rep = build_report(header, events)
    with open(mpath, "w", encoding="utf-8") as f:
        f.write(rep)

    print(rep)
    print(f"Saved:\n  {jpath}\n  {cpath}\n  {mpath}")

if __name__ == "__main__":
    main()
