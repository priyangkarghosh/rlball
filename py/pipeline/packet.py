from struct import Struct

class Packet:
    HEADER_STRUCT = Struct('II')  # 2 uint32s

    def __init__(self, payload=b"", type_=0):
        self.payload = payload
        self.type = type_

    def pack(self):
        return self.HEADER_STRUCT.pack(len(self.payload), self.type) + self.payload

    @classmethod
    def unpack(cls, data):
        size, type_ = cls.HEADER_STRUCT.unpack(data[:cls.HEADER_STRUCT.size])
        payload = data[cls.HEADER_STRUCT.size:cls.HEADER_STRUCT.size + size]
        return cls(payload, type_)
