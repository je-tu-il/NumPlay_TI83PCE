# Generate a standard 8x8 bitmap font
import json

# We can generate a basic clean 8x8 font table for ASCII 32..126
# Or fetch standard font8x8
import urllib.request

url = "https://raw.githubusercontent.com/dhepper/font8x8/master/font8x8_basic.h"
try:
    with urllib.request.urlopen(url, timeout=5) as resp:
        content = resp.read().decode('utf-8')
    with open("C:/Users/JulesR/.gemini/antigravity/scratch/numplay_ce/common/font8x8.h", "w") as f:
        f.write(content)
    print("SUCCESS: font8x8 downloaded")
except Exception as e:
    print("Fallback:", e)
