import ctypes
import struct
import numpy as np
from pipeline.packet import PacketType

class AgentObservation(ctypes.Structure):
    _pack_ = 1
    _fields_ = [
        # SELF
        ("SELF_side", ctypes.c_int),
        ("SELF_ownGoalX", ctypes.c_float),
        ("SELF_ownGoalY", ctypes.c_float),
        ("SELF_targetGoalX", ctypes.c_float),
        ("SELF_targetGoalY", ctypes.c_float),

        ("SELF_posX", ctypes.c_float),
        ("SELF_posY", ctypes.c_float),
        ("SELF_velX", ctypes.c_float),
        ("SELF_velY", ctypes.c_float),
        ("SELF_ang", ctypes.c_float),
        ("SELF_angVel", ctypes.c_float),
        ("SELF_boostRatio", ctypes.c_float),
        ("SELF_driveInput", ctypes.c_float),
        ("SELF_steerInput", ctypes.c_float),
        ("SELF_isBoosting", ctypes.c_int),

        # OPPONENT
        ("OPP_posX", ctypes.c_float),
        ("OPP_posY", ctypes.c_float),
        ("OPP_velX", ctypes.c_float),
        ("OPP_velY", ctypes.c_float),
        ("OPP_ang", ctypes.c_float),
        ("OPP_angVel", ctypes.c_float),

        # BALL
        ("BALL_posX", ctypes.c_float),
        ("BALL_posY", ctypes.c_float),
        ("BALL_velX", ctypes.c_float),
        ("BALL_velY", ctypes.c_float),
    ]

    def to_numpy(self):
        return np.array([getattr(self, f[0]) for f in self._fields_], dtype=np.float32)

class Step:
    type: PacketType = PacketType.STEP

    num_agents: int
    terminated: bool
    truncated: bool
    observations: list[np.ndarray]
    rewards: list[float]

    @classmethod
    def from_packet(cls, pkt):
        data = pkt.payload
        ptr = 0

        # read numAgents, terminated, truncated (3 ints = 12 bytes)
        numAgents, terminated, truncated = struct.unpack_from("<iii", data, ptr)
        ptr += 12

        # read observations
        obs_size = ctypes.sizeof(AgentObservation)
        observations = []
        for _ in range(numAgents):
            agent_bytes = data[ptr:ptr + obs_size]
            obs = AgentObservation.from_buffer_copy(agent_bytes)
            observations.append(obs.to_numpy())
            ptr += obs_size

        # read rewards
        rewards_fmt = f"<{numAgents}f"
        rewards = list(struct.unpack_from(rewards_fmt, data, ptr))
        ptr += numAgents * 4

        # build the step object
        out = cls()
        out.num_agents = numAgents
        out.terminated = bool(terminated)
        out.truncated = truncated
        out.observations = observations
        out.rewards = rewards
        return out
