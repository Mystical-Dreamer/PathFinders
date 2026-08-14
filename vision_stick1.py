# vision_stick.py
import os
import time
import requests
import pyttsx3
from PIL import Image
from google import genai
from google.genai import types

# ---------------- CONFIG ----------------
API_KEY = os.getenv("GOOGLE_API_KEY")
if not API_KEY:
    raise SystemExit("❌ ERROR: GOOGLE_API_KEY environment variable not set. Set it and re-open your terminal.")

# Default ESP32-CAM capture URL (change here or via env var)
ESP32_CAM_URL = os.getenv("ESP32_CAM_URL", "http://192.168.0.105/capture")

# Create Gemini client
client = genai.Client(api_key=API_KEY)


# ----------------------------------------------------------
# Capture single image from ESP32-CAM
# ----------------------------------------------------------
def capture_image_from_esp32(filename=None, timeout=10):
    if filename is None:
        filename = f"esp32_{int(time.time())}.jpg"
    try:
        resp = requests.get(ESP32_CAM_URL, timeout=timeout)
        if resp.status_code != 200:
            print("❌ Failed to get image from ESP32-CAM, status:", resp.status_code)
            return None
        with open(filename, "wb") as f:
            f.write(resp.content)
        print(f"✅ Image saved: {filename}")
        return filename
    except Exception as e:
        print("❌ Error connecting to ESP32-CAM:", e)
        return None


# ----------------------------------------------------------
# Ask Gemini to describe the image
# ----------------------------------------------------------
def describe_image_with_gemini(image_path):
    try:
        pil_image = Image.open(image_path).convert("RGB")
    except Exception as e:
        print("❌ Could not open image:", e)
        return None

    try:
        prompt_text = (
            "You are describing an image for a blind person. "
            "Give a short, clear description: main objects, approximate locations (left/right/center), and any readable text."
        )

        cfg = types.GenerateContentConfig(response_modalities=["Text"])

        response = client.models.generate_content(
            model="gemini-2.5-flash",
            contents=[prompt_text, pil_image],
            config=cfg
        )

        candidates = getattr(response, "candidates", None)
        if not candidates:
            return None

        text_out = ""
        parts = getattr(candidates[0].content, "parts", [])
        for part in parts:
            if getattr(part, "text", None):
                text_out += part.text

        return text_out.strip() if text_out.strip() else None

    except Exception as e:
        print("❌ Error calling Gemini API:", e)
        return None


# ----------------------------------------------------------
# Speak text aloud (fixed version — no run loop conflicts)
# ----------------------------------------------------------
def speak_text(text):
    if not text:
        print("No text to speak.")
        return
    print("🔊 Speaking:", text)
    try:
        engine = pyttsx3.init()
        engine.setProperty("rate", 150)
        engine.say(text)
        engine.runAndWait()
        engine.stop()
    except Exception as e:
        print("❌ TTS error:", e)


# ----------------------------------------------------------
# One-shot full pipeline: capture -> describe -> speak
# ----------------------------------------------------------
def process_once():
    print("Starting capture → describe → speak sequence...")
    img = capture_image_from_esp32()
    if not img:
        print("Capture failed.")
        return False

    print("Sending image to Gemini. Please wait...")
    desc = describe_image_with_gemini(img)
    if desc:
        print("Gemini description:\n", desc)
        speak_text(desc)
        return True
    else:
        print("No description returned. Check API key / quota or errors above.")
        return False


# ----------------------------------------------------------
# Interactive mode (manual testing)
# ----------------------------------------------------------
def main():
    print("ESP32-CAM → Gemini → Speech.")
    try:
        while True:
            input("Press Enter to take a picture (Ctrl+C to quit)...")
            process_once()
    except KeyboardInterrupt:
        print("\nExiting.")


if __name__ == "__main__":
    main()
