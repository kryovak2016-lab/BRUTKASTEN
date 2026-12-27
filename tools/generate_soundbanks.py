import json
import os
import random

BASE_DIR = "build_soundbanks"

CATEGORIES = [
    ("01 Trap Leads & Gliding Bells", 17),
    ("02 Dreamy Lush Pads", 9),
    ("03 Floating Pads", 9),
    ("04 Analogue Brass", 8),
    ("05 Dark Bass", 8),
    ("06 Analogue Strings", 10),
    ("07 FX", 6),
    ("08 Keys", 14),
    ("09 Arpeggios", 9),
]

DARK_MATTER_PREFIXES = [
    "Obsidian", "Void", "Shadow", "Crimson", "Abyss", "Cursed", "Phantom",
    "Grim", "Nocturne", "Venom", "Iron", "Blackout", "Eclipse", "Shattered",
    "Infernal", "Subzero", "Hollow", "Dread", "Midnight", "Ruin"
]

DREAM_FREQ_PREFIXES = [
    "Crystal", "Nebula", "Heavenly", "Silk", "Weightless", "Ether", "Golden",
    "Soft", "Celestial", "Moonlight", "Velvet", "Aurora", "Floating", "Prism",
    "Cloud", "Luminous", "Serene", "Astral", "Horizon", "Mirage"
]

CATEGORY_NOUNS = {
    "01 Trap Leads & Gliding Bells": ["Glide", "Bell", "Lead", "Chime", "Pluck", "Hook", "Cry", "Spark"],
    "02 Dreamy Lush Pads": ["Motion", "Dream", "Wash", "Pad", "Haze", "Drift", "Bloom", "Mist"],
    "03 Floating Pads": ["Ether", "Float", "Air", "Cloud", "Space", "Hover", "Breeze", "Halo"],
    "04 Analogue Brass": ["Wave", "Power", "Brass", "Horn", "Stab", "Flare", "Swarm", "Fanfare"],
    "05 Dark Bass": ["Sub", "Current", "808", "Reese", "Growl", "Pulse", "Rumble", "Core"],
    "06 Analogue Strings": ["Strings", "Ensemble", "Bow", "Choir", "Viola", "Sweep", "Silk", "Section"],
    "07 FX": ["Fall", "Shift", "Riser", "Impact", "Sweep", "Warp", "Drop", "Echo"],
    "08 Keys": ["Keys", "EP", "Rhodes", "Piano", "Organ", "Clav", "Bellkeys", "Tine"],
    "09 Arpeggios": ["Runner", "Arp", "Sequence", "Step", "Cycle", "Pulse", "Orbit", "Matrix"],
}

def make_preset_params(bank_name: str, category: str, seed: int) -> dict:
    rng = random.Random(seed)
    is_dark = "DARK MATTER" in bank_name

    # Base sonic character per category
    cutoff = rng.uniform(0.25, 0.55) if is_dark else rng.uniform(0.45, 0.85)
    resonance = rng.uniform(0.20, 0.65)
    attack = rng.uniform(0.01, 0.08)
    decay = rng.uniform(0.25, 0.70)
    sustain = rng.uniform(0.30, 0.85)
    release = rng.uniform(0.20, 0.60) if is_dark else rng.uniform(0.45, 0.90)
    glide = 0.0
    arp_on = 0.0
    reverb_mix = rng.uniform(0.20, 0.45) if is_dark else rng.uniform(0.45, 0.80)
    delay_mix = rng.uniform(0.15, 0.40)

    if "Leads" in category:
        glide = rng.uniform(0.25, 0.65)
        cutoff = rng.uniform(0.45, 0.85)
    elif "Pads" in category or "Strings" in category:
        attack = rng.uniform(0.35, 0.75)
        release = rng.uniform(0.55, 0.95)
        sustain = rng.uniform(0.65, 1.0)
    elif "Bass" in category:
        cutoff = rng.uniform(0.12, 0.35)
        glide = rng.uniform(0.15, 0.45)
        reverb_mix = rng.uniform(0.0, 0.15)
    elif "Arpeggios" in category:
        arp_on = 1.0
        attack = 0.01
        decay = rng.uniform(0.15, 0.40)
    elif "FX" in category:
        resonance = rng.uniform(0.50, 0.90)
        delay_mix = rng.uniform(0.45, 0.85)

    return {
        "vco1_tune": round(rng.uniform(-0.05, 0.05), 3),
        "vco1_metalizer": round(rng.uniform(0.1, 0.7) if is_dark else rng.uniform(0.0, 0.3), 3),
        "vco1_pw": round(rng.uniform(0.2, 0.8), 3),
        "vco2_tune": round(rng.uniform(-0.08, 0.08), 3),
        "vco2_sub": round(rng.uniform(0.3, 0.9) if "Bass" in category else rng.uniform(0.0, 0.4), 3),
        "steiner_cutoff": round(cutoff, 3),
        "steiner_resonance": round(resonance, 3),
        "brute_factor": round(rng.uniform(0.25, 0.75) if is_dark else rng.uniform(0.0, 0.25), 3),
        "ladder_cutoff": round(min(1.0, cutoff + 0.12), 3),
        "ladder_resonance": round(resonance * 0.8, 3),
        "vcf_attack": round(attack, 3),
        "vcf_decay": round(decay, 3),
        "vcf_sustain": round(sustain, 3),
        "vcf_release": round(release, 3),
        "vca_attack": round(attack, 3),
        "vca_decay": round(decay, 3),
        "vca_sustain": round(sustain, 3),
        "vca_release": round(release, 3),
        "glide": round(glide, 3),
        "arp_enable": arp_on,
        "reverb_mix": round(reverb_mix, 3),
        "delay_mix": round(delay_mix, 3),
        "master_volume": 0.78,
    }

def build_bank(bank_folder: str, prefixes: list, seed_offset: int):
    total = 0
    for cat_name, count in CATEGORIES:
        cat_path = os.path.join(BASE_DIR, bank_folder, cat_name)
        os.makedirs(cat_path, exist_ok=True)
        nouns = CATEGORY_NOUNS[cat_name]
        for i in range(count):
            prefix = prefixes[(i + total) % len(prefixes)]
            noun = nouns[i % len(nouns)]
            preset_name = f"{prefix} {noun} {i+1:02d}".upper()
            preset_data = {
                "name": preset_name,
                "bank": bank_folder,
                "category": cat_name,
                "author": "DR.KRYOVAK",
                "parameters": make_preset_params(bank_folder, cat_name, seed_offset + total * 17 + i),
            }
            file_path = os.path.join(cat_path, f"{preset_name}.json")
            with open(file_path, "w", encoding="utf-8") as f:
                json.dump(preset_data, f, indent=2)
            total += 1
    print(f"Generated {total} presets for {bank_folder}")

if __name__ == "__main__":
    build_bank("01 - DARK MATTER", DARK_MATTER_PREFIXES, 1000)
    build_bank("02 - DREAM FREQUENCY", DREAM_FREQ_PREFIXES, 5000)
Step 2: Create .github/workflows/generate-soundbanks.yml
In your GitHub repo, go into .github/workflows/ → Add file → Create new file → name it generate-soundbanks.yml and paste this entire file:
name: Generate Brutkasten Soundbanks

on:
  workflow_dispatch:
  push:
    paths:
      - 'tools/generate_soundbanks.py'

jobs:
  build-soundbanks:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4

      - name: Set up Python
        uses: actions/setup-python@v5
        with:
          python-version: '3.11'

      - name: Generate 180 Presets (Dark Matter + Dream Frequency)
        run: python tools/generate_soundbanks.py

      - name: Upload Soundbanks Zip
        uses: actions/upload-artifact@v4
        with:
          name: BRUTKASTEN-Soundbanks-180-Presets
          path: build_soundbanks/
