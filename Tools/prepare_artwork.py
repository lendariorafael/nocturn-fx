"""Prepare the licensed preset photographs for embedding in the VST3."""
import hashlib
import io
import json
import pathlib
import time
import urllib.error
import urllib.parse
import urllib.request

from PIL import Image, ImageEnhance, ImageOps

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "Assets" / "Generated"
OUT.mkdir(parents=True, exist_ok=True)
items = json.loads((ROOT / "Assets" / "preset-artwork.json").read_text(encoding="utf-8"))
if len(items) != 24:
    raise ValueError("Expected 24 preset photographs")

def fetch(url):
    req = urllib.request.Request(url, headers={
        "User-Agent": "NocturnFXArtwork/0.3 (https://github.com/lendariorafael/nocturn-fx)"
    })
    for attempt in range(5):
        try:
            with urllib.request.urlopen(req, timeout=90) as response:
                return response.read()
        except (urllib.error.URLError, TimeoutError) as exc:
            if attempt == 4:
                raise
            time.sleep(2 ** attempt)

def urls(name):
    digest = hashlib.md5(name.encode("utf-8")).hexdigest()
    base = "https://upload.wikimedia.org/wikipedia/commons/"
    encoded = urllib.parse.quote(name, safe="")
    path = f"{digest[0]}/{digest[:2]}/{encoded}"
    return (base + "thumb/" + path + f"/1280px-{encoded}", base + path)

credits = ["# NOCTURN FX — créditos das fotografias", "",
           "Fotografias recortadas e ajustadas em cor e contraste. Cada adaptação mantém a licença indicada.", ""]
for index, item in enumerate(items):
    name = item["file"]
    thumb, original = urls(name)
    try:
        raw = fetch(thumb)
        image = Image.open(io.BytesIO(raw))
        image.load()
    except (urllib.error.URLError, TimeoutError, OSError):
        raw = fetch(original)
        image = Image.open(io.BytesIO(raw))
        image.load()
    image = ImageOps.exif_transpose(image).convert("RGB")
    image = ImageOps.fit(image, (1200, 600), method=Image.Resampling.LANCZOS)
    image = ImageEnhance.Contrast(image).enhance(1.06)
    image = ImageEnhance.Color(image).enhance(1.08)
    image.save(OUT / f"photo{index:02}.jpg", quality=88, optimize=True)
    license_urls = {
        "CC0 1.0": "https://creativecommons.org/publicdomain/zero/1.0/",
        "CC BY 2.0": "https://creativecommons.org/licenses/by/2.0/",
        "CC BY-SA 2.0": "https://creativecommons.org/licenses/by-sa/2.0/",
        "CC BY-SA 3.0": "https://creativecommons.org/licenses/by-sa/3.0/",
        "CC BY-SA 4.0": "https://creativecommons.org/licenses/by-sa/4.0/",
        "Public domain": "https://creativecommons.org/publicdomain/mark/1.0/"
    }
    license_link = license_urls[item["license"]]
    credits.append(f'- photo{index:02}.jpg — {item["author"]}, [{name}]({item["source"]}), [{item["license"]}]({license_link}).')
    time.sleep(0.5)
    print(f"Prepared photo {index:02}", flush=True)
(OUT / "CREDITS.md").write_text("\n".join(credits) + "\n", encoding="utf-8")
