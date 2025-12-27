import wave
import struct

# Read WAV file
with wave.open('welcome_sayed.wav', 'rb') as wav_file:
    # Get audio parameters
    n_channels = wav_file.getnchannels()
    sample_width = wav_file.getsampwidth()
    framerate = wav_file.getframerate()
    n_frames = wav_file.getnframes()
    
    print(f"Channels: {n_channels}")
    print(f"Sample width: {sample_width} bytes")
    print(f"Frame rate: {framerate} Hz")
    print(f"Total frames: {n_frames}")
    print(f"Duration: {n_frames/framerate:.2f} seconds")
    
    # Read all frames
    frames = wav_file.readframes(n_frames)
    
    # Convert to 16-bit signed integers
    samples = []
    for i in range(0, len(frames), sample_width):
        if sample_width == 2:  # 16-bit
            sample = struct.unpack('<h', frames[i:i+2])[0]
            samples.append(sample)
        elif sample_width == 1:  # 8-bit
            sample = struct.unpack('B', frames[i:i+1])[0]
            # Convert to 16-bit signed
            sample = (sample - 128) * 256
            samples.append(sample)
    
    print(f"Total samples: {len(samples)}")
    print(f"Array size: {len(samples) * 2} bytes")

# Write to C header file
with open('welcome_audio.h', 'w') as h_file:
    h_file.write('// Auto-generated audio data\n')
    h_file.write('// "Welcome Sayed, I am your assistant."\n\n')
    h_file.write('#ifndef WELCOME_AUDIO_H\n')
    h_file.write('#define WELCOME_AUDIO_H\n\n')
    h_file.write(f'const unsigned int AUDIO_SAMPLE_RATE = {framerate};\n')
    h_file.write(f'const unsigned int AUDIO_SAMPLES = {len(samples)};\n')
    h_file.write(f'const unsigned int AUDIO_CHANNELS = {n_channels};\n\n')
    h_file.write('const int16_t WELCOME_AUDIO[] PROGMEM = {\n')
    
    # Write samples in rows of 12
    for i in range(0, len(samples), 12):
        row = samples[i:i+12]
        h_file.write('  ' + ', '.join(f'{s:6d}' for s in row))
        if i + 12 < len(samples):
            h_file.write(',\n')
        else:
            h_file.write('\n')
    
    h_file.write('};\n\n')
    h_file.write('#endif\n')

print("\nGenerated: welcome_audio.h")
