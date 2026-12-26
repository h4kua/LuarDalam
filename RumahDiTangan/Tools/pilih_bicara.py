"""Menilai rasa tiap kalimat bersuara (jelas, hidup, nadanya cocok), lalu merekam ulang yang jelek beberapa kali dan mengambil yang terbaik.

Jalankan dengan Python di alat-suara, sesudah buat_bicara.py:
    ../../alat-suara/venv/Scripts/python pilih_bicara.py ukur              -> nilai semua kalimat ke Tools/rekaman/nilai.json, dan daftar yang terjelek
    ../../alat-suara/venv/Scripts/python pilih_bicara.py ulang [batas] [n] [Tokoh,Tokoh] -> kalimat yang nilainya di atas batas diucapkan n kali, disimpan di Saved/Bicara.
                                                                               Tokoh yang disebut direkam ulang semuanya, dipakai kalau suara acuannya diganti
    ../../alat-suara/venv/Scripts/python pilih_bicara.py pilih             -> semua percobaan dinilai. Yang menang menggantikan S_vo_<id>.wav kalau memang lebih baik

Nilai 0 berarti bagus, makin besar makin jelek. Kejelasan diukur dengan bertanya ke Whisper seberapa mungkin naskahnya terucap di rekaman itu.
Sesudah pilih: rapikan_jeda.py, buat_bibir.py, kompilasi, dan unreal/_1.py.
"""
import difflib
import glob
import json
import os
import re
import shutil
import sys
import time
import zlib

import numpy as np

from buat_bicara import CAST, HOME, MOOD, OUT, REF, Ear, Voice, bring_back, NOTE, letters, load, spoken, thin, tidy, wanted, apart

from rapikan_jeda import rhythm

TAKES = os.path.join(OUT, "..", "..", "Saved", "Bicara")
RESULT = os.path.join(HOME, "nilai.json")
# Kalimat contoh tiap tokoh dan suasana. Pengucap meneruskan contoh ini, jadi irama dan lagunya ikut.
# Petunjuk berupa kata ("cheerful, bouncy") pernah dipakai dan membuat Kirana bicara patah-patah: 2,6 potongan per kalimat, dibanding 1,3 dengan cara ini.
LEAD = os.path.join(REF, "suasana.json")


def track(x, rate=16000):
    """Nada dasar tiap 10 milidetik (0 = tidak bersuara) dan kerasnya."""
    size, step = 736, 160
    if len(x) < size + step:
        x = np.pad(x, (0, size + step - len(x)))
    frames = np.lib.stride_tricks.sliding_window_view(x, size)[::step].astype(np.float64)
    frames = frames - frames.mean(1, keepdims=True)
    loud = np.sqrt((frames ** 2).mean(1))
    window = np.hanning(size)
    same = np.fft.irfft(np.abs(np.fft.rfft(frames * window, size * 2)) ** 2)[:, :size]
    # Dibagi kemiripan jendelanya sendiri, supaya nada rendah tidak dirugikan dan tidak lompat satu oktaf.
    own = np.fft.irfft(np.abs(np.fft.rfft(window, size * 2)) ** 2)[:size]
    low, high = rate // 480, rate // 65
    ratio = same[:, low:high] / own[low:high] / (same[:, :1] / own[0] + 1e-12)
    peak = ratio.max(1)
    # Puncak pertama yang hampir setinggi puncak tertinggi: itu periodenya, yang lain kelipatannya.
    first = (ratio > 0.88 * peak[:, None]).argmax(1)
    best = np.array([a + int(np.argmax(row[a:a + 12])) for a, row in zip(first, ratio)])
    tone = np.where((peak > 0.55) & (loud > 0.08 * loud.max()), rate / (best + low), 0.0)
    return tone, loud


def shape(x, said):
    """Ukuran irama: nada tengah, naik turunnya, arah nada di ujung, laju suku kata, dan jeda terpanjang di tengah."""
    tone, loud = track(x)
    voiced = tone[tone > 0]
    if len(voiced) < 5:
        return dict(nada=0.0, gerak=0.0, ujung=0.0, laju=0.0, jeda=0.0, panjang=len(x) / 16000)
    middle = float(np.median(voiced))
    semi = 12 * np.log2(voiced / middle)
    semi = semi[np.abs(semi) < 14]
    quiet, longest, run = loud < 0.05 * loud.max(), 0, 0
    on = np.nonzero(~quiet)[0]
    for q in quiet[on[0]:on[-1]]:
        run = run + 1 if q else 0
        longest = max(longest, run)
    talk = max(1, int((~quiet).sum())) / 100
    tail = semi[-22:]
    before = semi[-60:-22] if len(semi) > 40 else semi[:max(1, len(semi) // 2)]
    beats = len(re.findall(r"[aiueo]+", spoken(said).lower())) or 1
    return dict(nada=middle, gerak=float(np.percentile(semi, 90) - np.percentile(semi, 10)), ujung=float(np.percentile(tail, 75) - np.median(before)), laju=beats / talk, jeda=longest / 100, panjang=len(x) / 16000)


def likely(ear, sounds, texts):
    """Rata-rata log peluang tiap potongan kata naskah, dan potongan yang paling diragukan."""
    torch, out = ear.torch, []
    with torch.inference_mode():
        mel = ear.mel(sounds, sampling_rate=16000, return_tensors="pt").input_features.half().cuda()
        rows = [ear.start + ear.words.encode(" " + t, add_special_tokens=False).ids + [ear.end] for t in texts]
        wide = max(map(len, rows))
        feed = torch.tensor([r + [ear.end] * (wide - len(r)) for r in rows]).cuda()
        logits = ear.model(input_features=mel, decoder_input_ids=feed).logits.float().log_softmax(-1)
        for i, r in enumerate(rows):
            at = torch.arange(len(ear.start) - 1, len(r) - 2)
            p = logits[i, at, torch.tensor(r[len(ear.start):-1]).cuda()].cpu().numpy()
            out.append((float(p.mean()), float(np.sort(p)[:max(1, len(p) // 5)].mean())))
    return out


def bare(who, said):
    return re.sub(r"^KUKU\w+[!.,]*\s*", "", said) or "Pagi!" if who == "Pak Jago" else said


def measure(ear, jobs):
    """jobs: (kunci, tokoh, suasana, naskah, berkas). Hasilnya kunci -> ukuran."""
    found = {}
    for at in range(0, len(jobs), 12):
        some = jobs[at:at + 12]
        sounds = []
        for _, who, _, said, path in some:
            x = thin(*load(path))
            # Kokok ayam di depan kalimat Pak Jago bukan bagian dari ucapannya.
            sounds.append(x[int(len(x) * 0.45):] if who == "Pak Jago" and said.startswith("KUKU") else x)
        texts = [spoken(bare(who, said)) for _, who, _, said, _ in some]
        for job, x, text, heard, (mean, worst) in zip(some, sounds, texts, ear.hear(sounds), likely(ear, sounds, texts)):
            found[job[0]] = dict(shape(x, text), siapa=job[1], suasana=job[2], naskah=job[3], dengar=heard, salah=apart(text, heard), yakin=mean, ragu=worst, potong=len(rhythm(*load(job[4]), job[3])["potong"]))
        if at % 240 == 228:
            print(at + 12, "dari", len(jobs), flush=True)
    return found


def plain(word):
    """Ejaan disamakan dengan bunyinya, karena Whisper menulis nggak, gak, dan enggak semaunya."""
    for a, b in (("ngg", "g"), ("gg", "g"), ("ks", "x"), ("kh", "h"), ("dh", "d"), ("y", "i"), ("w", "u")):
        word = word.replace(a, b)
    word = re.sub(r"(?<=[aiueo])h(?=[aiueo])", "", re.sub(r"(.)\1+", r"\1", word))
    return word.rstrip("hk") or word


def lost(said, heard):
    """Kata di naskah yang tidak terdengar sama sekali, dicari berurutan."""
    split = lambda text: re.sub(r"[^a-z ]", " ", spoken(text).lower()).split()
    whole, out, at = "".join(plain(w) for w in split(heard)), [], 0
    for raw in split(said):
        word, best, after = plain(raw), 0.0, at
        if len(word) < 2:
            continue
        for size in range(max(2, len(word) - 1), len(word) + 2):
            for start in range(max(0, at - 6), min(len(whole), at + 22) - size + 1):
                close = difflib.SequenceMatcher(None, word, whole[start:start + size]).ratio()
                if close > best:
                    best, after = close, start + size
        if best < 0.62:
            out.append(raw)
        else:
            at = after
    return out


def usual(found):
    """Kebiasaan tiap tokoh: nada suara acuannya dan laju tengahnya."""
    table = {}
    for who in CAST:
        mine = [m for m in found.values() if m["siapa"] == who and m["nada"] > 0 and len(m["naskah"]) > 12]
        if mine:
            table[who] = (shape(thin(*load(os.path.join(REF, f"{who.replace(' ', '')}.wav"))), CAST[who][2])["nada"], float(np.median([m["laju"] for m in mine])))
    return table


# Nada tengah yang wajar dibanding biasanya, dalam setengah nada: paling rendah dan paling tinggi.
RANGE = {"biasa": (-3.5, 3.5), "marah": (-2.0, 6.5), "kaget": (-1.0, 8.0), "senang": (-2.5, 5.5), "sedih": (-5.5, 1.5)}


def judge(m, habit):
    """Nilai jeleknya dan sebabnya."""
    why, count = {}, len(letters(m["naskah"]))
    short = count < 12
    why["tidak jelas"] = max(0.0, -m["yakin"] - 1.0) * (0.5 if short else 1.0) + max(0.0, m["salah"] - 0.08) * (0.6 if short else 2.5)
    gone = lost(bare(m["siapa"], m["naskah"]), m["dengar"])
    if not gone and m["salah"] < 0.09:
        # Semua katanya tertulis benar. Whisper hanya ragu soal ejaannya (tahu atau tau), bukan soal bunyinya.
        why["tidak jelas"] *= 0.2
    why["kata hilang"] = (0.25 if short else 0.5) * len(gone)
    why["ada kata kabur"] = (0.07 if gone or m["salah"] >= 0.09 else 0.02) * max(0.0, -m["ragu"] - 4.5)
    if m["nada"] <= 0:
        why["nada"] = 0.5
        return sum(why.values()), why
    tone, pace = habit[m["siapa"]]
    off, (low, high) = 12 * np.log2(m["nada"] / tone), RANGE[m["suasana"]]
    why["nada meleset"] = 0.28 * max(0.0, low - off, off - high)
    if not short:
        why["datar"] = 0.22 * max(0.0, (4.2 if m["suasana"] == "sedih" else 5.5) - m["gerak"])
        slow, fast = (0.55, 1.2) if m["suasana"] == "sedih" else (0.72, 1.4)
        why["terseret"] = 3.0 * max(0.0, slow - m["laju"] / pace)
        why["terburu"] = 2.0 * max(0.0, m["laju"] / pace - fast)
    pauses = len(re.findall(r"[.!?,]\s", m["naskah"]))
    why["jeda aneh"] = 1.5 * max(0.0, m["jeda"] - (1.1 if "..." in m["naskah"] else 0.75 if pauses else 0.3))
    # Jeda di tengah frasa bisa dibuang rapikan_jeda.py, tetapi nadanya terlanjur mulai lagi di tiap kata, seperti membaca daftar.
    why["patah-patah"] = 0.3 * m.get("potong", 0)
    if m["naskah"].rstrip().endswith("?") and not re.search(r"\b(apa|siapa|mana|kapan|kenapa|gimana|berapa|ngapain|apaan)\b[^.!?]*\?$", m["naskah"].lower()):
        why["tanya tidak naik"] = 0.14 * max(0.0, 1.0 - m["ujung"])
    return float(sum(why.values())), {k: round(float(v), 2) for k, v in why.items() if v > 0.05}


def leads(found):
    """Contoh yang mengalir untuk tiap tokoh dan suasana, disalin ke rekaman/acuan supaya tidak ikut berganti."""
    have = json.load(open(LEAD, encoding="utf-8")) if os.path.exists(LEAD) else {}
    for who in CAST:
        for mood in MOOD:
            key, good = f"{who.replace(' ', '')}_{mood}", []
            if key in have:
                continue
            for name, m in found.items():
                path = os.path.join(OUT, f"S_vo_{name}.wav")
                if m["siapa"] != who or m["suasana"] != mood or not 24 < len(m["naskah"]) < 85 or m["salah"] > 0.05 or m["naskah"].startswith("KUKU") or not os.path.exists(path):
                    continue
                flow = rhythm(*load(path), m["naskah"])
                # Contoh yang isinya kata lepas ("Panci. Panci. Panci lagi.") mengajari bicara terpotong, jadi dipilih yang frasanya panjang.
                if not flow["potong"] and not flow["lepas"]:
                    good.append((m["nilai"] - 0.04 * min(m["gerak"], 12) + 0.12 * max(0.0, 16 - len(letters(m["naskah"])) / (flow["tanda"] + 1)), name, path))
            if good:
                _, name, path = min(good)
                shutil.copy(path, os.path.join(REF, f"suasana_{key}.wav"))
                have[key] = spoken(found[name]["naskah"])
    json.dump(have, open(LEAD, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    return have


def gauge():
    todo, _ = wanted()
    jobs = [(name, who, mood, said, os.path.join(OUT, f"S_vo_{name}.wav")) for name, (who, mood, said, _) in todo.items()]
    found = measure(Ear(), [j for j in jobs if os.path.exists(j[4])])
    habit = usual(found)
    for m in found.values():
        m["nilai"], m["sebab"] = judge(m, habit)
    json.dump({"biasa": habit, "kalimat": found}, open(RESULT, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    order = sorted(found.items(), key=lambda one: -one[1]["nilai"])
    values = np.array([m["nilai"] for m in found.values()])
    print({w: (round(a), round(b, 1)) for w, (a, b) in habit.items()})
    print("nilai tengah %.2f" % np.median(values), {b: int((values > b).sum()) for b in (0.25, 0.5, 0.75, 1.0, 1.5, 2.0)})
    reasons = {}
    for m in found.values():
        for k in m["sebab"]:
            reasons[k] = reasons.get(k, 0) + 1
    print(reasons)
    for name, m in order[:45]:
        print(f"{m['nilai']:.2f} {m['siapa']}/{m['suasana']} {m['sebab']} | {m['naskah']} | {m['dengar']}")


def retake(limit, times, everyone):
    os.makedirs(TAKES, exist_ok=True)
    json.dump(everyone, open(os.path.join(TAKES, "semua.json"), "w", encoding="utf-8"))
    found = json.load(open(RESULT, encoding="utf-8"))["kalimat"]
    habit = usual(found)
    for m in found.values():
        m["nilai"], m["sebab"] = judge(m, habit)
        # Kirana paling banyak bicara dan paling sering ditegur pemilik game, jadi batasnya separuh.
        m["nilai"] *= 2.0 if m["siapa"] == "Kirana" else 1.0
    jobs = sorted(((m["siapa"], name, m) for name, m in found.items() if m["nilai"] > limit or m["siapa"] in everyone), key=lambda one: one[:2])
    print(len(jobs), "kalimat diulang", times, "kali", flush=True)
    memo = os.path.join(TAKES, "coba.json")
    tried = json.load(open(memo, encoding="utf-8")) if os.path.exists(memo) else {}
    example = leads(found)
    voice, began = Voice(), time.time()
    for count, (who, name, m) in enumerate(jobs):
        text, lead = bare(who, m["naskah"]), None
        if text != m["naskah"]:
            raw, rate = load(os.path.join(OUT, "S_kokok.wav"))
            lead = np.interp(np.arange(int(len(raw) * voice.rate / rate)) * rate / voice.rate, np.arange(len(raw)), raw)
        # Percobaan putaran sebelumnya tidak diulang dengan benih yang sama.
        first = tried.get(name, 0)
        tried[name] = first + times
        for k in range(first, first + times):
            path = os.path.join(TAKES, f"{name}_{k}.wav")
            if os.path.exists(path):
                continue
            ref, key = os.path.join(REF, f"{who.replace(' ', '')}.wav"), f"{who.replace(' ', '')}_{m['suasana']}"
            # Tiap percobaan keempat memakai acuan utamanya, untuk kalimat yang tidak cocok dengan contoh suasananya.
            start = (os.path.join(REF, f"suasana_{key}.wav"), example[key]) if key in example and k % 4 != 3 else (ref, CAST[who][2])
            sound = voice.say(spoken(text), zlib.crc32(f"{name}-{k}".encode()) % (1 << 30), ref, 2.0, start)
            tidy(sound, voice.rate, path, lead)
        if count % 20 == 19 or count == len(jobs) - 1:
            print(f"{count + 1}/{len(jobs)} dalam {(time.time() - began) / 60:.1f} menit", flush=True)
            json.dump(tried, open(memo, "w", encoding="utf-8"))


def choose():
    whole = json.load(open(RESULT, encoding="utf-8"))
    everyone = json.load(open(os.path.join(TAKES, "semua.json"), encoding="utf-8"))
    found, habit = whole["kalimat"], usual(whole["kalimat"])
    jobs = []
    for path in sorted(glob.glob(os.path.join(TAKES, "*_*.wav"))):
        name, k = os.path.basename(path)[:-4].rsplit("_", 1)
        if name in found and k.isdigit():
            m = found[name]
            jobs.append((f"{name}_{k}", m["siapa"], m["suasana"], m["naskah"], path))
    tries, best, note = measure(Ear(), jobs), {}, bring_back()
    for key, m in tries.items():
        m["nilai"], m["sebab"] = judge(m, habit)
        name = key.rsplit("_", 1)[0]
        if name not in best or m["nilai"] < best[name][1]["nilai"]:
            best[name] = (key, m)
    won, before, after = 0, [], []
    for name, (key, m) in best.items():
        before.append(judge(found[name], habit)[0])
        found[name]["nilai"] = before[-1]
        # Suara acuannya diganti berarti rekaman lamanya dari "orang" lain, jadi selalu ditukar.
        if m["siapa"] in everyone or m["nilai"] < found[name]["nilai"] - 0.05:
            os.replace(os.path.join(TAKES, key + ".wav"), os.path.join(OUT, f"S_vo_{name}.wav"))
            found[name], won = m, won + 1
            note[name] = dict(note.get(name, {}), alat="voxcpm2", salah=round(m["salah"], 3), dengar=m["dengar"], nada=round(m["nada"]), ulang=False, dipilih=True, jeda=False)
        after.append(found[name]["nilai"])
    for path in glob.glob(os.path.join(TAKES, "*.wav")):
        os.remove(path)
    json.dump(note, open(NOTE, "w", encoding="utf-8"))
    whole["biasa"] = habit
    json.dump(whole, open(RESULT, "w", encoding="utf-8"), ensure_ascii=False, indent=0)
    print(f"{won} dari {len(best)} kalimat diganti. Nilai rata-rata {np.mean(before):.2f} menjadi {np.mean(after):.2f}")
    for name, m in sorted(found.items(), key=lambda one: -one[1]["nilai"])[:25]:
        print(f"{m['nilai']:.2f} {m['siapa']}/{m['suasana']} {m['sebab']} | {m['naskah']} | {m['dengar']}")


if __name__ == "__main__":
    word = sys.argv[1] if len(sys.argv) > 1 else "ukur"
    if word == "ulang":
        retake(float(sys.argv[2]) if len(sys.argv) > 2 else 0.5, int(sys.argv[3]) if len(sys.argv) > 3 else 6, sys.argv[4].split(",") if len(sys.argv) > 4 else [])
    else:
        {"ukur": gauge, "pilih": choose}[word]()
