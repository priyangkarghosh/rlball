import ctypes
from pipeline.packet import Packet, PacketType

class AgentAction(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        ("driveInput", ctypes.c_float),
        ("steerInput", ctypes.c_float),
        ("boostActive", ctypes.c_int32),
    ]

class Response:
    type: PacketType = PacketType.RESPONSE
    
    def __init__(self, num_agents, actions):
        self.num_agents: int = num_agents
        self.actions: list[AgentAction] = actions  # list of AgentAction
    
    def to_packet(self):
        # serialize num agents
        payload = bytes(ctypes.c_int32(self.num_agents))
        
        # serialize each action and create packet
        for action in self.actions: payload += bytes(action)
        return Packet(payload, self.type.value)