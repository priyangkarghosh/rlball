import numpy as np
from pettingzoo import ParallelEnv
from gymnasium import spaces
from pipeline.channel import Channel
from packets.handshake import Handshake
from pipeline.packet import Packet
from packets.response import AgentAction, Response
from packets.reset import Reset
from packets.step import Step, AgentObservation

MAX_RETRIES: int = 5

class Env(ParallelEnv):
    metadata = { "render_modes": [], "name": "rl_v0" }

    def __init__(self, port=5555, obs_params: int = len(AgentObservation._fields_)):
        super().__init__()

        # define render mode
        self.render_mode = None

        # define agents
        self.agents = self.possible_agents = ["agentA", "agentB"]

        # start channel
        # -> blocks until channel is started
        self.channel: Channel = Channel(port=port, server=False)
        if self._start_channel(): raise Exception("Channel could not be started")
        
        # init gym
        self.obs_params = obs_params
        self._observation_spaces = {
            agent: spaces.Box(low=-1e6, high=1e6, shape=(obs_params,), dtype=np.float32)
            for agent in self.possible_agents
        }
        self._action_spaces = {
            agent: spaces.Discrete(3 * 3 * 2)
            for agent in self.possible_agents
        }
    
    @property
    def observation_spaces(self): return self._observation_spaces
    
    @property
    def action_spaces(self): return self._action_spaces

    def observation_space(self, agent): return self._observation_spaces[agent]

    def action_space(self, agent): return self._action_spaces[agent]
    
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
        if pkt and pkt.type == Handshake.type.value:
            hs = Handshake.from_packet(pkt)
            print(f"[INFO] Handshake received: version={hs.version}, message={hs.msg.decode().rstrip(chr(0))}")

            # send handshake response
            response = Handshake()
            response.version = 1
            response.msg = b"Hello C++!\0"
            resp_pkt = Packet(payload=bytes(response), type_=Handshake.type.value)
            if self.channel.send_packet(resp_pkt): 
                print("[INFO] Handshake response sent.")
            else:
                print("[ERROR] Failed to send handshake response")
                return True 
        else: return True
        return False
    
    def reset(self, **kwargs):
        # send reset packet
        if not self.channel.send_packet(Packet(payload=bytes([]), type_=Reset.type.value)):
            print("[ERROR] Failed to send packet")
            empty_obs = np.zeros(self.obs_params, dtype=np.float32)
            return {a: empty_obs for a in self.agents}, {}
                
        # receive initial step packet
        pkt = self.channel.receive_packet()
        if pkt is None:
            print("[INFO] Connection closed by C++ client")
            empty_obs = np.zeros(self.obs_params, dtype=np.float32)
            return {a: empty_obs for a in self.agents}, {}

        # handle observation packets
        if pkt.type == Step.type.value:
            step = Step.from_packet(pkt)
            return { a: obs for a, obs in zip(self.agents, step.observations) }, {}

        # default return
        empty_obs = np.zeros(self.obs_params, dtype=np.float32)
        return {a: empty_obs for a in self.agents}, {}
    
    def _empty_step(self):
        empty_obs = np.zeros(self.obs_params, dtype=np.float32)
        observations = {agent: empty_obs for agent in self.agents}
        rewards = {agent: 0.0 for agent in self.agents}
        return observations, rewards, {agent: False for agent in self.agents}, {agent: True for agent in self.agents}, {agent: {} for agent in self.agents}
    
    def step(self, actions):
        # decode action and respond
        resp = Response(
            len(actions), 
            [AgentAction(*self.decode_action(actions[a])) 
            for a in self.agents]
        )
        
        # send response packet
        if not self.channel.send_packet(resp.to_packet()):
            print("[ERROR] Failed to send response")
            return self._empty_step()
                
        # next step
        for _ in range(MAX_RETRIES):
            pkt = self.channel.receive_packet()
            
            # connection dropped
            if pkt is None or pkt.type != Step.type.value: 
                print("[INFO] Packet not received, retrying...")
            else: break

        if pkt is None: return self._empty_step()

        # handle observation packets
        if pkt.type == Step.type.value:
            step = Step.from_packet(pkt)
            return (
                { a: obs for a, obs in zip(self.agents, step.observations) }, 
                { a: rew for a, rew in zip(self.agents, step.rewards) }, 
                { a: step.terminated for a in self.agents }, 
                { a: step.truncated for a in self.agents }, 
                { a: {} for a in self.agents}
            )
        
        # unexpected packet
        return self._empty_step()

    def close(self):
        self.channel.close()

    def render(self):
        pass
    
    def decode_action(self, a: int) -> tuple[int, int, int]:
        mapping = [-1, 0, 1]
        drive = mapping[a // 6]
        steer = mapping[(a // 2) % 3]
        boost = a % 2
        return drive, steer, boost

        