import ctypes
from pipeline.packet import PacketType

class Reset(ctypes.Structure):
    type: PacketType = PacketType.RESET
    _pack_ = 1
    _fields_ = []
