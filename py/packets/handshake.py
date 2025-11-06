import ctypes
from pipeline.packet import Packet

class Handshake(ctypes.Structure):
    type = 0
    _fields_ = [
        ("version", ctypes.c_uint32),
        ("msg", ctypes.c_char * 32),
    ]

    def to_packet(self):
        return Packet(payload=bytes(self), type_=self.type)

    @classmethod
    def from_packet(cls, pkt):
        if pkt.type != cls.type:
            raise ValueError("Packet type does not match Handshake")
        return cls.from_buffer_copy(pkt.payload)
