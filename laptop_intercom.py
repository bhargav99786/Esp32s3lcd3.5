import socket
import threading
import pyaudio
import time

running = True

# Configuration
ESP32_IP = "192.168.0.x" # You can change this via command line or here
ESP32_PORT = 12346      # Port ESP32 is listening on
LAPTOP_PORT = 12345     # Port Laptop is listening on

CHUNK = 1024
FORMAT = pyaudio.paInt16
CHANNELS = 1
RATE = 48000

def receive_audio(sock, stream):
    print(f"[*] Listening for audio from ESP32 on port {LAPTOP_PORT}...")
    while running:
        try:
            sock.settimeout(1.0)
            data, addr = sock.recvfrom(CHUNK * 4)
            if running:
                stream.write(data)
        except socket.timeout:
            continue
        except Exception as e:
            if running:
                print(f"Error receiving: {e}")

def send_audio(sock, stream, target_ip):
    print(f"[*] Sending audio to ESP32 at {target_ip}:{ESP32_PORT}...")
    while running:
        try:
            data = stream.read(CHUNK, exception_on_overflow=False)
            if running:
                sock.sendto(data, (target_ip, ESP32_PORT))
        except Exception as e:
            if running:
                print(f"Error sending: {e}")

if __name__ == "__main__":
    import sys
    if len(sys.argv) > 1:
        ESP32_IP = sys.argv[1]
    else:
        print("Usage: python laptop_intercom.py <ESP32_IP>")
        print("Please provide the ESP32 IP address as an argument.")
        sys.exit(1)

    print(f"Starting Intercom with ESP32 at {ESP32_IP}")

    # Set up UDP socket
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", LAPTOP_PORT))

    # Set up PyAudio
    p = pyaudio.PyAudio()
    
    # Input stream (Laptop Mic)
    in_stream = p.open(format=FORMAT, channels=CHANNELS, rate=RATE, input=True, frames_per_buffer=CHUNK)
    
    # Output stream (Laptop Speakers)
    out_stream = p.open(format=FORMAT, channels=CHANNELS, rate=RATE, output=True, frames_per_buffer=CHUNK)

    # Start threads
    rx_thread = threading.Thread(target=receive_audio, args=(sock, out_stream))
    tx_thread = threading.Thread(target=send_audio, args=(sock, in_stream, ESP32_IP))

    rx_thread.daemon = True
    tx_thread.daemon = True

    rx_thread.start()
    tx_thread.start()

    try:
        while True:
            time.sleep(0.1) # Keep main thread alive
    except KeyboardInterrupt:
        print("\nStopping...")
        running = False
        time.sleep(0.5) # Wait for threads to finish loop
        in_stream.stop_stream()
        in_stream.close()
        out_stream.stop_stream()
        out_stream.close()
        p.terminate()
        sock.close()
        print("Successfully stopped.")
