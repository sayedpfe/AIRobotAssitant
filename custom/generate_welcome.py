import pyttsx3

engine = pyttsx3.init()

# Try to select a female voice
voices = engine.getProperty('voices')
for voice in voices:
    if "female" in voice.name.lower() or "zira" in voice.name.lower():
        engine.setProperty('voice', voice.id)
        print(f"Selected voice: {voice.name}")
        break

engine.setProperty('rate', 165)   # smooth & lovely speed
engine.setProperty('volume', 1.0)

print("Generating audio file...")
engine.save_to_file(
    "Welcome Sayed, I am your assistant.",
    "welcome_sayed.wav"
)

engine.runAndWait()
print("Audio file created: welcome_sayed.wav")
