import paho.mqtt.client as mqtt
import threading
import ssl
import time
import json
import requests  # For HTTP communication with Wokwi

# ---------- MQTT CONFIG ----------
BROKER = "localhost"
PORT = 8883
USERNAME = "admin"
PASSWORD = "StrongPassword123"
CA_CERT = "broker.crt"

ESP_TOPIC = "ESP/sensor"
CONTROL_TOPIC = "control/led"   # topic for controlling LED

# ---------- HTTP CONFIG ----------
BASE_URL = "http://localhost:8180"  # Matches net.forward in wokwi.toml

# ---------- MQTT CLIENT ----------
client = mqtt.Client(client_id="py_bridge", clean_session=True)
client.username_pw_set(USERNAME, PASSWORD)
client.tls_set(ca_certs=CA_CERT, tls_version=ssl.PROTOCOL_TLSv1_2)
client.tls_insecure_set(True)

def on_connect(client, userdata, flags, rc):
    if rc == 0:
        print("[MQTT] ✅ Connected")
        client.subscribe(CONTROL_TOPIC, qos=1)
    else:
        print(f"[MQTT] ❌ Failed, rc={rc}")

def on_message(client, userdata, msg):
    payload = msg.payload.decode().strip().lower()
    print(f"[MQTT] Received {msg.topic}: {payload}")

    if payload in ["on", "off"]:
        try:
            response = requests.get(f"{BASE_URL}/led/{payload}")
            if response.status_code == 200:
                print(f"[Wokwi] ← Sent LED command: {payload}")
            else:
                print(f"[Wokwi] ❌ HTTP error: {response.status_code}")
        except requests.exceptions.RequestException as e:
            print(f"[Wokwi] ❌ Connection error: {e}")
    else:
        print(f"[MQTT] Ignored invalid command: {payload}")

client.on_connect = on_connect
client.on_message = on_message

# ---------- WOKWI HTTP POLLER ----------
def wokwi_poller():
    while True:
        try:
            response = requests.get(f"{BASE_URL}/sensor")
            if response.status_code == 200:
                data = response.json()
                if "error" not in data:
                    json_str = json.dumps(data)
                    print(f"[Wokwi] → {json_str}")
                    client.publish(ESP_TOPIC, json_str, qos=1)
                    print(f"[MQTT] Published to {ESP_TOPIC}: {json_str}")
                else:
                    print(f"[Wokwi] Sensor error: {data['error']}")
            else:
                print(f"[Wokwi] ❌ HTTP error: {response.status_code}")
        except requests.exceptions.RequestException as e:
            print(f"[Wokwi] ❌ Connection error: {e}")
        except json.JSONDecodeError:
            print("[Wokwi] Invalid JSON received")
        
        time.sleep(2)  # Poll every 2 seconds (match DHT delay)

# ---------- MAIN ----------
if __name__ == "__main__":
    client.connect(BROKER, PORT, keepalive=60)
    client.loop_start()

    t = threading.Thread(target=wokwi_poller, daemon=True)
    t.start()

    try:
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\n[Main] Shutting down...")
    finally:
        client.loop_stop()
        client.disconnect()