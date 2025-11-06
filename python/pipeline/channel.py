import os
import time

from io import FileIO
from python.pipeline.packet import Packet

class Channel:
    def __init__(self, name: str):
        self.in_name: str = fr"\\.\pipe\{name}_in"
        self.out_name: str = fr"\\.\pipe\{name}_out"

        self.in_pipe: FileIO | None = None
        self.out_pipe: FileIO | None = None

    def open(self) -> bool:
        # block until pipes are opened (C++ interface)
        while not os.path.exists(self.in_name) or not os.path.exists(self.out_name):
            time.sleep(0.1)

        # open pipes
        self.in_pipe = open(self.in_name, "rb", buffering=0)
        self.out_pipe = open(self.out_name, "wb", buffering=0)
        return True

    def close(self) -> None:
        if self.in_pipe:
            self.in_pipe.close()
            self.in_pipe = None
            
        if self.out_pipe:
            self.out_pipe.close()
            self.out_pipe = None

    def send_packet(self, packet) -> bool:
        if not self.out_pipe: return False
        
        data = packet.pack()
        self.out_pipe.write(data)
        self.out_pipe.flush()
        return True

    def receive_packet(self) -> Packet | None:
        if not self.in_pipe: return None

        # read header
        header_bytes = self.in_pipe.read(Packet.HEADER_STRUCT.size)
        if len(header_bytes) != Packet.HEADER_STRUCT.size:
            return None

        size, type_ = Packet.HEADER_STRUCT.unpack(header_bytes)

        # read payload
        payload = self.in_pipe.read(size)
        if len(payload) != size: return None
        return Packet(payload, type_)
