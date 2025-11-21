import socket, json, numpy as np
from stable_baselines3 import PPO

model = PPO.load("rlsoc_510001664_steps")
print("Loaded trained PPO model")

HOST, PORT = "127.0.0.1", 6000
sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.bind((HOST, PORT))
sock.listen(1)
print(f"[INFO] Inference server listening on {HOST}:{PORT}")

client, _ = sock.accept()
print("[INFO] Game connected.")

def recv_line(sock):
    buf = bytearray()
    while True:
        chunk = sock.recv(4096)
        if not chunk:
            return None
        buf.extend(chunk)
        if b'\n' in chunk:
            break
    line, _, _ = bytes(buf).partition(b'\n')
    return line.decode()

while True:
    line = recv_line(client)
    if not line:
        break
    try:
        msg = json.loads(line)
        print("[INFERENCE] Received:", msg)
        if msg.get("cmd") == "act":
            obs = np.array(msg["obs"], dtype=np.float32).reshape(1, -1)
            act, _ = model.predict(obs, deterministic=True)
            out = json.dumps({"action": int(act[0])}) + "\n"
            print("[INFERENCE] Sending:", out)
            client.sendall(out.encode())
    except Exception as e:
        print("Error:", e)
        client.sendall(json.dumps({"error": str(e)}).encode() + b"\n")