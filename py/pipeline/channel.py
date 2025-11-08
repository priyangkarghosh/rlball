import socket
import time
from typing import Optional
from pipeline.packet import Packet

MAX_ATTEMPTS = 100
TIMEOUT = 5

class Channel:
    def __init__(self, port: int = 5555, server: bool = False):
        self.port: int = port
        self.server: bool = server
        self.socket: Optional[socket.socket] = None

    # prep socket for init
    def open(self) -> bool:
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            if self.server:
                self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
                self.socket.bind(("127.0.0.1", self.port))
                self.socket.listen(1)
                print(f"[INFO] Server listening on port {self.port}")
            else:
                print(f"[INFO] Client socket created, ready to connect")
            return True
        except Exception as e:
            print(f"[ERROR] Failed to open socket: {e}")
            return False

    def connect(self) -> bool:
        if not self.socket:
            print("[ERROR] Socket not initialized. Call open() first.")
            return False

        try:
            if self.server:
                print("[INFO] Waiting for client connection...")
                self.socket, addr = self.socket.accept()
                print(f"[INFO] Connected to {addr}")
            else:
                print(f"[INFO] Connecting to server on port {self.port}...")
                for _ in range(MAX_ATTEMPTS):
                    try:
                        self.socket.connect(("127.0.0.1", self.port))
                        print("[INFO] Connected to server.")
                        break
                    except ConnectionRefusedError:
                        time.sleep(0.1)
                else:
                    print(f"[ERROR] Failed to connect after {MAX_ATTEMPTS} attempts")
                    return False

            # bypass nagle algorithm   
            self.socket.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            self.socket.settimeout(TIMEOUT)
            return True
        except Exception as e:
            print(f"[ERROR] Connection failed: {e}")
            return False

    def close(self) -> None:
        if self.socket:
            try: self.socket.shutdown(socket.SHUT_RDWR)
            except Exception: pass
            self.socket.close()
        self.socket = None
        print("[INFO] Socket closed")

    def send_packet(self, packet: Packet) -> bool:
        if not self.socket:
            print("[ERROR] No connected socket to send on.")
            return False
        try:
            data = packet.pack()
            self.socket.sendall(data)
            #print(f"[DEBUG] Sent packet: type={packet.type}, size={len(packet.payload)}")
            return True
        except Exception as e:
            print(f"[ERROR] Send failed: {e}")
            return False

    def receive_packet(self) -> Optional[Packet]:
        if not self.socket:
            print("[ERROR] No connected socket to receive from.")
            return None

        try:
            header = self._recv_exact(Packet.HEADER_STRUCT.size)
            if not header:
                print("[ERROR] Failed to receive header")
                return None

            type_, size = Packet.HEADER_STRUCT.unpack(header)
            payload = self._recv_exact(size) if size > 0 else b""
            if payload is None:
                print("[ERROR] Failed to receive payload")
                return None

            #print(f"[DEBUG] Received packet: type={type_}, size={size}")
            return Packet(payload, type_)
        except socket.timeout:
            print("[WARN] Receive timed out")
            return None
        except Exception as e:
            print(f"[ERROR] Receive failed: {e}")
            return None

    def _recv_exact(self, num_bytes: int) -> Optional[bytes]:
        assert self.socket
        
        data = bytearray()
        while len(data) < num_bytes:
            try:
                chunk = self.socket.recv(num_bytes - len(data))
                if not chunk: return None
                data.extend(chunk)
            except socket.timeout: return None
            except Exception as e:
                print(f"[ERROR] Recv failed: {e}")
                return None
        return bytes(data)
