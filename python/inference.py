import socket, json, numpy as np
from stable_baselines3 import PPO

model = PPO.load("soccer_agent.zip")
print("Loaded trained PPO model")

HOST, PORT = "127.0.0.1", 6000
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.bind((HOST, PORT))
sock.listen(1)
print(f"[INFO] Inference server listening on {HOST}:{PORT}")

client, _ = sock.accept()
print("[INFO] Game connected.")

while True:
    data = client.recv(4096)
    if not data:
        break
    try:
        msg = json.loads(data.decode())
        if msg.get("cmd") == "act":
            obs = np.array(msg["obs"], dtype=np.float32).reshape(1, -1)
            act, _ = model.predict(obs, deterministic=True)
            out = json.dumps({"action": int(act[0])}) + "\n"
            client.sendall(out.encode())
    except Exception as e:
        client.sendall(json.dumps({"error": str(e)}).encode() + b"\n")

client.close()
sock.close()
