# soccer_env.py
import socket, json, gymnasium as gym, numpy as np

def recv_line(sock):
    buf = bytearray()
    while True:
        chunk = sock.recv(4096)
        if not chunk:
            raise ConnectionResetError("socket closed")
        buf.extend(chunk)
        if b'\n' in chunk:
            break
    # split at first newline
    data, _, rest = bytes(buf).partition(b'\n')
    # NOTE: any extra bytes after '\n' are lost here; to be bulletproof,
    # keep a persistent buffer in a class. For simplicity, rely on server sending
    # one line per response and TCP coalescing being handled server-side.
    return data

class CppSoccerEnv(gym.Env):
    def __init__(self, host="127.0.0.1", port=5555):
        super().__init__()
        self.client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.client.connect((host, port))
        self.observation_space = gym.spaces.Box(
            low=-1e6,
            high=1e6,
            shape=(6,),   # 6 floats: agent(x,y), player(x,y), ball(x,y)
            dtype=np.float32
        )
        self.action_space = gym.spaces.Discrete(18)

    def _send(self, obj):
        msg = (json.dumps(obj) + "\n").encode()
        print(f"[PYDEBUG] Sending {len(msg)} bytes: {msg!r}")
        self.client.sendall(msg)

        # read full line
        data = b""
        while b"\n" not in data:
            chunk = self.client.recv(4096)
            if not chunk:
                raise ConnectionResetError("socket closed")
            data += chunk
        line, _, _ = data.partition(b"\n")
        print(f"[PYDEBUG] Received line: {line!r}")
        return json.loads(line.decode())


    def reset(self, **kwargs):
        resp = self._send({"cmd": "reset"})
        return np.array(resp["obs"], np.float32), {}

    def step(self, action):
        resp = self._send({"cmd": "step", "action": int(action)})
        obs = np.array(resp["obs"], np.float32)
        reward = float(resp.get("reward", 0.0))
        done = bool(resp.get("done", False))
        return obs, reward, done, False, {}

    def close(self):
        try:
            self.client.shutdown(socket.SHUT_RDWR)
        except Exception:
            pass
        self.client.close()

class CppSoccerSelfPlayEnv(gym.Env):
    def __init__(self, host="127.0.0.1", port=5555):
        super().__init__()
        self.client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.client.connect((host, port))

        self.observation_space = gym.spaces.Box(
            low=-1e6, high=1e6, shape=(6,), dtype=np.float32
        )
        self.action_space = gym.spaces.Discrete(18)

        self.current_side = 0  # 0 = left, 1 = right

    def _send(self, obj):
        msg = (json.dumps(obj) + "\n").encode()
        self.client.sendall(msg)
        data = b""
        while b"\n" not in data:
            chunk = self.client.recv(4096)
            if not chunk:
                raise ConnectionResetError("socket closed")
            data += chunk
        line, _, _ = data.partition(b"\n")
        return json.loads(line.decode())

    def reset(self, **kwargs):
        self._send({"cmd": "reset"})
        # randomly assign our agent to left (A) or right (B)
        self.current_side = np.random.randint(0, 2)
        resp = self._send({"cmd": "observe"})
        obs_key = "obsA" if self.current_side == 0 else "obsB"
        return np.array(resp[obs_key], np.float32), {}

    def step(self, action):
        # opponent uses same model (mirror play): random for now
        opponent_action = np.random.randint(0, 18)

        # choose who acts as A or B
        if self.current_side == 0:
            req = {"cmd": "step", "actionA": int(action), "actionB": int(opponent_action)}
        else:
            req = {"cmd": "step", "actionA": int(opponent_action), "actionB": int(action)}

        resp = self._send(req)
        obs_key = "obsA" if self.current_side == 0 else "obsB"
        reward_key = "rewardA" if self.current_side == 0 else "rewardB"

        obs = np.array(resp[obs_key], np.float32)
        reward = float(resp[reward_key])
        done = bool(resp.get("done", False))
        return obs, reward, done, False, {}

    def close(self):
        try:
            self.client.shutdown(socket.SHUT_RDWR)
        except Exception:
            pass
        self.client.close()