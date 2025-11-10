import ctypes
from pipeline.packet import Packet, PacketType

class Handshake(ctypes.Structure):
    type: PacketType = PacketType.HANDSHAKE
    _pack_ = 1
    _fields_ = [
        ("version", ctypes.c_uint32),
        ("msg", ctypes.c_char * 32),
    ]

    def to_packet(self):
        return Packet(payload=bytes(self), type_=self.type.value)

    @classmethod
    def from_packet(cls, pkt):
        if pkt.type != cls.type.value:
            raise ValueError("Packet type does not match Handshake")
        return cls.from_buffer_copy(pkt.payload)
