from fastapi import FastAPI, Request
import uvicorn

# ================= SERVER SETTINGS =================
HOST = "0.0.0.0"     # listen on all network interfaces so the ESP32 can reach it
PORT = 8000
ENDPOINT = "/esp32/post-data"

app = FastAPI()


@app.post(ENDPOINT)
async def handle_esp32_post(request: Request):
    """Receive JSON from the ESP32, print it, and send it back."""
    payload = await request.json()
    print("Received:", payload)
    return {"status": "success", "received": payload}


if __name__ == "__main__":
    uvicorn.run(app, host=HOST, port=PORT)