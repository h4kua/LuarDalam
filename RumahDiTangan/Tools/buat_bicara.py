"""Mengucapkan semua dialog dengan suara tiap tokoh memakai VoxCPM2 (Apache-2.0), dijalankan di laptop ini tanpa mengirim apa pun ke luar.

Jalankan dengan Python di alat-suara, bukan Python biasa:
    ../../alat-suara/venv/Scripts/python buat_bicara.py acuan [Tokoh]  -> beberapa calon suara tiap tokoh di Tools/rekaman/acuan, yang terbaik dipilih
    ../../alat-suara/venv/Scripts/python buat_bicara.py                -> kalimat yang belum punya suara ke Tools/suara/S_vo_<id>.wav, yang sudah hilang dari naskah dihapus
    ../../alat-suara/venv/Scripts/python buat_bicara.py periksa        -> mendengarkan ulang dengan Whisper. Yang tidak jelas ditandai supaya diulang
    ../../alat-suara/venv/Scripts/python buat_bicara.py seru           -> seruan pendek (loncat, kaget, bergumam) dengan suara yang sama
    ../../alat-suara/venv/Scripts/python buat_bicara.py contoh         -> satu berkas contoh tiap tokoh di Tools/rekaman

Tambahkan kata inggris di belakangnya untuk suara Inggris: berkasnya S_en_<id>.wav, catatannya bicara_en.json, kalimatnya dari inggris/dialog.txt.
Id-nya tetap dari kalimat Indonesianya. Suara tiap tokoh ditiru dari acuan yang sama, jadi orangnya tetap orang yang sama.

Urutannya: acuan sekali saja, lalu kalimat dan periksa bergantian sampai tidak ada yang ditandai. Sesudah itu buat_bibir.py, kompilasi, dan impor.
Suara tiap tokoh ditiru dari satu klip acuannya, jadi warna suaranya tetap sama di semua kalimat. Suasananya diatur per kalimat.
Kalau Tools/rekaman/<id>.* ada (rekaman orang sungguhan), kalimat itu dilewati: rekaman selalu menang.
"""
import glob
import json
import os
import re
import subprocess
import sys
import time
import wave
import zlib

import numpy as np

from buat_suara_tokoh import HERE, HOME, script

OUT = os.path.join(HERE, "suara")
REF = os.path.join(HOME, "acuan")
ENGLISH = "inggris" in sys.argv
ARGS = [word for word in sys.argv[1:] if word != "inggris"]
PRE = "S_en_" if ENGLISH else "S_vo_"
NOTE = os.path.join(HOME, "bicara_en.json" if ENGLISH else "bicara.json")
MODEL = os.path.join(HERE, "..", "..", "alat-suara", "VoxCPM2")
RATE = 44100

# Gambaran suaranya, rentang nada dasar yang dicari (Hz), dan kalimat acuannya: panjang dan mengobrol, supaya iramanya irama orang mengobrol.
CAST = {
    "Damar": ("A young Indonesian man in his late twenties, low warm relaxed voice, a little tired, dry sense of humor, speaks casually as if chatting with his younger sister at home", (90, 150),
              "Iya, iya, sebentar. Ini juga lagi dicari. Tadi kayaknya kutaruh di dekat pintu, deh. Kamu sih, ngajak ngobrol terus."),
    # Sengaja kekanakan dan lucu, sekitar 314 Hz. Pemilik game sudah membandingkan dan memilih yang ini, jadi jangan direndahkan.
    "Kirana": ("A lively Indonesian woman of twenty, bright clear youthful voice, playful and quick, expressive everyday conversation, teasing her older brother", (280, 350),
               "Dam, sini deh, lihat! Lucu banget, kan? Eh, jangan dipegang dulu. Kamu tuh ya, dari dulu nggak pernah sabaran."),
    "Pak Jago": ("An old Indonesian man with a thin nasal raspy comical voice, sly and grumpy but fond of children, like a village storyteller", (120, 230),
                 "Lha, kalian ini. Tiap pagi aku teriak di atas genteng, yang bangun cuma tetangga. Ya sudah, sini, kuceritain pelan-pelan."),
    "Nenek": ("A gentle Indonesian grandmother in her late seventies, soft warm slightly trembling voice, slow and loving", (150, 240),
              "Kalau sudah pulang, makan dulu, ya. Nasinya masih hangat, di bawah tudung saji. Jangan lupa lampunya dimatikan."),
    "Kakek": ("An Indonesian grandfather in his seventies, deep hoarse gruff voice, stubborn, few words, slow", (75, 135),
              "Jangan dipinjam. Sudah dibilang, ini perkakas, bukan mainan. Ya sudah, ambil saja, tapi nanti dikembalikan."),
    "Bu Minah": ("An Indonesian woman in her fifties who runs a food stall, low mature full voice, slightly raspy, motherly and chatty, not high pitched", (165, 235),
                 "Eh, ayo mampir dulu! Lodehnya baru mateng, nih. Kamu kok kurusan, sih? Udah makan belum? Duduk, duduk, Ibu ambilin."),
    "Ucup": ("A ten year old Indonesian village boy, high childish voice, excited and curious, a bit cheeky", (230, 380),
             "Mas, Mas! Lihat, layanganku udah tinggi banget! Kemarin putus, nyangkut di pohon mangga. Sekarang udah kusambung lagi."),
    "Pak Darto": ("An Indonesian night watchman in his sixties, low gravelly sleepy voice, pompous and official but kind hearted", (80, 145),
                  "Selamat malam. Ini siapa, malam-malam begini masih di luar? Saya catat dulu, ya. Nama, alamat, sama keperluannya apa."),
}
MOOD = {"biasa": "natural casual conversation", "marah": "annoyed, raised voice", "kaget": "surprised, startled", "senang": "happy, smiling voice, playful", "sedih": "quiet, sad, holding back"}
# Kokoknya diambil dari rekaman ayam, bukan diucapkan.
CROW = r"(?:KUKU\w+|COCK-A-DOODLE-DOO)[!.,]*\s*"
ONES = "nol satu dua tiga empat lima enam tujuh delapan sembilan sepuluh sebelas".split()


def number(n):
    if ENGLISH:
        return str(n)
    if n < 12:
        return ONES[n]
    if n < 20:
        return ONES[n - 10] + " belas"
    if n < 100:
        return ONES[n // 10] + " puluh" + (" " + ONES[n % 10] if n % 10 else "")
    if n < 200:
        return "seratus" + (" " + number(n - 100) if n > 100 else "")
    return ONES[n // 100] + " ratus" + (" " + number(n % 100) if n % 100 else "") if n < 1000 else " ".join(ONES[int(c)] for c in str(n))


# Nama Indonesia ditulis menurut bunyinya, karena pengucapnya membaca seperti orang Inggris.
NAMES = {r"\bUcup": "Oochoop", r"\bMbok Jum": "Embock Joom", r"\bMbok\b": "Embock", r"\bBu Minah": "Boo Meenah", r"\bPak\b": "Pahk", r"\bKiii+r": "Keeer"}


def spoken(text):
    """Yang diucapkan: angka jadi kata, huruf besar yang berteriak jadi biasa, dan titik-titik pembuka dibuang."""
    text = re.sub(r"\d+", lambda m: number(int(m.group())), text)
    text = re.sub(r"\b[A-Z]{2,}\b", lambda m: m.group().lower(), text).replace("&", "and" if ENGLISH else "dan")
    text = re.sub(r"^[.\s]+", "", text).strip()
    for name, sound in NAMES.items() if ENGLISH else ():
        text = re.sub(name, sound, text)
    return text[:1].upper() + text[1:]


def letters(text):
    return re.sub(r"[^a-z]", "", spoken(text).lower())


def pitch(sound, rate):
    """Nada dasar tengah, dari kemiripan suara dengan dirinya sendiri yang digeser."""
    size, found = int(rate * 0.046), []
    top = np.max(np.abs(sound)) + 1e-9
    for at in range(0, len(sound) - size, size // 2):
        x = sound[at:at + size] - np.mean(sound[at:at + size])
        if np.sqrt(np.mean(x ** 2)) < 0.06 * top:
            continue
        spectrum = np.fft.rfft(x * np.hanning(size), size * 2)
        same = np.fft.irfft(np.abs(spectrum) ** 2)[:size]
        low, high = int(rate / 450), int(rate / 65)
        best = low + int(np.argmax(same[low:high]))
        if same[best] > 0.45 * same[0]:
            found.append(rate / best)
    return float(np.median(found)) if found else 0.0


class Voice:
    def __init__(self):
        import torch
        from voxcpm import VoxCPM
        self.torch = torch
        self.model = VoxCPM.from_pretrained(os.path.abspath(MODEL), load_denoiser=False, optimize=False, local_files_only=True)
        self.rate = self.model.tts_model.sample_rate
        print(f"memori {torch.cuda.memory_allocated() / 1e9:.1f} GB", flush=True)

    def say(self, text, seed, ref=None, cfg=2.0, start=(None, None)):
        """start: rekaman contoh dan tulisannya. Pengucap meneruskannya, jadi iramanya ikut."""
        self.torch.manual_seed(seed)
        np.random.seed(seed % (1 << 31))
        return np.asarray(self.model.generate(text=text, reference_wav_path=ref, prompt_wav_path=start[0], prompt_text=start[1], cfg_value=cfg, inference_timesteps=10), float).ravel()


def save(path, sound, rate):
    top = np.max(np.abs(sound)) + 1e-9
    with wave.open(path, "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(rate)
        file.writeframes((sound / max(top, 1.0) * 32767).astype("<i2").tobytes())


def load(path):
    with wave.open(path, "rb") as file:
        raw = np.frombuffer(file.readframes(file.getnframes()), "<i2").astype(float).reshape(-1, file.getnchannels()).mean(1) / 32768
        return raw, file.getframerate()


def tidy(sound, rate, path, lead=None):
    """Diam di kedua ujung dibuang, kerasnya disamakan, dan ujungnya dihaluskan."""
    loud = np.convolve(np.abs(sound), np.ones(int(rate * 0.02)) / int(rate * 0.02), "same")
    on = np.nonzero(loud > 0.022 * loud.max())[0]
    sound = sound[max(0, on[0] - int(0.03 * rate)):on[-1] + int(0.09 * rate)]
    ramp = int(0.012 * rate)
    sound[:ramp] *= np.linspace(0, 1, ramp)
    sound[-ramp * 3:] *= np.linspace(1, 0, ramp * 3)
    hot = np.abs(sound) > 0.05 * np.max(np.abs(sound))
    sound = sound / (np.sqrt(np.mean(sound[hot] ** 2)) + 1e-9) * 0.16
    sound = np.where(np.abs(sound) > 0.6, np.sign(sound) * (0.6 + 0.35 * np.tanh((np.abs(sound) - 0.6) / 0.35)), sound)
    if lead is not None:
        sound = np.concatenate([lead / np.max(np.abs(lead)) * 0.6, np.zeros(int(0.12 * rate)), sound])
    rough = path + ".tmp.wav"
    save(rough, sound, rate)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", rough, "-af", "highpass=f=60", "-ac", "1", "-ar", str(RATE), path], check=True)
    os.remove(rough)


class Ear:
    """Whisper dari bobot faster-whisper yang sudah ada di laptop, dibaca tanpa mengunduh apa pun."""

    def __init__(self):
        import struct

        import torch
        from tokenizers import Tokenizer
        from transformers import WhisperConfig, WhisperFeatureExtractor, WhisperForConditionalGeneration
        # Dikenali dari ukurannya: bobotnya yang terbesar, lalu kamusnya. Folder snapshots bisa kosong kalau simpanannya pernah dipindah.
        hub = os.path.join(os.environ.get("HF_HOME", os.path.expanduser("~/.cache/huggingface")), "hub")
        weights, words = sorted(glob.glob(os.path.join(hub, "models--Systran--faster-whisper-medium", "blobs", "*")), key=os.path.getsize, reverse=True)[:2]
        with open(weights, "rb") as file:
            data = file.read()
        at = 0

        def take(kind):
            nonlocal at
            value = struct.unpack_from("<" + kind, data, at)[0]
            at += struct.calcsize(kind)
            return value

        def name():
            nonlocal at
            long = take("H")
            text = data[at:at + long - 1].decode()
            at += long
            return text
        take("I"), name(), take("I")
        have = {}
        for _ in range(take("I")):
            title, rank = name(), take("B")
            shape = [take("I") for _ in range(rank)]
            kind, size = take("B"), take("I")
            have[title] = torch.from_numpy(np.frombuffer(data, {0: "<f4", 1: "i1", 2: "<i2", 3: "<i4", 4: "<f2"}[kind], size // {0: 4, 1: 1, 2: 2, 3: 4, 4: 2}[kind], at).reshape(shape).copy())
            at += size
        for _ in range(take("I")):
            alias, real = name(), name()
            have[alias] = have[real]
        self.names = {k: tuple(v.shape) for k, v in have.items()}
        wide, deep = 1024, 24
        model = WhisperForConditionalGeneration(WhisperConfig(vocab_size=51865, num_mel_bins=80, d_model=wide, encoder_layers=deep, decoder_layers=deep, encoder_attention_heads=16, decoder_attention_heads=16,
                                                             encoder_ffn_dim=4 * wide, decoder_ffn_dim=4 * wide, max_source_positions=1500, max_target_positions=448))
        put = {}

        def pair(to, source):
            put[to + ".weight"] = have[source + "/weight"]
            put[to + ".bias"] = have[source + "/bias"]

        def norm(to, source):
            put[to + ".weight"] = have[source + "/gamma"]
            put[to + ".bias"] = have[source + "/beta"]

        def split(to, source, parts):
            for kind in ("weight", "bias"):
                for one, piece in zip(parts, have[f"{source}/{kind}"].chunk(len(parts), 0)):
                    put[f"{to}.{one}.{kind}"] = piece
        for side in ("encoder", "decoder"):
            for i in range(deep):
                to, source = f"model.{side}.layers.{i}", f"{side}/layer_{i}"
                split(to + ".self_attn", source + "/self_attention/linear_0", ("q_proj", "k_proj", "v_proj"))
                pair(to + ".self_attn.out_proj", source + "/self_attention/linear_1")
                norm(to + ".self_attn_layer_norm", source + "/self_attention/layer_norm")
                if side == "decoder":
                    pair(to + ".encoder_attn.q_proj", source + "/attention/linear_0")
                    split(to + ".encoder_attn", source + "/attention/linear_1", ("k_proj", "v_proj"))
                    pair(to + ".encoder_attn.out_proj", source + "/attention/linear_2")
                    norm(to + ".encoder_attn_layer_norm", source + "/attention/layer_norm")
                pair(to + ".fc1", source + "/ffn/linear_0")
                pair(to + ".fc2", source + "/ffn/linear_1")
                norm(to + ".final_layer_norm", source + "/ffn/layer_norm")
            norm(f"model.{side}.layer_norm", f"{side}/layer_norm")
        pair("model.encoder.conv1", "encoder/conv1")
        pair("model.encoder.conv2", "encoder/conv2")
        put["model.encoder.embed_positions.weight"] = have["encoder/position_encodings/encodings"]
        put["model.decoder.embed_positions.weight"] = have["decoder/position_encodings/encodings"]
        put["model.decoder.embed_tokens.weight"] = put["proj_out.weight"] = have["decoder/embeddings/weight"]
        # Whisper tidak punya bias di k_proj. Di berkas ini nilainya nol, sisa dari penggabungan q, k, dan v.
        model.load_state_dict({k: v.float() for k, v in put.items() if not k.endswith("k_proj.bias")})
        self.torch, self.words = torch, Tokenizer.from_file(words)
        self.model = model.half().cuda().eval()
        self.mel = WhisperFeatureExtractor(feature_size=80)
        self.start = [self.words.token_to_id(t) for t in ("<|startoftranscript|>", "<|en|>" if ENGLISH else "<|id|>", "<|transcribe|>", "<|notimestamps|>")]
        self.end = self.words.token_to_id("<|endoftext|>")

    def hear(self, sounds):
        """Beberapa suara 16 kHz sekaligus menjadi tulisan. Kata yang paling mungkin dipilih satu per satu."""
        torch = self.torch
        with torch.inference_mode():
            mel = self.mel(sounds, sampling_rate=16000, return_tensors="pt").input_features.half().cuda()
            seen = self.model.model.encoder(mel)
            row = torch.tensor([self.start] * len(sounds)).cuda()
            done, past, feed = torch.zeros(len(sounds), dtype=torch.bool).cuda(), None, row
            for _ in range(90):
                out = self.model(encoder_outputs=seen, decoder_input_ids=feed, past_key_values=past, use_cache=True)
                past = out.past_key_values
                best = out.logits[:, -1, :self.end + 1].argmax(-1)
                best[done] = self.end
                done |= best == self.end
                row, feed = torch.cat([row, best[:, None]], 1), best[:, None]
                if done.all():
                    break
        return [self.words.decode([t for t in line[len(self.start):].tolist() if t < self.end]).strip() for line in row]


def apart(a, b):
    """Bagian huruf yang berbeda antara naskah dan yang terdengar."""
    a, b = letters(a), letters(b)
    row = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        last, row[0] = row[0], i
        for j, y in enumerate(b, 1):
            last, row[j] = row[j], min(row[j] + 1, row[j - 1] + 1, last + (x != y))
    return row[-1] / max(1, len(a))


def thin(sound, rate):
    """Diturunkan ke 16 kHz untuk telinganya."""
    size = len(sound)
    small = np.fft.rfft(sound)[:int(size * 16000 / rate) // 2 + 1]
    long = int(size * 16000 / rate)
    return (np.fft.irfft(small, long) * long / size).astype(np.float32)


def bring_back():
    note = json.load(open(NOTE, encoding="utf-8")) if os.path.exists(NOTE) else {}
    return note if isinstance(note, dict) else {}


def references(only):
    os.makedirs(REF, exist_ok=True)
    voice = None
    for who, (looks, _, text) in CAST.items():
        if only and who != only:
            continue
        for k in range(12):
            start = time.time()
            if os.path.exists(os.path.join(REF, f"{who.replace(' ', '')}_{k}.wav")):
                continue
            voice = voice or Voice()
            sound = voice.say(f"({looks}){text}", 100 + 17 * k + zlib.crc32(who.encode()) % 1000)
            path = os.path.join(REF, f"{who.replace(' ', '')}_{k}.wav")
            tidy(sound, voice.rate, path)
            print(f"{who} {k}: {len(sound) / voice.rate:.1f} dtk suara dalam {time.time() - start:.1f} dtk", flush=True)
    del voice
    import gc

    import torch
    gc.collect()
    torch.cuda.empty_cache()
    ear = Ear()
    for who, (_, (low, high), text) in CAST.items():
        if only and who != only:
            continue
        best = None
        for path in sorted(glob.glob(os.path.join(REF, f"{who.replace(' ', '')}_*.wav"))):
            sound, rate = load(path)
            heard = ear.hear([thin(sound, rate)])[0]
            tone, wrong, pace = pitch(sound, rate), apart(text, heard), len(letters(text)) / (len(sound) / rate)
            # Yang dicari: jelas, nadanya sesuai tokohnya, dan kecepatannya seperti orang mengobrol.
            off = wrong * 2 + max(0.0, low - tone, tone - high) / 60 + max(0.0, 9.0 - pace, pace - 17.0) * 0.12
            print(f"{os.path.basename(path)} nada {tone:.0f} salah {wrong:.0%} laju {pace:.1f} nilai {off:.2f} | {heard}", flush=True)
            if best is None or off < best[0]:
                best = (off, path)
        sound, rate = load(best[1])
        save(os.path.join(REF, f"{who.replace(' ', '')}.wav"), sound, rate)
        print("DIPILIH", os.path.basename(best[1]), flush=True)


def wanted():
    rows = {name: row for name, row in script(ENGLISH).items() if re.search("[A-Za-z]", row[2])}
    if ENGLISH:
        return rows, rows
    real = {os.path.splitext(os.path.basename(p))[0] for p in glob.glob(os.path.join(HOME, "*.*"))}
    return {name: row for name, row in rows.items() if name not in real}, rows


def lines():
    todo, every = wanted()
    note = bring_back()
    for path in glob.glob(os.path.join(OUT, PRE + "*.wav")):
        if os.path.basename(path)[5:-4] not in every:
            os.remove(path)
    note = {name: one for name, one in note.items() if name in every}
    todo = [(name, row) for name, row in todo.items() if note.get(name, {}).get("alat") != "voxcpm2" or note[name].get("ulang") or (ENGLISH and note[name].get("kalimat") != row[2])]
    print(len(todo), "kalimat dari", len(every), flush=True)
    if not todo:
        return
    voice, began, total = Voice(), time.time(), 0.0
    for count, (name, (who, mood, said, _)) in enumerate(sorted(todo, key=lambda one: one[1][0])):
        take = note.get(name, {}).get("ke", -1) + 1 if not ENGLISH or note.get(name, {}).get("kalimat") == said else 0
        text, lead = said, None
        crow = who == "Pak Jago" and re.match(CROW, text)
        if crow:
            raw, rate = load(os.path.join(OUT, "S_kokok.wav"))
            lead = np.interp(np.arange(int(len(raw) * voice.rate / rate)) * rate / voice.rate, np.arange(len(raw)), raw)
            text = text[crow.end():] or ("Morning!" if ENGLISH else "Pagi!")
        text = spoken(text)
        # Tidak jelas atau nadanya melompat dengan petunjuk suasana berarti petunjuknya yang mengganggu. Dalam bahasa Inggris sekali saja sudah cukup jadi tanda.
        lines_ = f"({MOOD[mood]}){text}" if take < (1 if ENGLISH else 2) else text
        sound = voice.say(lines_, zlib.crc32(name.encode()) % 100000 + 7919 * take, os.path.join(REF, f"{who.replace(' ', '')}.wav"))
        tidy(sound, voice.rate, os.path.join(OUT, f"{PRE}{name}.wav"), lead)
        total += len(sound) / voice.rate
        note[name] = {"alat": "voxcpm2", "ke": take, **({"kalimat": said} if ENGLISH else {})}
        if count % 20 == 19 or count == len(todo) - 1:
            json.dump(note, open(NOTE, "w", encoding="utf-8"))
            print(f"{count + 1}/{len(todo)} | {total / 60:.1f} menit suara dalam {(time.time() - began) / 60:.1f} menit", flush=True)


def check():
    todo, _ = wanted()
    note, ear = bring_back(), Ear()
    names = [name for name in todo if note.get(name, {}).get("alat") == "voxcpm2" and ("salah" not in note[name] or note[name].get("ulang"))]
    base = {who: pitch(*load(os.path.join(REF, f"{who.replace(' ', '')}.wav"))) for who in CAST}
    bad = 0
    for at in range(0, len(names), 12):
        some = names[at:at + 12]
        sounds = [load(os.path.join(OUT, f"{PRE}{name}.wav")) for name in some]
        for name, (sound, rate), heard in zip(some, sounds, ear.hear([thin(*one) for one in sounds])):
            who, _, said, _ = todo[name]
            said = re.sub("^" + CROW, "", said) if who == "Pak Jago" else said
            wrong, tone, long = apart(said, heard), pitch(sound, rate), len(sound) / rate
            count = max(1, len(letters(said)))
            slow, far = long > 1.1 + count / 6.5 + 0.35 * said.count("..."), tone > 0 and not 0.55 < tone / base[who] < (1.45 if ENGLISH and base[who] < 180 else 1.75)
            # Kata pendek dan seruan memang sering ditulis lain oleh Whisper, jadi batasnya lebih longgar.
            fail = wrong > (0.34 if count > 14 else 0.75) or slow or far
            one = note[name]
            one.update(salah=round(wrong, 3), dengar=heard, nada=round(tone), ulang=bool(fail and one["ke"] < 3))
            if fail:
                bad += 1
                print(f"{name} {who} ke-{one['ke']} salah {wrong:.0%} nada {tone:.0f}/{base[who]:.0f} {long:.1f} dtk | {said} | {heard}", flush=True)
    json.dump(note, open(NOTE, "w", encoding="utf-8"))
    print(f"{len(names)} diperiksa, {bad} kurang jelas, {sum(bool(one.get('ulang')) for one in note.values())} akan diulang", flush=True)


def stubborn():
    """Kalimat yang nadanya tetap melompat atau katanya tetap meleset: enam percobaan tanpa petunjuk suasana, separuhnya tanpa tanda seru, lalu diambil yang terbaik."""
    todo, _ = wanted()
    note, voice, ear = bring_back(), Voice(), Ear()
    base = {who: pitch(*load(os.path.join(REF, f"{who.replace(' ', '')}.wav"))) for who in CAST}
    top = lambda who: 1.45 if base[who] < 180 else 1.75
    score = lambda who, said, sound, rate, heard: (min(1.0, apart(said, heard)), max(0.0, pitch(sound, rate) / base[who] - top(who)))
    for name, (who, _, said, _) in todo.items():
        one = note.get(name, {})
        # Teriakan tanpa kata membuat pengucapnya berputar tanpa henti.
        if one.get("alat") != "voxcpm2" or one.get("ke") == 4 or re.search(r"(.)\1{3}", said) or who == "Pak Jago" and re.match(CROW, said) or one.get("salah", 0) <= 0.34 and one.get("nada", 0) / base[who] <= top(who):
            continue
        path, tries = os.path.join(OUT, f"{PRE}{name}.wav"), []
        for k in range(6):
            text = spoken(said)
            sound = voice.say(text.replace("!", ".") if k % 2 else text, 104729 + 7919 * k + zlib.crc32(name.encode()) % 100000, os.path.join(REF, f"{who.replace(' ', '')}.wav"))
            tidy(sound, voice.rate, path + ".coba.wav")
            tries.append(load(path + ".coba.wav"))
        os.remove(path + ".coba.wav")
        old = load(path)
        heard = ear.hear([thin(*x) for x in [old] + tries])
        marks = [score(who, said, *x, h) for x, h in zip([old] + tries, heard)]
        best = min(range(7), key=lambda i: marks[i][0] + 1.5 * marks[i][1])
        if best:
            save(path, *tries[best - 1])
            note[name] = {**{key: one[key] for key in ("kalimat",) if key in one}, "alat": "voxcpm2", "ke": 4, "salah": round(marks[best][0], 3), "dengar": heard[best], "nada": round(pitch(*tries[best - 1])), "ulang": False}
        print(f"{name} {who} {marks[0][0]:.0%} +{marks[0][1]:.2f} -> {marks[best][0]:.0%} +{marks[best][1]:.2f} | {said} | {heard[best][:70]}", flush=True)
        json.dump(note, open(NOTE, "w", encoding="utf-8"))


# Seruan pendek: kata yang diucapkan, lama terpendek dan terpanjang dalam detik, lalu keras puncaknya.
CRIES = {"lompat": (["Hup!", "Hap!", "Hop!"], 0.10, 0.42, 0.5), "kaget": (["Eh!", "Aduh!", "Waduh!"], 0.16, 0.75, 0.6), "gumam": (["Hmm.", "Hmm, hmm.", "Hmm?"], 0.25, 1.1, 0.35)}


def cries():
    """Tiap seruan dicoba beberapa kali. Yang diambil: satu tarikan suara, lamanya wajar, dan nadanya tidak jauh dari suara tokohnya."""
    voice = Voice()
    for who in ("Damar", "Kirana"):
        ref = os.path.join(REF, who + ".wav")
        base = pitch(*load(ref))
        for kind, (words, least, most, peak) in CRIES.items():
            for index, word in enumerate(words):
                best = None
                for k in range(8):
                    sound = voice.say(word, 31 * k + 1000 * index + zlib.crc32((who + kind).encode()) % 1000, ref)
                    loud = np.convolve(np.abs(sound), np.ones(int(voice.rate * 0.02)) / int(voice.rate * 0.02), "same")
                    on = np.nonzero(loud > 0.06 * loud.max())[0]
                    cut = sound[max(0, on[0] - int(0.01 * voice.rate)):on[-1] + int(0.05 * voice.rate)]
                    long, tone = len(cut) / voice.rate, pitch(cut, voice.rate)
                    off = max(0.0, least - long, long - most) * 4 + (abs(np.log2(tone / base)) if tone else 1.5)
                    if best is None or off < best[0]:
                        best = (off, cut, long, tone)
                off, cut, long, tone = best
                ramp = int(0.03 * voice.rate)
                cut[-ramp:] *= np.linspace(1, 0, ramp)
                path = os.path.join(OUT, f"S_{kind}_{who.lower()}{index}.wav")
                tidy(cut, voice.rate, path)
                sound, rate = load(path)
                save(path, sound / np.max(np.abs(sound)) * peak, rate)
                print(f"{who} {kind} {word} {long:.2f} dtk nada {tone:.0f}/{base:.0f} nilai {off:.2f}", flush=True)


def samples():
    todo, _ = wanted()
    note, by = bring_back(), {}
    for name, (who, mood, said, _) in todo.items():
        if note.get(name, {}).get("salah", 1) < 0.12 and 25 < len(said) < 90 and mood not in by.setdefault(who, {}):
            by[who][mood] = name
    for who, moods in by.items():
        parts = []
        for name in moods.values():
            sound, rate = load(os.path.join(OUT, f"{PRE}{name}.wav"))
            parts += [sound, np.zeros(rate // 2)]
        save(os.path.join(HOME, f"contoh_{who.replace(' ', '')}.wav"), np.concatenate(parts), RATE)
        print(who, [todo[name][2] for name in moods.values()])


if __name__ == "__main__":
    word = ARGS[0] if ARGS else ""
    {"acuan": lambda: references(ARGS[1] if len(ARGS) > 1 else None), "periksa": check, "bandel": stubborn, "contoh": samples, "seru": cries}.get(word, lines)()
