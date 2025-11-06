import os
import time
from typing import IO, Any, BinaryIO
from pipeline.packet import Packet

class Channel:
    def __init__(self, name: str):
        self.in_name: str = fr"\\.\pipe\{name}_in"
        self.out_name: str = fr"\\.\pipe\{name}_out"

        self.in_pipe: IO[Any] | None = None
        self.out_pipe: IO[Any] | None = None

    def open(self) -> bool:
        print("[INFO] Waiting for C++ connection...")
        
        max_retries = 100
        retry_delay = 0.1
        
        # helper func
        def open_pipe(pipe_name: str, flags: int, mode: str) -> IO[Any] | None:
            for attempt in range(max_retries):
                try: return os.fdopen(os.open(pipe_name, flags), mode, buffering=0)
                except OSError as e:
                    if attempt == max_retries - 1:
                        print(f"[ERROR] Failed to connect to {pipe_name}: {e}")
                        return None
                    time.sleep(retry_delay)
            return None
        
        # open for writing to C++ inbound pipe
        self.out_pipe = open_pipe(self.in_name, os.O_WRONLY | os.O_BINARY, "wb")
        if not self.out_pipe: return False
        print("[INFO] Connected to in_pipe")
        
        # open for reading from C++ outbound pipe
        self.in_pipe = open_pipe(self.out_name, os.O_RDONLY | os.O_BINARY, "rb")
        if not self.in_pipe: return False
        print("[INFO] Connected to out_pipe")
        print("[INFO] Channel initialized")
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
