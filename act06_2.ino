import paho.mqtt.client as mqtt

# ================= BROKER SETTINGS =================
BROKER_IP = "172.20.10.14"      # change to your broker's IP
BROKER_PORT = 1883
KEEPALIVE = 60                  # seconds
TOPIC_TEMP = "home/livingroom/temperature"


def handle_connect(client, userdata, flags, rc):
    """Runs once the client connects (or fails to connect) to the broker."""
    if rc == 0:
        print(" Connected to MQTT Broker!")
        client.subscribe(TOPIC_TEMP)
    else:
        print(f" Connection failed with code {rc}")


def handle_message(client, userdata, msg):
    """Runs every time a message arrives on a subscribed topic."""
    print(f" Topic: {msg.topic} | Message: {msg.payload.decode()}")


def create_client():
    """Create the MQTT client (works with paho-mqtt 1.x and 2.x)."""
    try:
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION1)   # paho-mqtt 2.x
    except AttributeError:
        client = mqtt.Client()                                   # paho-mqtt 1.x
    client.on_connect = handle_connect
    client.on_message = handle_message
    return client


if __name__ == "__main__":
    mqtt_client = create_client()

    print(" Connecting to broker...")
    mqtt_client.connect(BROKER_IP, BROKER_PORT, keepalive=KEEPALIVE)

    # Wait for messages forever (handles network traffic and callbacks)
    mqtt_client.loop_forever()