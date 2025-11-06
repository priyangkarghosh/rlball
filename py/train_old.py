import random
import torch

from pipeline.channel import Channel
from pipeline.packet import Packet
from packets.observation import Observation
from packets.response import Response
from packets.handshake import Handshake

PORT = 5555

def main():
    # connect channel
    channel = Channel(port=PORT, server=False)  # assume C++ starts server
    if not channel.open():
        print("[ERROR] Failed to open channel")
        return
    if not channel.connect():
        print("[ERROR] Failed to accept connection")
        return
    print("[INFO] Connected. Waiting for packets from C++...")
    
    # wait to receive handshake
    pkt = channel.receive_packet()
    if pkt and pkt.type == Handshake.type:
        hs = Handshake.from_packet(pkt)
        print(f"[INFO] Handshake received: version={hs.version}, message={hs.msg.decode().rstrip(chr(0))}")

        # send handshake response
        response = Handshake()
        response.version = 1
        response.msg = b"Hello C++!\0"
        resp_pkt = Packet(payload=bytes(response), type_=Handshake.type)
        if channel.send_packet(resp_pkt): print("[INFO] Handshake response sent.")
        else:
            print("[ERROR] Failed to send handshake response")
            return
    else: return

    try:
        while True:
            pkt = channel.receive_packet()
            
            # connection dropped
            if pkt is None:
                print("[INFO] Connection closed by C++ client")
                break

            if pkt.type == 0:
                msg = pkt.payload.decode()
                print(f"[INFO] Received Hello: {msg}")
                continue

            # handle observation packets
            if pkt.type == Observation.type:
                obs = Observation.from_buffer_copy(pkt.payload)
                t_obs, t_rew = obs.to_tensor()
                #print(f"[INFO] Received Observation: {obs}")
                
                # convert obs to tensor
                # -> reward is in obs
                
                # grad step

                # prepare response from tensor output
                resp = Response()
                resp.driveInput = random.randint(-1, 1)
                resp.steerInput = random.randint(-1, 1)
                resp.boostActive = random.randint(0, 1)

                resp_pkt = Packet(payload=bytes(resp), type_=Response.type)
                if not channel.send_packet(resp_pkt):
                    print("[ERROR] Failed to send response")
                    break
                #print(f"[INFO] Sent Response")

    except KeyboardInterrupt:
        print("[INFO] Shutting down server due to keyboard interrupt...")

    finally:
        channel.close()
        print("[INFO] Channel closed")

if __name__ == "__main__":
    main()
