# test_socket.py
import socket
import json

HOST = "127.0.0.1"
PORT = 5555

def send_json(sock, msg):
    sock.sendall(json.dumps(msg).encode())
    data = sock.recv(8192)
    return json.loads(data.decode())

def main():
    print("Connecting to C++ game server...")
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    s.connect((HOST, PORT))

    # Send a reset command
    resp = send_json(s, {"cmd": "reset"})
    print("Reset response:", resp)

    # Send a step command
    resp = send_json(s, {"cmd": "step", "action": 0})
    print("Step response:", resp)

    s.close()
    print("Connection closed.")

if __name__ == "__main__":
    main()
