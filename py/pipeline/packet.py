from struct import Struct
from enum import Enum

class PacketType(Enum):
    HANDSHAKE = 0
    STEP = 1
    RESPONSE = 2
    RESET = 3

class Packet:
    HEADER_STRUCT = Struct('!II')  # 2 uint32s: type, size

    def __init__(self, payload=b"", type_: int = 0):
        self.payload = payload
        self.type = type_

    def pack(self):
        return self.HEADER_STRUCT.pack(self.type, len(self.payload)) + self.payload

    @classmethod
    def unpack(cls, data):
        type_, size = cls.HEADER_STRUCT.unpack(data[:cls.HEADER_STRUCT.size])
        payload = data[cls.HEADER_STRUCT.size:cls.HEADER_STRUCT.size + size]
        return cls(payload, type_)
