import numpy as np
import gymnasium as gym
from pipeline.channel import Channel
from packets.handshake import Handshake
from packets.observation import Observation
from pipeline.packet import Packet
from packets.response import Response
from packets.reset import Reset

class Env(gym.Env):
    def __init__(self, port=5555, obs_params: int = 20):
        super().__init__()
        
        # start channel
        # -> blocks until channel is started
        self.channel: Channel = Channel(port=port, server=False)
        if self._start_channel(): raise Exception("Channel could not be started")
        
        # init gym
        self.obs_params = obs_params
        self.observation_space = gym.spaces.Box(
            low=-1e6, high=1e6, shape=(obs_params,), dtype=np.float32)
        self.action_space = gym.spaces.Discrete(3 * 3 * 2)
    
    def _start_channel(self) -> bool:
        # connect channel
        if not self.channel.open():
            print("[ERROR] Failed to open channel")
            return True
        if not self.channel.connect():
            print("[ERROR] Failed to accept connection")
            return True
        print("[INFO] Connected. Waiting for packets from C++...")
        
        # wait to receive handshake
        pkt = self.channel.receive_packet()
        if pkt and pkt.type == Handshake.type:
            hs = Handshake.from_packet(pkt)
            print(f"[INFO] Handshake received: version={hs.version}, message={hs.msg.decode().rstrip(chr(0))}")

            # send handshake response
            response = Handshake()
            response.version = 1
            response.msg = b"Hello C++!\0"
            resp_pkt = Packet(payload=bytes(response), type_=Handshake.type)
            if self.channel.send_packet(resp_pkt): 
                print("[INFO] Handshake response sent.")
            else:
                print("[ERROR] Failed to send handshake response")
                return True 
        else: return True
        return False
    
    def reset(self, **kwargs):
        # send reset packet
        if not self.channel.send_packet(Packet(payload=bytes([]), type_=Reset.type)):
            print("[ERROR] Failed to send response")
            return
                
        # receive init observation packet
        pkt = self.channel.receive_packet()
        if pkt is None:
            print("[INFO] Connection closed by C++ client")
            return

        # handle observation packets
        if pkt.type == Observation.type:
            obs_struct = Observation.from_buffer_copy(pkt.payload)
            obs, reward = obs_struct.to_numpy()  # unpack
            return obs, {}

        # default return
        return np.zeros(self.obs_params, dtype=np.float32), {}

    def step(self, action):
        # decode action
        resp = Response()
        drive, steer, boost = self.decode_action(action)
        resp.driveInput = drive
        resp.steerInput = steer
        resp.boostActive = boost
        
        # send response packet
        resp_pkt = Packet(payload=bytes(resp), type_=Response.type)
        if not self.channel.send_packet(resp_pkt):
            print("[ERROR] Failed to send response")
            return np.zeros(self.obs_params, dtype=np.float32), 0.0, False, False, {}
                
        # next step
        for i in range(5):
            pkt = self.channel.receive_packet()
            
            # connection dropped
            if pkt is None or pkt.type != Observation.type: 
                print("[INFO] Packet not received, retrying...")
            else: break

        if pkt is None:
            self.reset()
            return np.zeros(self.obs_params, dtype=np.float32), 0.0, False, False, {}

        # handle observation packets
        if pkt.type == Observation.type:
            obs_struct = Observation.from_buffer_copy(pkt.payload)
            obs, reward = obs_struct.to_numpy()  # unpack
            return obs, float(reward), False, False, {}
        
        # unexpected packet
        return np.zeros(self.obs_params, dtype=np.float32), 0.0, False, False, {}

    def close(self):
        self.channel.close()
    
    def decode_action(self, a: int) -> tuple[int, int, int]:
        mapping = [-1, 0, 1]
        drive = mapping[a // 6]
        steer = mapping[(a // 2) % 3]
        boost = a % 2
        return drive, steer, boost
        