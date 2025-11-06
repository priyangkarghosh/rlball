from packets.response import Response
from pipeline.channel import Channel
from packets.observation import Observation
from pipeline.packet import Packet

PORT = 5555

def main():
    # Create server-side channel
    channel = Channel(PORT)

    if not channel.open():
        print("[ERROR] Failed to open channel")
        return

    if not channel.connect():
        print("[ERROR] Failed to connect channel")
        return

    print("[INFO] Waiting to receive packet from C++...")

    pkt = channel.receive_packet()
    if pkt:
        print(f"[INFO] Received packet: type={pkt.type}, payload={pkt.payload.decode()}")
    else:
        print("[ERROR] Failed to receive packet")

    channel.close()


if __name__ == "__main__":
    main()

# while True:
#     pkt = channel.receive_packet()  # blocking
#     if not pkt or pkt.type != Observation.id: continue

#     # parse observation
#     obs = Observation.from_buffer_copy(pkt.payload)

#     # training step

#     #
#     resp = Response()
#     resp.driveInput = 1.0 # idk whatever the model says, what i was thinking was we could just have the model return three numbers
#     resp.steerInput = 0.0 
#     resp.boostActive = False

#     # convert to Packet and send back
#     resp_pkt = Packet(payload=bytes(resp), type_=Response.id)
#     channel.send_packet(resp_pkt)
